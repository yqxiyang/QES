#include "PluginParamsPage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>

#include <QESCore/RuntimeConfig.h>

namespace {

struct Field
{
    QString  key;
    QWidget* widget;
    bool     isBool    = false;
    bool     isInt     = false;
    bool     isString  = false;
    bool     readOnly   = false;   ///< 数组/对象等复合值只展示，不编辑
};

class PluginParamsWidget : public QWidget
{
public:
    explicit PluginParamsWidget(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        QLabel* hint = new QLabel(
            QStringLiteral("参数由框架经 metaObject() 注入；保存后重启生效"), this);
        m_combo = new QComboBox(this);
        m_formHost = new QWidget(this);
        m_form = new QFormLayout(m_formHost);
        m_form->setContentsMargins(8, 8, 8, 8);
        m_form->setSpacing(8);

        QScrollArea* scroll = new QScrollArea(this);
        scroll->setWidgetResizable(true);
        scroll->setWidget(m_formHost);

        QPushButton* save = new QPushButton(QStringLiteral("保存并写入配置"), this);

        QVBoxLayout* root = new QVBoxLayout(this);
        root->addWidget(hint);
        root->addWidget(m_combo);
        root->addWidget(scroll, 1);
        root->addWidget(save);

        m_root = readRoot();
        QStringList names = m_root.value(QStringLiteral("plugins")).toObject().keys();
        names.sort();
        for (const QString& n : names) {
            m_combo->addItem(n);
        }

        connect(m_combo, &QComboBox::currentTextChanged,
                this, [this](const QString&) { rebuild(); });
        connect(save, &QPushButton::clicked, this, [this]() { saveChanges(); });
        rebuild();
    }

private:
    static QJsonObject readRoot()
    {
        QFile f(QES::RuntimeConfig::configFilePath());
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return QJsonObject();
        }
        const QByteArray data = f.readAll();
        f.close();
        return QJsonDocument::fromJson(data).object();
    }

    QJsonObject node(const QString& plugin) const
    {
        return m_root.value(QStringLiteral("plugins")).toObject()
                      .value(plugin).toObject();
    }

    void rebuild()
    {
        while (m_form->count() > 0) {
            QLayoutItem* item = m_form->takeAt(0);
            if (item->widget()) {
                delete item->widget();
            }
            delete item;
        }
        m_fields.clear();

        const QJsonObject current = node(m_combo->currentText());
        for (QJsonObject::const_iterator it = current.constBegin();
             it != current.constEnd(); ++it) {
            if (it.key() == QStringLiteral("enable")) {
                continue;
            }
            const QJsonValue v = it.value();
            Field f;
            f.key = it.key();

            if (v.isBool()) {
                QCheckBox* c = new QCheckBox(m_formHost);
                c->setChecked(v.toBool());
                f.widget = c;
                f.isBool = true;
            } else if (v.isDouble()) {
                QSpinBox* s = new QSpinBox(m_formHost);
                s->setRange(-1000000, 1000000000);
                s->setValue(static_cast<int>(v.toDouble()));
                f.widget = s;
                f.isInt = true;
            } else if (v.isString()) {
                QLineEdit* e = new QLineEdit(m_formHost);
                e->setText(v.toString());
                f.widget = e;
                f.isString = true;
            } else {
                // 复合值（数组/对象）由插件的 ParamFormat 解释，这里只展示
                QJsonDocument doc;
                if (v.isArray()) {
                    doc.setArray(v.toArray());
                } else {
                    doc.setObject(v.toObject());
                }
                QLabel* l = new QLabel(QString::fromUtf8(doc.toJson(QJsonDocument::Indented)), m_formHost);
                l->setWordWrap(true);
                l->setTextInteractionFlags(Qt::TextSelectableByMouse);
                f.widget = l;
                f.readOnly = true;
            }
            m_form->addRow(f.key, f.widget);
            m_fields.append(f);
        }
        if (m_fields.isEmpty()) {
            m_form->addRow(new QLabel(QStringLiteral("该插件暂无可调参数"), m_formHost));
        }
    }

    void saveChanges()
    {
        const QString name = m_combo->currentText();
        if (name.isEmpty()) {
            return;
        }
        QJsonObject root = m_root;
        QJsonObject plugins = root.value(QStringLiteral("plugins")).toObject();
        QJsonObject current = plugins.value(name).toObject();
        for (const Field& f : m_fields) {
            if (f.readOnly || !f.widget) {
                continue;
            }
            if (f.isBool) {
                current.insert(f.key, qobject_cast<QCheckBox*>(f.widget)->isChecked());
            } else if (f.isInt) {
                current.insert(f.key, qobject_cast<QSpinBox*>(f.widget)->value());
            } else if (f.isString) {
                current.insert(f.key, qobject_cast<QLineEdit*>(f.widget)->text());
            }
        }
        plugins.insert(name, current);
        root.insert(QStringLiteral("plugins"), plugins);

        QFile file(QES::RuntimeConfig::configFilePath());
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            QMessageBox::warning(this, QStringLiteral("插件参数"),
                                 QStringLiteral("配置文件写入失败"));
            return;
        }
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        file.close();
        m_root = root;
        QMessageBox::information(this, QStringLiteral("插件参数"),
                                QStringLiteral("已写入配置，重启程序后生效"));
    }

    QComboBox*   m_combo;
    QWidget*     m_formHost;
    QFormLayout* m_form;
    QJsonObject  m_root;
    QList<Field> m_fields;
};

} // namespace

QWidget* PluginParamsPageFactory::create(QWidget* parent)
{
    return new PluginParamsWidget(parent);
}

QString PluginParamsPageFactory::className() const
{
    return QStringLiteral("PluginParamsPage");
}

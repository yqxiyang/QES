#include "DefaultPermissionPointWidget.h"

#include "PermissionRegistry.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QWidget>

namespace {

QString pointLabel(const PermissionPoint& p)
{
    if (p.permissionType == PermissionType::Group)
        return p.permissionPointName;
    return p.permissionPointName + QStringLiteral(" [")
            + Permission::permissionTypeName(p.permissionType) + QStringLiteral("]");
}

} // namespace

DefaultPermissionPointWidget::DefaultPermissionPointWidget(QObject* parent)
    : IPermissionPointManagerWidget(parent)
    , m_widget(new QWidget())
    , m_tree(new QTreeWidget(m_widget))
    , m_formBox(new QGroupBox(m_widget))
    , m_nameEdit(new QLineEdit(m_formBox))
    , m_keyEdit(new QLineEdit(m_formBox))
    , m_typeEdit(new QLineEdit(m_formBox))
    , m_parentEdit(new QLineEdit(m_formBox))
    , m_pathEdit(new QLineEdit(m_formBox))
    , m_descriptionEdit(new QLineEdit(m_formBox))
    , m_sourceEdit(new QLineEdit(m_formBox))
{
    m_widget->setObjectName(QStringLiteral("QESPermissionPointPage"));

    QHBoxLayout* bar = new QHBoxLayout();
    bar->setContentsMargins(0, 0, 0, 0);
    QLabel* hint = new QLabel(QStringLiteral("权限点由代码在控件处注册（QES_PERMISSION_BIND），此处只读浏览"), m_widget);
    hint->setObjectName(QStringLiteral("QESPermissionPointHint"));
    QPushButton* refreshBtn = new QPushButton(QStringLiteral("刷新"), m_widget);
    bar->addWidget(hint);
    bar->addStretch(1);
    bar->addWidget(refreshBtn);

    m_tree->setObjectName(QStringLiteral("QESPermissionPointTree"));
    m_tree->setHeaderHidden(true);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->setMinimumWidth(200);
    m_tree->setMaximumWidth(270);

    m_formBox->setTitle(QStringLiteral("权限点详情"));
    for (QLineEdit* edit : m_formBox->findChildren<QLineEdit*>())
        edit->setReadOnly(true);

    QFormLayout* form = new QFormLayout(m_formBox);
    form->setContentsMargins(12, 12, 12, 12);
    form->setLabelAlignment(Qt::AlignRight);
    form->addRow(QStringLiteral("Key"),   m_keyEdit);
    form->addRow(QStringLiteral("名称"),  m_nameEdit);
    form->addRow(QStringLiteral("类型"),  m_typeEdit);
    form->addRow(QStringLiteral("父级"),  m_parentEdit);
    form->addRow(QStringLiteral("路径"),  m_pathEdit);
    form->addRow(QStringLiteral("描述"),  m_descriptionEdit);
    form->addRow(QStringLiteral("来源"),  m_sourceEdit);

    QHBoxLayout* body = new QHBoxLayout();
    body->setContentsMargins(0, 0, 0, 0);
    body->addWidget(m_tree, 0);
    body->addWidget(m_formBox, 1);

    QVBoxLayout* root = new QVBoxLayout(m_widget);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);
    root->addLayout(bar);
    root->addLayout(body, 1);

    connect(refreshBtn, &QPushButton::clicked, this,
            &DefaultPermissionPointWidget::onRefreshClicked);
    connect(m_tree, &QTreeWidget::itemSelectionChanged,
            this, &DefaultPermissionPointWidget::onSelectionChanged);
//    m_list->setCurrentRow(0);
}

QWidget* DefaultPermissionPointWidget::widget() { return m_widget; }
void DefaultPermissionPointWidget::show() { if (m_widget) m_widget->show(); }
void DefaultPermissionPointWidget::hide() { if (m_widget) m_widget->hide(); }

void DefaultPermissionPointWidget::setPermissionPoints(const QList<PermissionPoint>& points)
{
    m_points = points;
    rebuildTree();

    // 尽量保持原来选中的权限点，找不到则选第一项
    QTreeWidgetItem* target = nullptr;
    if (!m_currentKey.isEmpty()) {
        QTreeWidgetItemIterator it(m_tree);
        while (*it) {
            if ((*it)->data(0, Qt::UserRole).toString() == m_currentKey) {
                target = *it;
                break;
            }
            ++it;
        }
    }
    if (!target)
        target = m_tree->topLevelItem(0);
    if (target) {
        m_tree->setCurrentItem(target);
        fillForm(currentPoint());
    } else {
        clearForm();
    }
}

void DefaultPermissionPointWidget::rebuildTree()
{
    m_tree->blockSignals(true);
    m_tree->clear();

    // 按 key 建索引；父级可能尚未入树，QTreeWidgetItem 允许先 addChild 后挂顶层
    QHash<QString, QTreeWidgetItem*> items;
    for (const PermissionPoint& p : m_points) {
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setText(0, pointLabel(p));
        item->setData(0, Qt::UserRole, p.permissionKey);
        items.insert(p.permissionKey, item);
    }
    for (const PermissionPoint& p : m_points) {
        QTreeWidgetItem* item = items.value(p.permissionKey);
        QTreeWidgetItem* parentItem = items.value(p.parentKey, nullptr);
        if (parentItem && parentItem != item)
            parentItem->addChild(item);
        else
            m_tree->addTopLevelItem(item);
    }
    m_tree->expandAll();
    m_tree->blockSignals(false);
}

PermissionPoint DefaultPermissionPointWidget::currentPoint() const
{
    QTreeWidgetItem* item = m_tree->currentItem();
    if (!item) return PermissionPoint();
    const QString key = item->data(0, Qt::UserRole).toString();
    for (const PermissionPoint& p : m_points)
        if (p.permissionKey == key) return p;
    return PermissionPoint();
}

void DefaultPermissionPointWidget::fillForm(const PermissionPoint& p)
{
    if (!p.isValid()) {
        clearForm();
        return;
    }
    m_currentKey = p.permissionKey;
    m_keyEdit->setText(p.permissionKey);
    m_nameEdit->setText(p.permissionPointName);
    m_typeEdit->setText(Permission::permissionTypeName(p.permissionType));

    QString parentName = QStringLiteral("无（顶级）");
    if (!p.parentKey.isEmpty()) {
        parentName = p.parentKey;
        for (const PermissionPoint& q : m_points) {
            if (q.permissionKey == p.parentKey) {
                parentName = q.permissionPointName + QStringLiteral(" (") + q.permissionKey + QStringLiteral(")");
                break;
            }
        }
    }
    m_parentEdit->setText(parentName);
    m_pathEdit->setText(p.path);
    m_descriptionEdit->setText(p.description);
    m_sourceEdit->setText(Permission::PermissionRegistry::instance().has(p.permissionKey)
                          ? QStringLiteral("代码运行时注册")
                          : QStringLiteral("数据库遗留（未由代码注册）"));
}

void DefaultPermissionPointWidget::clearForm()
{
    m_currentKey.clear();
    for (QLineEdit* edit : m_formBox->findChildren<QLineEdit*>())
        edit->clear();
}

void DefaultPermissionPointWidget::onSelectionChanged()
{
    const PermissionPoint p = currentPoint();
    if (p.isValid())
        fillForm(p);
    else
        clearForm();
}

void DefaultPermissionPointWidget::onRefreshClicked()
{
    emit refreshRequested();
}

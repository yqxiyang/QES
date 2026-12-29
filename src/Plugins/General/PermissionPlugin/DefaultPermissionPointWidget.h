#ifndef QES_PERMISSION_DEFAULTPERMISSIONPOINTWIDGET_H
#define QES_PERMISSION_DEFAULTPERMISSIONPOINTWIDGET_H

#include "IPermissionWidgets.h"

#include <QList>
#include <QString>

class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
class QWidget;

/// IPermissionPointManagerWidget 默认实现：左侧权限点树 + 右侧只读详情。
/// 权限点由功能代码在创建控件处注册（QES_PERMISSION_BIND），界面不提供新增/编辑/删除。
/// 只产出内容控件，由 DefaultAdminCenterWidget 组装。
class DefaultPermissionPointWidget : public IPermissionPointManagerWidget
{
    Q_OBJECT
public:
    explicit DefaultPermissionPointWidget(QObject* parent = nullptr);
    ~DefaultPermissionPointWidget() override = default;

    QWidget* widget() Q_DECL_OVERRIDE;
    void show() Q_DECL_OVERRIDE;
    void hide() Q_DECL_OVERRIDE;
    void setPermissionPoints(const QList<PermissionPoint>& points) Q_DECL_OVERRIDE;

private slots:
    void onRefreshClicked();
    void onSelectionChanged();

private:
    PermissionPoint currentPoint() const;
    void rebuildTree();
    void fillForm(const PermissionPoint& point);
    void clearForm();

    QWidget*       m_widget = nullptr;
    QTreeWidget*   m_tree   = nullptr;
    QGroupBox*     m_formBox = nullptr;
    QLineEdit*     m_nameEdit = nullptr;
    QLineEdit*     m_keyEdit = nullptr;
    QLineEdit*     m_typeEdit = nullptr;
    QLineEdit*     m_parentEdit = nullptr;
    QLineEdit*     m_pathEdit = nullptr;
    QLineEdit*     m_descriptionEdit = nullptr;
    QLineEdit*     m_sourceEdit = nullptr;

    QList<PermissionPoint> m_points;
    QString                m_currentKey;
};

#endif // QES_PERMISSION_DEFAULTPERMISSIONPOINTWIDGET_H

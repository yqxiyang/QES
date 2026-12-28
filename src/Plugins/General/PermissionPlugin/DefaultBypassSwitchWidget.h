#ifndef QES_PERMISSION_DEFAULTBYPASSSWITCHWIDGET_H
#define QES_PERMISSION_DEFAULTBYPASSSWITCHWIDGET_H

#include <QString>
#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

// ======================================================================
// DefaultBypassSwitchWidget — 权限加载开关页（仅管理员可操作）
// ======================================================================
// 权限管理属于框架安全边界，不能通过 QESRuntime.json 的 enable=false 关闭。
// 唯一跳过权限加载的方式：把本页展示的解锁串写入配置文件顶层
// permissionBypassToken，重启后生效；未配置/配置错误则强制加载权限管理。
// 解锁串在数据库中只保存密文，仅管理员（内置 admin 或管理员角色）可查看、
// 重新生成（旧串立即失效）与恢复权限管理。
// ======================================================================
class DefaultBypassSwitchWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DefaultBypassSwitchWidget(QWidget* parent = nullptr);

    /// 管理员身份与运行状态：bypassed=本次启动是否已跳过权限加载；
    /// configHasToken=QESRuntime.json 中是否已填写解锁串
    void setStatus(bool bypassed, bool configHasToken, bool canManage);
    /// 设置当前解锁串明文（仅管理员可见）
    void setToken(const QString& token);
    void setMessage(const QString& message, bool error);

signals:
    /// 重新生成解锁串（旧串立即失效）
    void rotateRequested();
    /// 把当前解锁串写入 QESRuntime.json 并允许重启后跳过权限加载
    void applyToConfigRequested(const QString& token);
    /// 恢复权限管理：清除配置串并吊销数据库解锁串
    void restoreRequested();

private:
    QLabel*      m_state       = nullptr;
    QLabel*      m_configHint  = nullptr;
    QLabel*      m_message     = nullptr;
    QLineEdit*   m_tokenEdit   = nullptr;
    QPushButton* m_rotateBtn   = nullptr;
    QPushButton* m_applyBtn    = nullptr;
    QPushButton* m_restoreBtn  = nullptr;
    bool         m_canManage   = false;
};

#endif // QES_PERMISSION_DEFAULTBYPASSSWITCHWIDGET_H

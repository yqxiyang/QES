#ifndef QES_PERMISSION_DEFAULTLOGIN_H
#define QES_PERMISSION_DEFAULTLOGIN_H

#include "IPermissionWidgets.h"

class DefaultLoginWidget;

/// ILoginWidget 的默认实现：自绘圆角登录卡片即顶层窗口（不套 Frameless）
class DefaultLogin : public ILoginWidget
{
    Q_OBJECT
public:
    explicit DefaultLogin(QObject* parent = nullptr);
    ~DefaultLogin() override;

    QWidget* widget() Q_DECL_OVERRIDE;
    void show() Q_DECL_OVERRIDE;
    void hide() Q_DECL_OVERRIDE;
    void setMessage(const QString& message) Q_DECL_OVERRIDE;
    void clear() Q_DECL_OVERRIDE;

private:
    DefaultLoginWidget* m_widget  = nullptr;
    bool                m_centered = false;   ///< 首次显示时居中到主屏幕
};

#endif // QES_PERMISSION_DEFAULTLOGIN_H

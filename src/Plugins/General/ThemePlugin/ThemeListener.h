#ifndef THEMELISTENER_H
#define THEMELISTENER_H

#include <QObject>
#include <QString>

#include <AppWindowListener.h>
#include <QESCore/Module.h>
#include <QESCore/MethodRegistry.h>

class QMenu;
class QToolButton;

namespace QES { namespace ui { class AppWindow; } }

/**
 * @brief 换肤插件的界面装配
 *
 * 在无边框标题栏的右侧区（最小化按钮左侧）放一个下拉按钮，
 * 列出 <bin>/style 下的全部皮肤目录；菜单项显示皮肤 json 里的中文名，
 * 选择后发布 qssSwitch（参数为皮肤 id）。
 *
 * 皮肤列表与中文名都由 QssFileMonitor 提供，插件不重复解析目录/ json；
 * 订阅 qssChanged 同步当前选中项，皮肤目录变化时自动重建菜单。
 */
class ThemeListener : public QObject,
                      public QES::ui::AppWindowListener,
                      public QES::Module
{
    Q_OBJECT
    QES_CLASS(ThemeListener)

    ON(qssChanged, onQssChanged)
    ON(qssError,   onQssError)

    PB(qssSetStyleDir,QString)
public:
    explicit ThemeListener(QObject* parent = nullptr);
    ~ThemeListener() Q_DECL_OVERRIDE;

    void onWindowReady(QES::ui::AppWindow& shell) Q_DECL_OVERRIDE;

private:
    void rebuildMenu();
    void applyStyle(const QString& styleId);
    void onQssChanged(const QString& styleId);
    void onQssError(const QString& message);

    QToolButton* m_button;
    QMenu*       m_menu;
    QString      m_current;   ///< 当前皮肤 id
};

#endif // THEMELISTENER_H

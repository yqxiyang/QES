#ifndef QES_UI_CENTRALMANAGER_H
#define QES_UI_CENTRALMANAGER_H

#include "UiManager.h"

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include <cstddef>

class QTabWidget;
class QWidget;

namespace QES {
namespace ui {

class AppWindow;
class CentralListener;
struct ViewFactory;

/**
 * @brief 中央页签区管理器（区域 id："central"）
 *
 * 两条关闭路径严格区分：
 *   - closePage()：用户交互路径，逐个询问 CentralListener，可否决；
 *   - removePage()/removePagesByOwner()：框架与插件卸载路径，跳过否决，
 *     确保视图在插件 DLL 卸载前被移除。
 */
class UIFRAME_EXPORT CentralManager : public UiManager
{
public:
    explicit CentralManager(AppWindow* shell);
    ~CentralManager();

    /// 打开页签并激活；id 已存在时仅激活现有页并返回 true
    bool openPage(const QString& id,
                  const QString& title,
                  ViewFactory* factory,
                  const QString& owner = QString());

    /// 用户交互关闭：可被 CentralListener 否决；带重入保护
    bool closePage(const QString& id);

    /// 强制移除（不询问 listener）
    bool removePage(const QString& id);
    std::size_t removePagesByOwner(const QString& owner);

    bool activatePage(const QString& id);
    QString currentPageId() const;  ///< 无页签时返回空串
    QStringList pageIds() const;
    bool contains(const QString& id) const;

    bool addListener(CentralListener* listener);
    bool removeListener(CentralListener* listener);

    /// UiManager：强制移除该 owner 的全部页签
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(CentralManager)

    struct Page
    {
        QString  id;
        QString  owner;
        QWidget* view;
    };

    int indexOf(const QString& id) const;
    QString pageIdOf(QWidget* view) const;
    void notifyCurrentChanged();

    AppWindow*      m_window;
    QTabWidget* m_tabs;
    QList<Page> m_pages;
    QList<CentralListener*> m_listeners;
    QSet<QString> m_closing;    ///< 关闭重入保护
};

} // namespace ui
} // namespace QES

#endif // QES_UI_CENTRALMANAGER_H

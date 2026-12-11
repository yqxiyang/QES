#ifndef QES_UI_STATUSBARMANAGER_H
#define QES_UI_STATUSBARMANAGER_H

#include "UiManager.h"

#include <QList>
#include <QString>

#include <cstddef>

class QWidget;

namespace QES {
namespace ui {

class AppWindow;
struct ViewFactory;

/**
 * @brief 状态栏管理器（区域 id："statusbar"）
 *
 * 临时消息与永久控件互不干扰：showMessage 走 QStatusBar 原生消息区，
 * 永久控件用 insertPermanentWidget 按 order 插入。
 */
class UIFRAME_EXPORT StatusBarManager : public UiManager
{
public:
    explicit StatusBarManager(AppWindow* shell);
    ~StatusBarManager();

    /// 临时消息；timeoutMs 为 0 时持续显示
    void showMessage(const QString& text, int timeoutMs = 0);
    void clearMessage();

    bool addPermanentWidget(const QString& id,
                            ViewFactory* factory,
                            int order = 100,
                            const QString& owner = QString());

    bool removeWidget(const QString& id);
    std::size_t removeWidgetsByOwner(const QString& owner);

    bool contains(const QString& id) const;

    /// UiManager：按 owner 回收
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(StatusBarManager)

    struct Item
    {
        QString  id;
        QString  owner;
        int      order;
        QWidget* widget;
    };

    int indexOf(const QString& id) const;

    AppWindow*      m_window;
    QList<Item> m_items;    ///< 与状态栏永久控件顺序保持一致
};

} // namespace ui
} // namespace QES

#endif // QES_UI_STATUSBARMANAGER_H

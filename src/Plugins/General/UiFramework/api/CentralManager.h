#ifndef QES_UI_CENTRALMANAGER_H
#define QES_UI_CENTRALMANAGER_H

#include "UiManager.h"

#include <QString>

class QWidget;

namespace QES {
namespace ui {

class AppWindow;

/**
 * @brief 中央区域管理器（区域 id："central"）
 *
 * 中央区域可以托管任意 QWidget 子类（表单/画布/MDI 区域/自定义容器），
 * 不内置任何呈现模式。业务若需要页签、MDI 等多视图能力，
 * 由业务插件自行实现对应容器（如 QTabWidget/QMdiArea）后 setContent() 放入。
 *
 * 所有权：
 *   - setContent() 后内容由本管理器接管，替换时旧内容被销毁；
 *   - removeByOwner() 回收该 owner 设置的内容（卸载路径，跳过任何交互询问）。
 */
class UIFRAME_EXPORT CentralManager : public UiManager
{
public:
    explicit CentralManager(AppWindow* window);
    ~CentralManager();

    /// 设置中央内容（任意 QWidget 子类），旧内容被销毁；重复设置同一对象幂等
    bool setContent(QWidget* content, const QString& owner = QString());

    /// 当前中央内容；未设置时返回 nullptr
    QWidget* content() const;

    /// 清空中央区域（销毁当前内容）
    void clearContent();

    /// UiManager：回收该 owner 设置的内容
    void removeByOwner(const QString& owner) Q_DECL_OVERRIDE;

private:
    Q_DISABLE_COPY(CentralManager)

    AppWindow* m_window;
    QWidget*   m_content;
    QString    m_contentOwner;
};

} // namespace ui
} // namespace QES

#endif // QES_UI_CENTRALMANAGER_H

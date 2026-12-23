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
    /**
     * @brief 构造中央区域管理器
     * @param window 所属主界面
     */
    explicit CentralManager(AppWindow* window);

    /**
     * @brief 析构中央区域管理器
     *
     * 当前内容的销毁由 QMainWindow 的父子体系负责。
     */
    ~CentralManager();

    /**
     * @brief 设置中央内容（任意 QWidget 子类）
     * @param content 新内容，所有权移交本管理器；为空表示清空
     * @param owner   资源归属名（插件 json name），用于卸载回收
     * @return 设置成功返回 true；内容已是同一对象时幂等返回 true
     * @note 替换时旧内容被销毁
     */
    bool setContent(QWidget* content, const QString& owner = QString());

    /**
     * @brief 获取当前中央内容
     * @return 当前内容指针；未设置时返回 nullptr
     */
    QWidget* content() const;

    /**
     * @brief 清空中央区域
     *
     * 销毁当前内容并解除 owner 记录。
     */
    void clearContent();

    /**
     * @brief 回收该 owner 设置的中央内容
     * @param owner 资源归属名（插件 json name）
     * @note UiManager 接口实现；owner 与当前内容不匹配时不做处理
     */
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

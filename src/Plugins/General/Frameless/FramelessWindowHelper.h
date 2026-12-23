#ifndef QES_FRAMELESS_WINDOW_HELPER_H
#define QES_FRAMELESS_WINDOW_HELPER_H

#include "FramelessWindowOptions.h"

#include <QAbstractNativeEventFilter>
#include <QList>
#include <QPointer>

class QVBoxLayout;
class QWidget;

namespace QES {
namespace frameless {

class TitleBar;

/**
 * @brief 内部共享装配（不对外导出）
 *
 * 三个 Frameless* 实现文件共用同一套标题栏 / 内容区装配与 Helper 登记，
 * 避免各写一份；声明放在此内部头，实现在 FramelessWindowHelper.cpp。
 */
namespace detail {

TitleBar* installChrome(QWidget* window, QWidget** content, QVBoxLayout** root,
                        const FramelessWindowOptions& options);
void replaceContent(QWidget* area, QWidget* content);

/// 消除 DWM 在激活/失活切换时绘制的系统原生白边（fallbackRgb 为 COLORREF）
void applyFramelessDwm(QWidget* window, unsigned int fallbackRgb);

/// 模态提示闪烁：on=true 时把弹窗外框切成红色，on=false 时恢复主题原色。
/// 由 WM_NCACTIVATE 的失活/激活帧驱动，配合短定时器保证闪烁结束一定复原。
void flashPopup(QWidget* window, bool on);

} // namespace detail

/**
 * @brief 通用无边框窗口命中测试（插件内部实现，不对外导出）
 *
 * FramelessManager 只处理主窗口；本类把同一套 Windows 原生
 * WM_NCHITTEST 逻辑扩展到任意数量的 QWidget/QDialog/MessageBox：
 * 按 HWND 登记 (窗口, 标题栏, 选项)，命中时上报 8 向缩放热区或
 * HTCAPTION，由系统接管移动 / Aero Snap / 双击最大化。
 *
 * 生命周期：登记表为空时自动摘掉 native event filter，避免过滤器
 * 残留在已卸载的 DLL 上；插件卸载前由 FramelessUiListener 调 detachAll()。
 */
class FramelessWindowHelper : public QAbstractNativeEventFilter
{
public:
    static FramelessWindowHelper* instance();

    /// 由插件参数注入新窗口的默认外观
    void setDefaults(const FramelessWindowOptions& options);
    FramelessWindowOptions defaults() const;

    /// 登记一个无边框窗口；重复登记同一窗口会先摘除旧记录
    void attach(QWidget* window, TitleBar* bar, const FramelessWindowOptions& options);

    /// 摘除某窗口；登记表清空后自动卸载过滤器
    void detach(QWidget* window);

    /// 摘除全部（插件卸载 / 主窗口关闭时调用）
    void detachAll();

    bool nativeEventFilter(const QByteArray& eventType,
                           void* message,
                           long* result) Q_DECL_OVERRIDE;

private:
    FramelessWindowHelper();

    struct Entry
    {
        QPointer<QWidget> window;
        TitleBar*         bar;
        FramelessWindowOptions options;
    };

    Entry* findByHwnd(void* hwnd);

    QList<Entry> m_entries;
    bool         m_installed;
    FramelessWindowOptions m_defaults;
};

} // namespace frameless
} // namespace QES

#endif // QES_FRAMELESS_WINDOW_HELPER_H

#include "CentralManager.h"

#include "AppWindow.h"

#include <QWidget>

namespace QES {
namespace ui {

CentralManager::CentralManager(AppWindow* window)
    : UiManager(QStringLiteral("central"))
    , m_window(window)
    , m_content(nullptr)
{
}

CentralManager::~CentralManager()
{
    // 中央内容由 QMainWindow 父子体系统一销毁
}

bool CentralManager::setContent(QWidget* content, const QString& owner)
{
    if (!content || content == m_content) {
        return false;
    }

    // QMainWindow::setCentralWidget 只摘除旧 widget 不删除，旧内容显式销毁
    QWidget* old = m_content;
    m_content      = content;
    m_contentOwner = owner;
    m_window->setCentralWidget(content);
    content->setParent(m_window);

    if (old) {
        old->hide();
        delete old;
    }
    return true;
}

QWidget* CentralManager::content() const
{
    return m_content;
}

void CentralManager::clearContent()
{
    if (!m_content) {
        return;
    }
    // takeCentralWidget() 摘除但不删除，由本管理器销毁
    QWidget* old = m_window->takeCentralWidget();
    m_content = nullptr;
    m_contentOwner.clear();
    if (old) {
        old->hide();
        delete old;
    }
}

void CentralManager::removeByOwner(const QString& owner)
{
    if (m_content && m_contentOwner == owner) {
        clearContent();
    }
}

} // namespace ui
} // namespace QES

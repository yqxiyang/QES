#include "UiManager.h"

namespace QES {
namespace ui {

UiManager::UiManager(const QString& id)
    : m_id(id)
{
}

UiManager::~UiManager()
{
}

QString UiManager::id() const
{
    return m_id;
}

void UiManager::shutdown()
{
}

QAction* UiManager::action(const QString&) const
{
    return nullptr;
}

} // namespace ui
} // namespace QES

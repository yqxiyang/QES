#include "CentralListener.h"

namespace QES {
namespace ui {

CentralListener::~CentralListener()
{
}

bool CentralListener::onPageClosing(const QString& pageId)
{
    Q_UNUSED(pageId);
    return true;
}

void CentralListener::onCurrentPageChanged(const QString& pageId)
{
    Q_UNUSED(pageId);
}

} // namespace ui
} // namespace QES

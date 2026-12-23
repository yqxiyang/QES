#include "NetworkIoModule.h"

#include "NetworkManager.h"

NetworkIoModule::NetworkIoModule()
    : QES::ServiceModule()
{
}

NetworkIoModule::~NetworkIoModule()
{
    // 与桥接类一致：派生类析构前先停止接收，避免销毁过程中仍有 handler 进入
    QES::Subscriber::shutdown();
}


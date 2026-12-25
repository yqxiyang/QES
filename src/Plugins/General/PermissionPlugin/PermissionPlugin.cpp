#include "PermissionPlugin.h"
#include "PermissionClient.h"

#include <PermissionManager.h>

#include <QESCore/Log.h>

PermissionPlugin::PermissionPlugin(QObject* parent)
    : QES::ui::UiExtension(parent)
{
}

QES::ui::AppWindowListener* PermissionPlugin::createListener()
{
    // 权限核心由 Application 在启动阶段固定初始化（不受本插件 enable 配置影响，
    // 也不依赖本插件是否加载）：建表/迁移、播种默认数据、校验解锁串并激活。
    // 本插件只负责界面交互：由 UiExtension 注入 ownerName / plugin 后在
    // onWindowReady() 装配登录窗与管理界面；若本次启动因合法解锁串跳过权限
    // 加载，PermissionClient 不会启用门禁与登录窗。
    PermissionManager* manager = PermissionManager::instance();
    if (!manager->isActive() && !manager->isBypassed()) {
        QES_LOGE("PermissionPlugin: 权限核心未就绪: %s",
                 manager->lastError().toUtf8().constData());
    }
    return new PermissionClient();
}

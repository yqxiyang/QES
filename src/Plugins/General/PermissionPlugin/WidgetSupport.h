#ifndef QES_PERMISSION_WIDGETSUPPORT_H
#define QES_PERMISSION_WIDGETSUPPORT_H

// ======================================================================
// 权限管理界面公用小工具（插件内部头，不导出）
// ======================================================================
// 用户 / 角色 / 权限点三页共享的「列表填充、选中恢复、勾选读取」逻辑，
// 避免每个界面各自复制同一段循环。角色/用户 id 为 quint32，权限点 key
// 为 QString，模板按字段类型自动推导。

#include <PermissionTypes.h>

#include <QFont>
#include <QHash>
#include <QList>
#include <QListWidget>
#include <QListWidgetItem>
#include <QString>
#include <QStringList>
#include <QTreeWidget>
#include <QTreeWidgetItem>

namespace Permission {
namespace detail {

/// 往单列列表填充条目：文本来自 label(item)，id/key 存在 Qt::UserRole
template <typename T, typename IdFn, typename LabelFn>
inline void fillList(QListWidget* list, const QList<T>& items,
                     IdFn idFn, LabelFn labelFn)
{
    list->blockSignals(true);
    list->clear();
    for (const T& v : items) {
        QListWidgetItem* item = new QListWidgetItem(labelFn(v));
        item->setData(Qt::UserRole, idFn(v));
        list->addItem(item);
    }
    list->blockSignals(false);
}

/// 往可勾选列表填充条目，并勾选 selected 中的 id/key
template <typename T, typename IdFn, typename LabelFn, typename IdList>
inline void fillCheckList(QListWidget* list, const QList<T>& items,
                          IdFn idFn, LabelFn labelFn, const IdList& selected)
{
    list->clear();
    for (const T& v : items) {
        const auto id = idFn(v);
        QListWidgetItem* item = new QListWidgetItem(labelFn(v));
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(selected.contains(id) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, id);
        list->addItem(item);
    }
}

/// 读取可勾选列表中已勾选的整数 id
inline QList<quint32> checkedIds(const QListWidget* list)
{
    QList<quint32> ids;
    for (int i = 0; i < list->count(); ++i) {
        const QListWidgetItem* item = list->item(i);
        if (item->checkState() == Qt::Checked)
            ids.append(item->data(Qt::UserRole).toUInt());
    }
    return ids;
}

/// 读取可勾选列表中已勾选的字符串 key（权限点授权）
inline QStringList checkedKeys(const QListWidget* list)
{
    QStringList keys;
    for (int i = 0; i < list->count(); ++i) {
        const QListWidgetItem* item = list->item(i);
        if (item->checkState() == Qt::Checked)
            keys.append(item->data(Qt::UserRole).toString());
    }
    return keys;
}

/// 列表重建后恢复选中：优先按刚保存的名称（pendingName）定位，其次保持
/// 原来的 id，都找不到时选第一行。返回是否选中了某一行。
template <typename T, typename IdFn, typename NameFn>
inline bool restoreSelected(QListWidget* list, const QList<T>& items,
                            IdFn idFn, NameFn nameFn,
                            quint32 previousId, const QString& pendingName)
{
    quint32 targetId = previousId;
    if (!pendingName.isEmpty()) {
        targetId = 0;
        for (const T& v : items) {
            if (nameFn(v) == pendingName) {
                targetId = idFn(v);
                break;
            }
        }
        if (!targetId)
            targetId = previousId;
    }
    if (targetId) {
        for (int i = 0; i < list->count(); ++i) {
            if (list->item(i)->data(Qt::UserRole).toUInt() == targetId) {
                list->setCurrentItem(list->item(i));
                return true;
            }
        }
    }
    if (list->count() > 0) {
        list->setCurrentRow(0);
        return true;
    }
    return false;
}

/// 权限树节点文案：插件分组只显示插件名，叶子显示「名称 [类型]」
inline QString permissionPointLabel(const PermissionPoint& p)
{
    if (p.permissionType == PermissionType::Group)
        return p.permissionPointName;
    return p.permissionPointName + QStringLiteral(" [")
           + Permission::permissionTypeName(p.permissionType) + QStringLiteral("]");
}

/// 递归设置子树勾选态（用于整组勾选 / 取消）
inline void setItemCheckRecursive(QTreeWidgetItem* item, Qt::CheckState state)
{
    if (!item) return;
    item->setCheckState(0, state);
    for (int i = 0; i < item->childCount(); ++i)
        setItemCheckRecursive(item->child(i), state);
}

/// 由子项勾选态自底向上汇总父项（全选->Checked，部分->PartiallyChecked，无->Unchecked）
/// 注意：权限树节点一律不设置 Qt::ItemIsAutoTristate —— 该标志会让 Qt 在
/// 某子项变化时把父项改成 PartiallyChecked 并继续向下传播，把未勾选的兄弟
/// 节点也污染成 PartiallyChecked，最终导致保存时什么都收集不到。三态聚合
/// 完全由本函数与 setItemCheckRecursive 显式控制。
inline void syncParentCheckState(QTreeWidgetItem* parent)
{
    if (!parent) return;
    for (int i = 0; i < parent->childCount(); ++i)
        syncParentCheckState(parent->child(i));
    if (parent->childCount() == 0) return;
    int checked = 0;
    int partial = 0;
    for (int i = 0; i < parent->childCount(); ++i) {
        const Qt::CheckState st = parent->child(i)->checkState(0);
        if (st == Qt::Checked) ++checked;
        else if (st == Qt::PartiallyChecked) ++partial;
    }
    Qt::CheckState state = Qt::Unchecked;
    if (checked == parent->childCount())
        state = Qt::Checked;
    else if (checked > 0 || partial > 0)
        state = Qt::PartiallyChecked;
    if (parent->checkState(0) != state)
        parent->setCheckState(0, state);
}

/// 按 parentKey 构建权限树并恢复勾选：
///   * 顶级第一项为「全部权限 [*]」（超级权限，勾选时视为全选）；
///   * selected 含父节点 key 时整棵子树勾选；含叶子 key 时只勾对应项；
///   * 父子节点均支持三态：父节点可全选插件，也可呈现/操作部分勾选。
inline void fillPermissionTree(QTreeWidget* tree,
                               const QList<PermissionPoint>& points,
                               const QStringList& selected,
                               const QString& superKey)
{
    tree->blockSignals(true);
    tree->clear();

    QTreeWidgetItem* superItem = new QTreeWidgetItem(tree);
    superItem->setText(0, QStringLiteral("全部权限 [") + superKey + QStringLiteral("]"));
    superItem->setData(0, Qt::UserRole, superKey);
    superItem->setFlags(superItem->flags() | Qt::ItemIsUserCheckable);
    superItem->setCheckState(0, selected.contains(superKey) ? Qt::Checked : Qt::Unchecked);
    QFont boldFont = superItem->font(0);
    boldFont.setBold(true);
    superItem->setFont(0, boldFont);

    QHash<QString, QTreeWidgetItem*> items;
    for (const PermissionPoint& p : points) {
        if (p.permissionKey.isEmpty() || p.permissionKey == superKey)
            continue;
        QTreeWidgetItem* item = new QTreeWidgetItem();
        item->setText(0, permissionPointLabel(p));
        item->setData(0, Qt::UserRole, p.permissionKey);
        // 不设 Qt::ItemIsAutoTristate：父子联动由 onPointCheckChanged 显式处理
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(0, Qt::Unchecked);
        items.insert(p.permissionKey, item);
    }
    for (const PermissionPoint& p : points) {
        if (p.permissionKey.isEmpty() || p.permissionKey == superKey)
            continue;
        QTreeWidgetItem* item = items.value(p.permissionKey);
        QTreeWidgetItem* parentItem = p.parentKey.isEmpty()
                                          ? nullptr : items.value(p.parentKey, nullptr);
        if (parentItem && parentItem != item)
            parentItem->addChild(item);
        else
            tree->addTopLevelItem(item);
    }
    tree->expandAll();
    //重绘权限勾选状态

    for (const QString& key : selected) {
        if (QTreeWidgetItem* item = items.value(key))
            setItemCheckRecursive(item, Qt::Checked);
    }
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem* top = tree->topLevelItem(i);
        if (top != superItem)
            syncParentCheckState(top);
    }

    tree->blockSignals(false);
}

/// 递归收集最小化授权 key：整组全勾只存父节点 key，部分勾选只存勾中的子项
inline void collectCheckedKeys(const QTreeWidgetItem* item, QStringList& out)
{
    if (!item) return;
    const Qt::CheckState state = item->checkState(0);
    if (state == Qt::Unchecked) return;
    const QString key = item->data(0, Qt::UserRole).toString();
    if (item->childCount() == 0) {
        if (state == Qt::Checked && !key.isEmpty())
            out.append(key);
        return;
    }
    if (state == Qt::Checked) {
        // 存父节点而非逐个展开子节点：以后插件新增权限点自动继承整组授权
        if (!key.isEmpty())
            out.append(key);
        return;
    }
    for (int i = 0; i < item->childCount(); ++i)
        collectCheckedKeys(item->child(i), out);
}

inline QStringList checkedPermissionKeys(const QTreeWidget* tree, const QString& superKey)
{
    QStringList keys;
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        const QTreeWidgetItem* item = tree->topLevelItem(i);
        if (item->data(0, Qt::UserRole).toString() == superKey) {
            if (item->checkState(0) == Qt::Checked)
                return QStringList() << superKey;
            continue;
        }
        collectCheckedKeys(item, keys);
    }
    return keys;
}

} // namespace detail
} // namespace Permission

#endif // QES_PERMISSION_WIDGETSUPPORT_H

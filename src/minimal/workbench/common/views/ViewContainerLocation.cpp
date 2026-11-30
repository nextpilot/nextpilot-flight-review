#include "workbench/common/views/ViewContainerLocation.h"

#include <QHash>

namespace nextpilot::plotscope::workbench {

namespace {

// 旧名 → 视图容器位置的一次性迁移表。
// 新增代码不写旧名；这张表只服务 JSON / IPC / 旧持久化读取边界。
const QHash<QString, ViewContainerLocation> &aliasMap()
{
    static const QHash<QString, ViewContainerLocation> map = {
        {QStringLiteral("dock.left"), ViewContainerLocation::Sidebar},
        {QStringLiteral("dock.right"), ViewContainerLocation::AuxiliaryBar},
        {QStringLiteral("dock.bottom"), ViewContainerLocation::Panel},
        {QStringLiteral("dock.diagnostics"), ViewContainerLocation::Panel},
        // 旧枚举名：
        {QStringLiteral("primarySidebar"), ViewContainerLocation::Sidebar},
        {QStringLiteral("secondarySidebar"), ViewContainerLocation::AuxiliaryBar},
        // 旧 area 词：
        {QStringLiteral("bottom"), ViewContainerLocation::Panel},
        {QStringLiteral("auxiliary"), ViewContainerLocation::AuxiliaryBar},
    };
    return map;
}

} // namespace

QString viewContainerLocationName(ViewContainerLocation location)
{
    switch (location)
    {
        case ViewContainerLocation::Sidebar: return QStringLiteral("sidebar");
        case ViewContainerLocation::Panel: return QStringLiteral("panel");
        case ViewContainerLocation::AuxiliaryBar: return QStringLiteral("auxiliaryBar");
    }
    return QStringLiteral("sidebar");
}

ViewContainerLocation toViewContainerLocation(const QString &name)
{
    const QString key = name.trimmed();
    if (key == QStringLiteral("sidebar"))
        return ViewContainerLocation::Sidebar;
    if (key == QStringLiteral("panel"))
        return ViewContainerLocation::Panel;
    if (key == QStringLiteral("auxiliaryBar"))
        return ViewContainerLocation::AuxiliaryBar;

    const QHash<QString, ViewContainerLocation> &aliases = aliasMap();
    const auto it = aliases.constFind(key);
    if (it != aliases.constEnd())
        return it.value();

    // 未知名兜底 Sidebar：activitybar / editor / canvas.* 均已退役（不是容器位置）。
    // 不做运行期白名单校验——枚举是编译期概念，边界只做降级。
    return ViewContainerLocation::Sidebar;
}

} // namespace nextpilot::plotscope::workbench

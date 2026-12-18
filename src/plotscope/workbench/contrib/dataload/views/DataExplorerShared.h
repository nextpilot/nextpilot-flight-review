#pragma once

// DataExplorer 命令层与视图层的共享契约（内部头，仅 contrib/dataload 内使用）。
//
// 原 DataExplorerContribution.cpp 是 3347 行巨型文件，把「命令 handler」与「数据源树
// widget」塞在一起。拆成 DataExplorerContribution.cpp（命令层）与 DataExplorerTree.cpp
// （视图层）后，两层共用同一批命令 id、树节点角色常量和几个薄辅助。这些是契约，必须有
// 单一真相源，故集中在此；helper 用 inline 避免多 TU 定义冲突。
//
// widget 只按 id 通过命令总线调用（executeCommandValue），不直接 include 命令 handler，
// 保持视图与领域命令解耦。

#include "Dataset.h"
#include "Source.h"
#include "platform/commands/common/commands.h"
#include "platform/dialogs/common/dialogs.h"
#include "platform/notification/common/notification.h"
#include "workbench/services/editor/common/editorService.h"

#include <Qt>
#include <QJsonObject>
#include <QRegularExpression>
#include <QString>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>

namespace nextpilot::plotscope::contrib::data {
// 从 accessor 解析通知/文件对话框服务（命令层与视图装配两层共用；inline 避免多 TU 定义冲突）。
// 未注册（headless/测试容器）时返回 nullptr，调用处跳过提示/文件选择——headless 安全默认。
inline notification::INotificationService *notifierFrom(const instantiation::ServicesAccessor &accessor)
{
    return accessor.get(workbench::Extensions::NotificationService);
}

inline dialogs::IFileDialogService *fileDialogsFrom(const instantiation::ServicesAccessor &accessor)
{
    return accessor.get(workbench::Extensions::FileDialogService);
}

namespace explorer {

// ---- 命令 id 契约（单一真相源）----
inline constexpr const char *kOwner = "core.dataExplorer";
inline constexpr const char *kActivityId = "workbench.view.data";
inline constexpr const char *kContainerId = "workbench.data";
inline constexpr const char *kViewId = "workbench.data.datasetTree";
inline constexpr const char *kCmdOpenTable = "data.table.open";
inline constexpr const char *kCmdRemoveSource = "data.remove";
inline constexpr const char *kCmdPauseSource = "data.pause";
inline constexpr const char *kCmdResumeSource = "data.resume";
inline constexpr const char *kCmdActivateChannel = "data.channel.activate";
inline constexpr const char *kCmdRenameSource = "data.source.rename";
inline constexpr const char *kCmdSourceInfo = "data.source.info";
inline constexpr const char *kCmdRemoveAll = "data.removeAll";
inline constexpr const char *kCmdExportCsv = "data.export.csv";
inline constexpr const char *kCmdExportSnapshot = "data.exportSnapshot";
inline constexpr const char *kCmdClearCache = "data.clearCache";
inline constexpr const char *kCmdCacheStats = "data.cache.stats";
inline constexpr const char *kCmdReload = "data.reload";
inline constexpr const char *kCmdRecent = "data.recent";
inline constexpr const char *kCmdDerive = "data.derive";
inline constexpr const char *kCmdFilter = "data.filter";
inline constexpr const char *kCmdState = "data.state";
inline constexpr const char *kCmdDeriveList = "data.derive.list";
inline constexpr const char *kCmdDeriveRemove = "data.derive.remove";
inline constexpr const char *kCmdExpandColumns = "plot.expandColumns";
inline constexpr const char *kCmdOverlaySame = "plot.overlaySame";
inline constexpr const char *kCmdCompareSame = "plot.compareSame";
inline constexpr const char *kCmdAlign = "plot.align";
inline constexpr const char *kCmdTimeAlign = "data.time.align";
inline constexpr const char *kCmdOffsetSet = "plot.offset.set";
inline constexpr const char *kCmdLiveConnect = "data.live.connect";
inline constexpr const char *kCmdLiveStats = "data.live.stats";
inline constexpr const char *kCmdLivePause = "data.live.pause";
inline constexpr const char *kCmdLiveDisconnect = "data.live.disconnect";
inline constexpr const char *kCmdRecordStart = "data.record.start";
inline constexpr const char *kCmdRecordStop = "data.record.stop";
inline constexpr const char *kCmdRecordList = "data.record.list";
inline constexpr const char *kCmdRecordWrite = "data.record.write";
inline constexpr const char *kCmdLoad = "data.load";
inline constexpr const char *kCmdLoadPick = "data.load.pick";
inline constexpr const char *kCmdOpenSettings = "workbench.action.openSettings";
inline constexpr const char *kCmdParams = "data.params";
inline constexpr const char *kCmdSourceList = "data.source.list";
inline constexpr const char *kCmdConfig = "data.config";
inline constexpr const char *kCmdRateSet = "data.rate.set";
inline constexpr const char *kCmdDeriveRefresh = "data.derive.refresh";
inline constexpr const char *kCmdTransformSet = "data.transform.set";
inline constexpr const char *kCmdTransformClear = "data.transform.clear";
inline constexpr const char *kCmdWorkspaceList = "data.workspace.list";
inline constexpr const char *kCmdWorkspaceSave = "data.workspace.save";
inline constexpr const char *kCmdWorkspaceRestore = "data.workspace.restore";
inline constexpr const char *kCmdConnect = "data.connect";
inline constexpr const char *kCmdDisconnect = "data.disconnect";
inline constexpr const char *kCmdReconnect = "data.reconnect";
inline constexpr const char *kCmdSourceProperties = "data.source.properties";
inline constexpr const char *kCmdSeries = "data.series";
inline constexpr const char *kCmdExport = "data.export";
inline constexpr const char *kCmdMarker = "data.marker";
inline constexpr int kRecentMax = 8;
inline constexpr const char *kRecentKey = "data/recentFiles";

// ---- 树节点角色（命令层 executeSourceInfo 与视图层共用）----
inline constexpr int kRoleDatasetId = Qt::UserRole + 1;
inline constexpr int kRoleTable = Qt::UserRole + 2;
inline constexpr int kRoleColumn = Qt::UserRole + 3;
inline constexpr int kRoleSourceId = Qt::UserRole + 4;
inline constexpr int kRoleNodeKind = Qt::UserRole + 5;
inline constexpr int kRoleSourceActive = Qt::UserRole + 6;
inline constexpr int kRoleSourceKind = Qt::UserRole + 7;
inline constexpr int kRoleParamName = Qt::UserRole + 8;
inline constexpr int kRoleParamValue = Qt::UserRole + 9;

// ---- 共享薄辅助 ----
inline QString stateText(dataengine::SourceState state)
{
    switch (state)
    {
        case dataengine::SourceState::Opening: return QStringLiteral("打开中");
        case dataengine::SourceState::Streaming: return QStringLiteral("运行中");
        case dataengine::SourceState::Paused: return QStringLiteral("已暂停");
        case dataengine::SourceState::Closed: return QStringLiteral("已加载");
        case dataengine::SourceState::Error: return QStringLiteral("错误");
    }
    return QStringLiteral("未知");
}

// 键值表（参数/消息载体）：含 Text 列且有行。字段视图据此把参数表从通道树里剔除。
// 文件名净化：外部数据（表名/sheet 名来自解析结果，不可信）不得携带路径分隔符
// 或非法字符写出目录外（路径穿越防御）。空结果回退 "table"。
inline QString safeFileName(const QString &name)
{
    static const QRegularExpression kIllegal{QStringLiteral(R"([\\/:*?"<>|])")};
    QString cleaned = name;
    cleaned.remove(kIllegal);
    cleaned = cleaned.trimmed();
    return cleaned.isEmpty() ? QStringLiteral("table") : cleaned;
}

inline bool isKeyValueTable(const dataengine::Table *t)
{
    if (!t || t->rows <= 0 || t->columns.isEmpty())
        return false;
    for (const auto &c : t->columns)
        if (c.type == dataengine::ValueType::Text)
            return true;
    return false;
}

// 按 id 执行命令（VSCode：commands.executeCommand）。未注册返回 false，调用方优雅降级。
inline bool executeIfRegistered(const QString &id, const QVariantMap &args = {})
{
    if (!commands::commandsRegistry().hasHandler(id))
        return false;
    commands::commandsRegistry().executeById(id, args);
    return true;
}

inline QVariant executeCommandValue(const QString &id, const QVariantMap &args = {})
{
    return commands::commandsRegistry().executeById(id, args);
}

// ---- 内置派生配方（命令层注册菜单、视图层右键菜单共用）----
struct DeriveRecipe
{
    const char *id;
    const char *label;
    const char *params;
};
inline constexpr DeriveRecipe kDeriveRecipes[] = {
    {"absolute", "绝对值", "{}"},
    {"normalize", "归一化", "{}"},
    {"scale", "缩放/偏移", "{\"value_scale\":1,\"value_offset\":0}"},
    {"derivative", "微分", "{}"},
    {"integral", "积分", "{}"},
    {"moving_average", "滑动平均", "{\"window\":10}"},
    {"moving_rms", "滑动均方根", "{\"window\":10}"},
    {"moving_variance", "滑动方差", "{\"window\":10}"},
};
inline constexpr int kDeriveCap = 200000; // 内存铁律：分析结果常驻内存与数据规模无关

} // namespace explorer
} // namespace nextpilot::plotscope::contrib::data

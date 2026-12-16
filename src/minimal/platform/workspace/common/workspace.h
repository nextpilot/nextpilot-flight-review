#pragma once

// VSCode `IWorkspaceContextService`（platform/workspace/common/workspace.ts）的 C++ 1:1 对位。
//
// 基准词汇表：URI / IWorkspace / IWorkspaceFolder / WorkbenchState / WorkspaceIdentifier。
// C++ 承载差异（合法例外，登记）：
//   - URI → QString 本地路径（本仓无 URI 值类型传工作区根，toResource 用 QDir 拼接）。
//   - Promise<IWorkspace> → 同步 IWorkspace 返回（getCompleteWorkspace/getWorkspace 同形）。
//   - Event<T> → foundation::Event<T>（base/common/event.h 的统一事件承载，返回 IDisposable 退订）。
// 方法名、枚举名、数据结构名逐字对齐基准；本仓额外的简化只读面（workspaceFolders/rootPath/
// isMultiRoot/isEmpty/indexOf）保留为兼容 facade，注释标明非字面对位，不冒充当基准 API。
//
// 纯接口/数据结构，无 QWidget、无上层依赖；platform 层 headless 可测。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <QDir>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

namespace nextpilot::plotscope::workspace {

// 对位基准 workspace.ts:234 WorkbenchState。
enum class WorkbenchState
{
    EMPTY = 1, // 空窗口或打开文件
    FOLDER,    // 打开单个文件夹
    WORKSPACE, // 打开多根工作区
};

// 对位基准 workspace.ts:307 IWorkspaceFolderData。
struct IWorkspaceFolderData
{
    QString uri;  // 承载 URI：本地路径字符串
    QString name; // 缺省为 uri 的 basename
    int index = 0;
};

// 对位基准 workspace.ts:326 IWorkspaceFolder：toResource(relativePath) -> URI。
struct IWorkspaceFolder : IWorkspaceFolderData
{
    // 对位基准 toResource = joinPath(this.uri, relativePath)。
    QString toResource(const QString &relativePath) const
    {
        return QDir::cleanPath(uri + QLatin1Char('/') + relativePath);
    }
};

// 对位基准 workspace.ts:260 IWorkspace。
struct IWorkspace
{
    QString id;                           // 唯一标识
    std::optional<QString> uri;           // 工作区自身位置（多根配置文件/单文件夹/空）
    QList<IWorkspaceFolder> folders;      // 根文件夹列表
    bool transient = false;               // 临时工作区
    std::optional<QString> configuration; // 工作区配置文件位置
    std::optional<QString> name;          // 展示名
};

// 对位基准 workspace.ts:240/254 文件夹变更事件。Promise join → C++ 同步回调承载。
struct IWorkspaceFoldersWillChangeEvent
{
    struct IWorkspaceFoldersChangeEvent
    {
        QList<IWorkspaceFolder> added;
        QList<IWorkspaceFolder> removed;
        QList<IWorkspaceFolder> changed;
    } changes;
    bool fromCache = false;
    std::optional<bool> isFolderLocationChange;
    // 对位基准 join(promise)：C++ 以可排入"变更完成回调"的方式承载（同步执行）。
    std::function<void(std::function<void()>)> join = [](std::function<void()> fn) {
        if (fn)
            fn();
    };
};

// 对位基准 workspace.ts:254 IWorkspaceFoldersChangeEvent（顶层，便于监听者单列使用）。
using WorkspaceFoldersChangeEvent = IWorkspaceFoldersWillChangeEvent::IWorkspaceFoldersChangeEvent;

// 对位基准 workspace.ts:119/130/138 三种工作区标识。
struct ISingleFolderWorkspaceIdentifier
{
    QString id;
    QString uri; // 承载 URI：单目录路径
};
struct IWorkspaceIdentifier
{
    QString id;
    QString configPath; // 多根工作区配置文件路径
};
struct IEmptyWorkspaceIdentifier
{
    QString id;
};

// 对位基准 workspace.ts:18 IWorkspaceContextService。
// 只读取回 + 变更事件；切换工作区属 workbench 层编辑服务职责（基准同此边界）。
// 本仓增设 setFolders（基准由 WorkspaceService 接收 folder 变更）让事件有真实触发点，
// 避免"声明 onDidChange* 却永不 fire"的空壳事件。
class IWorkspaceContextService
{
public:
    virtual ~IWorkspaceContextService() = default;

    // --- 基准事件（workspace.ts:25-40）---
    virtual foundation::Event<WorkbenchState> onDidChangeWorkbenchState() const = 0;
    virtual foundation::Event<void> onDidChangeWorkspaceName() const = 0;
    virtual foundation::Event<WorkspaceFoldersChangeEvent> onDidChangeWorkspaceFolders() const = 0;
    virtual foundation::Event<IWorkspaceFoldersWillChangeEvent> onWillChangeWorkspaceFolders() const = 0;

    // --- 基准方法（workspace.ts:45-81）---
    virtual IWorkspace getWorkspace() const = 0;
    virtual WorkbenchState getWorkbenchState() const = 0;
    virtual std::optional<IWorkspaceFolder> getWorkspaceFolder(const QString &resource) const = 0;
    virtual bool isCurrentWorkspace(const QString &workspaceIdOrFolder) const = 0;
    virtual bool isInsideWorkspace(const QString &resource) const = 0;
    virtual bool hasWorkspaceData() const = 0;

    // --- 本仓兼容 facade（非字面对位；保留不破坏既有消费端）---
    virtual QStringList workspaceFolders() const = 0;
    virtual QString rootPath() const = 0;
    virtual bool isMultiRoot() const = 0;
    virtual bool isEmpty() const = 0;
    virtual int indexOf(const QString &folder) const = 0;
};

} // namespace nextpilot::plotscope::workspace

// 稳定 typeTag：避免同名字符串被误当另一类型取用（特化必须在所属命名空间内）。
namespace nextpilot::plotscope::storage {

// 对位 VSCode `platform/workspace/common/workspace.ts:113` 的 `IBaseWorkspaceIdentifier`。
// 基准分三态：IWorkspaceIdentifier（多根，configPath）、ISingleFolderWorkspaceIdentifier
// （单目录，uri）、IEmptyWorkspaceIdentifier（空窗口）。本仓裸壳只开空窗口，故只承载 id；
// workspace.h 已补齐三态结构，storage 消费面（IAnyWorkspaceIdentifier）保持单 id 化简，
// 由 workspace::{IWorkspaceIdentifier,ISingleFolderWorkspaceIdentifier,IEmptyWorkspaceIdentifier} 承载完整形态。
inline constexpr const char *EMPTY_WINDOW_WORKSPACE_ID = "empty-window";

struct IAnyWorkspaceIdentifier
{
    QString id;
};

} // namespace nextpilot::plotscope::storage

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<workspace::IWorkspaceContextService>
{
    static QString value() { return QStringLiteral("contextService"); }
};
} // namespace nextpilot::plotscope::instantiation

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::workspace::IWorkspaceContextService>
    WorkspaceService{"contextService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

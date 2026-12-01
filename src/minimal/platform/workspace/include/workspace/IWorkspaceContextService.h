#pragma once

// VSCode `IWorkspaceContextService`（platform/workspace/common/workspace.ts）的语义级简化。
//
// 官方接口以 URI / IWorkspace / WorkbenchState 为词汇表（getWorkspace()/getWorkbenchState()/
// getWorkspaceFolder(resource)）。此处是 minimal 场景的化简：用 QString 本地路径、无 URI 类型，
// 方法名是本项目自定（非官方字面 API），只求语义对位——这是明确记录的非字面对位项。
//
// 只读的工作区上下文：根文件夹列表、单/多根判定、根路径。
// 官方同名接口没有 setter——切换工作区属 workbench 层编辑服务职责；
// 本服务只读，文件夹在组合根构造时注入（见 WorkspaceService）。
// 纯接口，无 QObject；platform 层无 QWidget、无上层依赖，headless 可测。

#include "ServiceIdentifier.h"

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workspace {

class IWorkspaceContextService
{
public:
    virtual ~IWorkspaceContextService() = default;

    // 工作区根文件夹（规范化后的本地路径；空 = 未打开工作区）。
    virtual QStringList workspaceFolders() const = 0;

    // 单根返回根路径；多根或未打开返回空字符串。
    // 用 rootPath 而非官方 rootUri：返回的是本地路径字符串，不是 file:// URI，
    // 命名上如实反映这一化简，避免误以为实现了 URI 语义。
    virtual QString rootPath() const = 0;

    virtual bool isMultiRoot() const = 0;
    virtual bool isEmpty() const = 0;

    // folder 在列表中的下标；未命中返回 -1。
    virtual int indexOf(const QString &folder) const = 0;
};

} // namespace nextpilot::plotscope::workspace

// 稳定 typeTag：避免同名字符串被误当另一类型取用（特化必须在所属命名空间内）。
namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<workspace::IWorkspaceContextService>
{
    static QString value() { return QStringLiteral("vscode.workspace"); }
};
} // namespace nextpilot::plotscope::instantiation

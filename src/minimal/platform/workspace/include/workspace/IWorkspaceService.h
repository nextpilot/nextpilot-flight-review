#pragma once

// VSCode `IWorkspaceService`（platform/workspace/common）的最小对位。
//
// 只描述"当前工作区是什么"这份只读上下文：根文件夹列表、单/多根判定、根 uri。
// 不自建配置存储——section 配置经注入的 ConfigurationService 读取（见实现）。
// 纯接口，无 QObject；platform 层无 QWidget、无上层依赖，headless 可测。

#include "ServiceIdentifier.h"

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workspace {

class IWorkspaceService
{
public:
    virtual ~IWorkspaceService() = default;

    // 工作区根文件夹（规范化后的本地路径；空 = 未打开工作区）。
    virtual QStringList workspaceFolders() const = 0;
    virtual void setWorkspaceFolders(const QStringList &folders) = 0;

    // 单根返回根路径；多根或未打开返回空字符串。
    virtual QString rootUri() const = 0;

    virtual bool isMultiRoot() const = 0;
    virtual bool isEmpty() const = 0;

    // folder 在列表中的下标；未命中返回 -1。
    virtual int indexOf(const QString &folder) const = 0;
};

} // namespace nextpilot::plotscope::workspace

// 稳定 typeTag：避免同名字符串被误当另一类型取用（特化必须在所属命名空间内）。
namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<workspace::IWorkspaceService>
{
    static QString value() { return QStringLiteral("vscode.workspace"); }
};
} // namespace nextpilot::plotscope::instantiation

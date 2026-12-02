#pragma once

// view provider 表：一个 viewId 一个内容工厂，先到者为准；按 owner 整批撤。
//
// 对位 VSCode 的两处注册面（本仓合并为一个通用表，因为只有 QWidget factory，
// 没有 webview / tree 之分）：
// - `IWebviewViewService.add(viewId, provider)`（workbench/contrib/webviewView）
// - `ITreeViewService.registerTreeDataProvider(viewId, provider)`（workbench/contrib/treeView）
// VSCode 没有单独的 "view provider registry" 类，本类名是本仓适配，不属 VSCode 原名。

#include "workbench/common/include/ICommands.h"
#include "workbench/common/include/IViewsService.h"

#include <QHash>
#include <QString>

class QWidget;

namespace nextpilot::plotscope::workbench {

class Workbench;

class ViewProviderRegistry
{
public:
    using ViewFactory = nextpilot::plotscope::workbench::ViewFactory;

    struct ProviderEntry
    {
        ViewFactory factory;
        QString owner; // 注册者，卸载时按它整批撤
        bool valid() const { return factory != nullptr; }
    };

    bool add(const QString &viewId, ViewFactory factory, const QString &owner);
    int unregisterOwner(const QString &owner);
    const ProviderEntry *provider(const QString &viewId) const;
    QWidget *create(const QString &viewId, nextpilot::plotscope::workbench::Workbench &workbench,
                    nextpilot::plotscope::workbench::ICommands &executor, QWidget *parent) const;

private:
    QHash<QString, ProviderEntry> m_providers;
};

} // namespace nextpilot::plotscope::workbench

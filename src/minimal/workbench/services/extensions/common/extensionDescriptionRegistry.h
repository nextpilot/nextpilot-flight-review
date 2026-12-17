#pragma once

// 内置扩展静态描述：IExtensionDescription 已按基准归位 platform/extensions/common/extensions.ts
// 同名文件（本文件 include 转发）。identifier 是唯一主键，contributes 是该扩展唯一一份
// UI 声明（owner 即 identifier）。
//
// 与 VSCode 的对应（字段级见 extensions.h 的 IExtensionDescription 注释）：
//   identifier     ↔ IExtensionDescription.identifier
//   name            ↔ IExtensionDescription.displayName
//   version         ↔ IExtensionDescription.version
//   dependencies    ↔ IExtensionDescription.extensionDependencies（依赖的 identifier）
//   activationEvents↔ IExtensionDescription.activationEvents（"*" / "onStartupFinished" /
//                     "onCommand:<id>"）
//   contributes     ↔ package.json 的 contributes 字段（IExtensionContributions 纯数据）
//
// 工厂/激活入口不塞进 description：注册 API 走 ExtensionRegistry::registerBuiltinExtension，
// 激活归装配层 ExtensionService（对位 AbstractExtensionService.activateExtension）。

#include "platform/extensions/common/extensions.h"
#include "workbench/common/contributions.h"

#include <QString>
#include <QStringList>
#include <algorithm>

namespace nextpilot::plotscope::workbench {

// 从已登记扩展描述聚合 Ribbon 页/组声明（纯数据；VSCode 口径：工作台只读 contributes）。
inline QList<RibbonPageDescriptor> ribbonPagesOf(const QList<IExtensionDescription> &extensions)
{
    QList<RibbonPageDescriptor> out;
    for (const IExtensionDescription &ext : extensions)
        for (const RibbonPageDescriptor &page : ext.contributes.ribbonPages)
            out.append(page);
    std::sort(out.begin(), out.end(), [](const RibbonPageDescriptor &a, const RibbonPageDescriptor &b) {
        return a.order == b.order ? a.id < b.id : a.order < b.order;
    });
    return out;
}

inline QList<RibbonGroupDescriptor> ribbonGroupsOf(const QList<IExtensionDescription> &extensions,
                                                   const QString &pageId)
{
    QList<RibbonGroupDescriptor> out;
    for (const IExtensionDescription &ext : extensions)
        for (const RibbonGroupDescriptor &group : ext.contributes.ribbonGroups)
            if (group.pageId == pageId)
                out.append(group);
    std::sort(out.begin(), out.end(), [](const RibbonGroupDescriptor &a, const RibbonGroupDescriptor &b) {
        return a.order == b.order ? a.id < b.id : a.order < b.order;
    });
    return out;
}

} // namespace nextpilot::plotscope::workbench

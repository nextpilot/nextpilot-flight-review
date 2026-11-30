#pragma once

// 扩展主题 token 读回（工作台读回面，不直连 ExtensionRegistry）。
// 声明面是 `ThemeTokenSpec`（纯数据）；实现由装配层提供。

#include "workbench/common/contributions/Contribution.h" // ThemeTokenSpec（纯数据）

#include <QList>

namespace nextpilot::plotscope::workbench {

class IThemeTokensService
{
public:
    virtual ~IThemeTokensService() = default;

    // 扩展 token 全集：包 token 优先、模块 token 兜底，按 id 去重（先到者优先）、
    // 按 id 升序。
    virtual QList<nextpilot::plotscope::workbench::ThemeTokenSpec> tokens() const = 0;
};

} // namespace nextpilot::plotscope::workbench

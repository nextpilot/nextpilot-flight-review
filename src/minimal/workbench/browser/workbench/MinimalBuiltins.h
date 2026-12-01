#pragma once

#include "ProductConfiguration.h"

namespace nextpilot::plotscope::workbench {

class WorkbenchStarter;

// minimal 产品内置清单：产品身份 + defaultPanels + File Explorer contribution。
// 入口只拿这份配置和 registrar，不 include 具体 contrib 头。
nextpilot::plotscope::product::ProductConfiguration minimalProductConfiguration();

// 只登记 minimal 特有内置；标准内置由 WorkbenchStarter 统一处理。
void registerMinimalBuiltinExtensions(WorkbenchStarter &starter);

} // namespace nextpilot::plotscope::workbench

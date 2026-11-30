#pragma once

// data 模块的命令面（VSCode 口径：动作 = 命令，handler 归 owner）。
//
// 来源库项 data.source.<driver> / data.source.common.<driver> 由 DataModule 在
// contributes 里声明（描述已进命令表）；本处按该前缀枚举已声明的命令，补上
// handler：弹该格式的文件对话框 → data.load 意图（与 CLI/脚本同一加载路径）。
// 工作台里不再出现任何按 id 特判的分支。

#include <QString>

namespace nextpilot::plotscope::context {
class AppContext;
}
namespace nextpilot::plotscope::intent {
class IIntentExecutor;
}
namespace nextpilot::plotscope::instantiation {
class InstantiationService;
}

namespace nextpilot::plotscope::data {

// 幂等：在 installDataViewFactories 末尾调用一次；未装配命令/意图服务时返回 false。
bool installDataCommands(nextpilot::plotscope::instantiation::InstantiationService *services,
                         nextpilot::plotscope::context::AppContext *appCtx,
                         nextpilot::plotscope::intent::IIntentExecutor *executor);

} // namespace nextpilot::plotscope::data

// scripting contrib 的 CLI 命令贡献点（本产品本地扩展）。
// 静态注册 --script <file.lua>：plotscope / plotscope-cli 链上 ps_contrib_scripting 后，
// 该命令自动进进程级 CLI 表；minimal 两产物不链本库，看不到也不在 help 里显示。
//
// 与 Lua/MCP 三入口同源：headless 装配壳服务 → instantiate Starting 阶段贡献，
// 让 data.*/script.*/plot.* command 就位 → LuaEngine 执行脚本，脚本内 app.call
// 经 ICommandService 走同一套 command 能力面。不起窗口、不建 QWidget。
// 对位 VSCode `code --script` 之外的本地 headless 执行入口（VSCode 用 extension host，
// 本产品单进程以 headless workbench service 装配承载）。

#include "workbench/common/cliCommands.h"
#include "workbench/common/contributions.h"
#include "workbench/workbench.common.main.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "workbench/services/commands/common/commandService.h"
#include "platform/commands/common/commands.h"

#include "LuaEngine.h"

#include <QCoreApplication>
#include <QStringList>
#include <QTextStream>

#include <memory>

namespace nextpilot::plotscope::script {
namespace {

// static registrar 构造函数 noexcept + factory 用 make_unique().release()：
// 满足 LLVM 23 bugprone-throwing-static-initialization 与 unhandled-exception-at-new。
struct ScriptCliRegistrar
{
    ScriptCliRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        code::cli::cliCommandsRegistry().registerCommand(code::cli::CliCommand{
            QStringLiteral("--script"), QStringLiteral("headless 执行 Lua 脚本（脚本内 app.call 走 command）"),
            [](const QStringList &args, QTextStream &out) -> int {
                if (args.isEmpty())
                {
                    out << QStringLiteral("--script 缺少脚本文件路径") << '\n';
                    return 2;
                }

                // headless 装配：壳服务 + Starting 阶段贡献（data.*/script.*/plot.* command 就位）。
                workbench::HeadlessServices services = workbench::initHeadlessServices();
                if (!services.root)
                {
                    out << QStringLiteral("headless 服务装配失败") << '\n';
                    return 1;
                }
                workbench::workbenchContributionsRegistry().instantiate(*services.root,
                                                                        workbench::LifecyclePhase::Starting);

                auto *commandService = services.root->accessor().get(workbench::Extensions::CommandService);
                if (!commandService)
                {
                    out << QStringLiteral("命令服务不可用") << '\n';
                    return 1;
                }

                int exitCode = 0;
                {
                    LuaEngine lua(*commandService);
                    for (const QString &path : args)
                    {
                        const nextpilot::plotscope::contrib::Result<void> r = lua.runFile(path);
                        if (!r.ok())
                        {
                            out << QStringLiteral("脚本执行失败 [%1]: %2").arg(r.error().code, r.error().message)
                                << '\n';
                            exitCode = 1;
                            break;
                        }
                    }
                }
                // 贡献先于服务容器析构（对位 Workbench 销毁序：扩展 dispose 早于 CommandService）。
                workbench::workbenchContributionsRegistry().disposeAll();
                return exitCode;
            }});
    }
};
[[maybe_unused]] const ScriptCliRegistrar g_scriptCliRegistered;

} // namespace
} // namespace nextpilot::plotscope::script

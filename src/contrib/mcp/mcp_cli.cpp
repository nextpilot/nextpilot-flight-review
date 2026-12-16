#include "mcp_cli.h"

#include "AiToolsCommands.h"
#include "mcp_bridge.h"

#include "base/common/lifecycle.h"
#include "platform/commands/common/commands.h"
#include "workbench/common/cliCommands.h"
#include "workbench/common/contributions.h"
#include "workbench/services/commands/common/commandService.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTextStream>

#include <cstdio>
#include <memory>

namespace nextpilot::plotscope::mcp {

namespace {

// qPrintable 走系统 ANSI，UTF-8 字面量混流会乱码；用轮转持久 buffer（每行最多 1 次 u8，2 槽足够）。
const char *u8(const QString &s)
{
    static thread_local QByteArray buffers[2];
    static thread_local int cursor = 0;
    QByteArray &buf = buffers[cursor++ % 2];
    buf = s.toUtf8();
    return buf.constData();
}

// stdio 循环：逐行读 JSON-RPC → handleRequest 转发 headless command → 逐行写响应。
// handleRequest 要 ICommandService&，命令表实体是 registry，故在此构造 CommandService 门面。
// 内部函数：入口只通过 mcp.startStdio command 触发，不 include contrib 头，
// 这样 plotscope-minimal（不链本包）仍能独立构建。
int runMcpStdioLoop(commands::CommandsRegistry &registry)
{
    commands::CommandService commands(registry);
    std::fprintf(stderr, "[mcp] MCP server ready on stdio\n");
    QTextStream in(stdin);
    while (!in.atEnd())
    {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &parseError);
        QJsonObject resp;
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
        {
            resp = errorResponse(QJsonValue::Null, -32700,
                                 QStringLiteral("JSON 解析失败: %1").arg(parseError.errorString()));
        }
        else
        {
            resp = handleRequest(doc.object(), commands);
        }
        if (resp.isEmpty())
            continue; // notification：无响应
        std::fprintf(stdout, "%s\n", u8(QString::fromUtf8(QJsonDocument(resp).toJson(QJsonDocument::Compact))));
        std::fflush(stdout); // 代理按行读，必须立即冲刷
    }
    return 0;
}

// AI 工具门面作为 workbench contribution 注册：BlockRestore 阶段让命令在 startup 时就位。
class McpContribution final : public workbench::IWorkbenchContribution, public base::IDisposable
{
public:
    explicit McpContribution(const instantiation::ServicesAccessor &accessor)
    {
        (void)accessor;
        m_tokens = registerAiToolCommands(commands::commandsRegistry());
    }

    void dispose() override
    {
        for (auto &token : m_tokens)
            if (token)
                token->dispose();
        m_tokens.clear();
    }

private:
    QList<std::shared_ptr<base::IDisposable>> m_tokens;
};

// 静态自注册 TU：对位 VSCode 模块副作用导入。构造函数 noexcept + factory 用
// make_unique(...).release()——满足 LLVM 23 bugprone-throwing-static-initialization
// 与 bugprone-unhandled-exception-at-new。
struct McpRegistrar
{
    McpRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;

        // --mcp：CLI flag 静态注册（对位 --plot-types 的本地扩展范式）。
        code::cli::cliCommandsRegistry().registerCommand(code::cli::CliCommand{
            QStringLiteral("--mcp"), QStringLiteral("MCP server（stdio JSON-RPC，供外部代理驱动）"),
            [](const QStringList &, QTextStream &out) -> int {
                out << QStringLiteral("MCP server 需在工作台启动后通过 mcp.startStdio 进入 stdio 循环。") << '\n';
                return 0;
            }});

        // mcp.startStdio：入口在 startup() 后执行此命令进入 stdio 循环。
        // handler 只认识全局 commandsRegistry，入口不 include 本头、不认识 MCP 实现。
        commands::commandsRegistry().registerCommand(
            QStringLiteral("mcp.startStdio"),
            [](const QVariantMap &) -> QVariant { return QVariant(runMcpStdioLoop(commands::commandsRegistry())); });

        // AI 工具门面（ai.tools.list / ai.tool.call / ai.status）随 Workbench startup 就位。
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.mcp"),
            [](const instantiation::ServicesAccessor &accessor) -> workbench::IWorkbenchContribution * {
                return std::make_unique<McpContribution>(accessor).release();
            },
            workbench::WorkbenchPhase::BlockRestore);
    }
};
[[maybe_unused]] const McpRegistrar g_mcpRegistered;

} // namespace

QString mcpStartStdioCommandId() { return QStringLiteral("mcp.startStdio"); }

const char *mcpCliFlag() { return "--mcp"; }

} // namespace nextpilot::plotscope::mcp

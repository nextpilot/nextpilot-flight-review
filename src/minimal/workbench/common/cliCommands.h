#pragma once

// CLI 命令贡献点（本产品本地扩展，VSCode 的 argv.ts OPTIONS 是静态表、无此机制）。
// 让 src/plotscope/workbench/contrib 用静态初始化注册自己的 --flag + handler，plotscope-cli 链上该 contrib
// 后命令自动进表；未链 contrib 的 minimal 产物看不到这些命令（命令集随链接面增长）。
//
// 对位 commands.h 的 CommandsRegistry 范式：进程级单例 + registerCommand 返回 IDisposable。

#include "base/common/lifecycle.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QTextStream>

#include <functional>
#include <memory>

namespace nextpilot::plotscope::code::cli {

// 一条 CLI 命令：--flag 触发，handler 消费剩余位置参数，out 是 stdout。
struct CliCommand
{
    QString flag;        // 如 "--plot-types"
    QString description; // help 文案
    std::function<int(const QStringList &args, QTextStream &out)> handler;
};

class CliCommandsRegistry
{
public:
    // 注册命令；重复 flag 以最近注册为准（对位 CommandsRegistry 的 prepend 语义）。
    std::unique_ptr<base::IDisposable> registerCommand(const CliCommand &command);

    // 查询/列举（诊断与 help 用）。
    const CliCommand *find(const QString &flag) const;
    QStringList flags() const;

private:
    QHash<QString, CliCommand> m_commands;
};

// 对位 commandsRegistry()：模块级单例，不是服务。
CliCommandsRegistry &cliCommandsRegistry();

} // namespace nextpilot::plotscope::code::cli

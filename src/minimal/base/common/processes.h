#pragma once

// 对位 VSCode `src/vs/base/common/processes.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `CommandOptions`（processes.ts:9）、`Executable`（:21）、`ForkOptions`（:41）、
// `Source`（:45）、`SuccessData`（:50）、`ErrorData`（:60）、`TerminateResponse`（:66）、
// `TerminateResponseCode`（:71）、`ProcessItem`（:78）、`sanitizeProcessEnvironment`（:96）、
// `removeDangerousEnvVariables`（:126）。
//
// 语言映射：
//   - 基准可选字段统一用 `std::optional` 承载；`IProcessEnvironment` 取 platform.h 的环境变量表别名。
//   - `Error` 无对应运行时类型，用 `std::exception_ptr` 承载；`TerminateResponse.error`（基准 `any`）
//     同样落成 `std::exception_ptr`。
//   - `sanitizeProcessEnvironment(env, ...preserve)` 的剩余参数用 `std::initializer_list` 承载，
//     调用点可写 `sanitizeProcessEnvironment(env, {QStringLiteral("A")})`。
//   - `removeDangerousEnvVariables(env: IProcessEnvironment | undefined)` 的 `undefined` 用空指针承载。
//   - `const enum` 落成 `enum class`，成员顺序与基准一致。
//   - `stdout` / `stderr` 与 C 标准库同名宏（<cstdio>）冲突，`Source` 的成员与 `ErrorData` 的
//     字段无法按原名声明，统一落成 `stdout_` / `stderr_`（语义不变）；其余名字保持基准原样。

#include "base/common/platform.h"

#include <QRegularExpression>
#include <QSet>
#include <QString>

#include <exception>
#include <initializer_list>
#include <map>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

/**
 * Options to be passed to the external program or shell.
 */
struct CommandOptions
{
    /**
     * The current working directory of the executed program or shell.
     * If omitted VSCode's current workspace root is used.
     */
    std::optional<QString> cwd;

    /**
     * The environment of the executed program or shell. If omitted
     * the parent process' environment is used.
     */
    std::optional<foundation::platform::IProcessEnvironment> env;
};

struct Executable
{
    /**
     * The command to be executed. Can be an external program or a shell
     * command.
     */
    QString command;

    /**
     * Specifies whether the command is a shell command and therefore must
     * be executed in a shell interpreter (e.g. cmd.exe, bash, ...).
     */
    bool isShellCommand;

    /**
     * The arguments passed to the command.
     */
    std::vector<QString> args;

    /**
     * The command options used when the command is executed. Can be omitted.
     */
    std::optional<CommandOptions> options;
};

struct ForkOptions : CommandOptions
{
    std::optional<std::vector<QString>> execArgv;
};

enum class Source
{
    stdout_,
    stderr_
};

/**
 * The data send via a success callback
 */
struct SuccessData
{
    std::optional<std::exception_ptr> error;
    std::optional<int> cmdCode;
    std::optional<bool> terminated;
};

/**
 * The data send via a error callback
 */
struct ErrorData
{
    std::optional<std::exception_ptr> error;
    std::optional<bool> terminated;
    std::optional<QString> stdout_;
    std::optional<QString> stderr_;
};

struct TerminateResponse
{
    bool success;
    std::optional<int> code;
    std::optional<std::exception_ptr> error;
};

enum class TerminateResponseCode
{
    Success = 0,
    Unknown = 1,
    AccessDenied = 2,
    ProcessNotFound = 3,
};

struct ProcessItem
{
    QString name;
    QString cmd;
    int pid;
    int ppid;
    int load;
    int mem;

    std::optional<std::vector<ProcessItem>> children;
};

/**
 * Sanitizes a VS Code process environment by removing all Electron/VS Code-related values.
 */
inline void sanitizeProcessEnvironment(foundation::platform::IProcessEnvironment &env,
                                       std::initializer_list<QString> preserve = {})
{
    QSet<QString> set;
    for (const QString &key : preserve)
    {
        set.insert(key);
    }
    const std::vector<QRegularExpression> keysToRemove{
        QRegularExpression(QStringLiteral("^ELECTRON_.+$")),
        QRegularExpression(QStringLiteral("^VSCODE_(?!(PORTABLE|SHELL_LOGIN|ENV_REPLACE|ENV_APPEND|ENV_PREPEND)).+$")),
        QRegularExpression(QStringLiteral("^SNAP(|_.*)$")),
        QRegularExpression(QStringLiteral("^GDK_PIXBUF_.+$")),
    };
    std::vector<QString> envKeys;
    envKeys.reserve(env.size());
    for (const auto &entry : env)
    {
        envKeys.push_back(entry.first);
    }
    for (const QString &envKey : envKeys)
    {
        if (set.contains(envKey))
        {
            continue;
        }
        for (const QRegularExpression &expression : keysToRemove)
        {
            if (expression.match(envKey).hasMatch())
            {
                env.erase(envKey);
                break;
            }
        }
    }
}

/**
 * Remove dangerous environment variables that have caused crashes
 * in forked processes (i.e. in ELECTRON_RUN_AS_NODE processes)
 *
 * @param env The env object to change
 */
inline void removeDangerousEnvVariables(foundation::platform::IProcessEnvironment *env)
{
    if (!env)
    {
        return;
    }

    const QSet<QString> dangerousEnvVariables{
        QStringLiteral("DEBUG"),      QStringLiteral("NODE_OPTIONS"),          QStringLiteral("VSCODE_NODE_OPTIONS"),
        QStringLiteral("LD_PRELOAD"), QStringLiteral("DYLD_INSERT_LIBRARIES"),
    };
    std::vector<QString> keys;
    keys.reserve(env->size());
    for (const auto &entry : *env)
    {
        keys.push_back(entry.first);
    }
    for (const QString &key : keys)
    {
        if (dangerousEnvVariables.contains(key.toUpper()))
        {
            env->erase(key);
        }
    }
}

} // namespace nextpilot::plotscope::base

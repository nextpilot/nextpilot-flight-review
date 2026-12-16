#pragma once

// 对位 VSCode `src/vs/base/common/console.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `IRemoteConsoleLog`（console.ts:7）、`IStackArgument`（:13）、`IStackFrame`（:18）、
// `isRemoteConsoleLog`（:24）、`parse`（:30）、`getFirstFrame`（:57）、`findFirstFrame`（:84）。
//
// 语言映射：
//   - `parse` 的返回类型是匿名结构 `{ args: any[]; stack?: string }`，C++ 需要具名类型，
//     而基准没有该名字（自造名会被对位守卫判失败），此处用
//     `std::pair<std::vector<QJsonValue>, std::optional<QString>>`（first=args、second=stack）承载。
//   - `getFirstFrame` 的双重载（`IRemoteConsoleLog` / `string | undefined`）在 C++ 按参数类型区分：
//     `const IRemoteConsoleLog &` 与 `std::optional<QString>`。
//   - `isRemoteConsoleLog(obj: unknown)` 在 C++ 收窄为 `QJsonObject`（远端日志条目是 JSON 对象）。
//   - `log` 与 `color` 未承载：基准靠 `console[entry.severity].apply(...)` 做动态派发并以 `%c`
//     样式串格式化，宿主 Qt 进程没有该运行时；输出由外壳的日志通道负责。

#include "base/common/uri.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>
#include <QString>

#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

struct IRemoteConsoleLog
{
    QString type;
    QString severity;
    QString arguments;
};

struct IStackArgument
{
    QString __$stack;
};

struct IStackFrame
{
    foundation::URI uri;
    int line;
    int column;
};

inline bool isRemoteConsoleLog(const QJsonObject &obj)
{
    return obj.value(QStringLiteral("type")).isString() && obj.value(QStringLiteral("severity")).isString();
}

inline std::pair<std::vector<QJsonValue>, std::optional<QString>> parse(const IRemoteConsoleLog &entry)
{
    std::vector<QJsonValue> args;
    std::optional<QString> stack;

    // Parse Entry
    const QJsonDocument document = QJsonDocument::fromJson(entry.arguments.toUtf8());
    if (document.isArray())
    {
        std::vector<QJsonValue> parsedArguments;
        for (const QJsonValue &value : document.array())
        {
            parsedArguments.push_back(value);
        }

        // Check for special stack entry as last entry
        if (!parsedArguments.empty() && parsedArguments.back().isObject())
        {
            const QJsonObject stackArgument = parsedArguments.back().toObject();
            if (stackArgument.contains(QStringLiteral("__$stack")))
            {
                parsedArguments.pop_back(); // stack is handled specially
                stack = stackArgument.value(QStringLiteral("__$stack")).toString();
            }
        }

        args.insert(args.end(), parsedArguments.begin(), parsedArguments.end());
    }
    else
    {
        args.emplace_back(QStringLiteral("Unable to log remote console arguments"));
        args.emplace_back(entry.arguments);
    }

    return {args, stack};
}

inline std::optional<IStackFrame> getFirstFrame(const IRemoteConsoleLog &entry);
inline std::optional<IStackFrame> getFirstFrame(const std::optional<QString> &stack);
inline std::optional<QString> findFirstFrame(const std::optional<QString> &stack);

inline std::optional<IStackFrame> getFirstFrame(const IRemoteConsoleLog &entry)
{
    return getFirstFrame(parse(entry).second);
}

inline std::optional<IStackFrame> getFirstFrame(const std::optional<QString> &arg0)
{
    // Parse a source information out of the stack if we have one. Format can be:
    // at vscode.commands.registerCommand (/Users/someone/Desktop/test-ts/out/src/extension.js:18:17)
    // or
    // at /Users/someone/Desktop/test-ts/out/src/extension.js:18:17
    // or
    // at c:\Users\someone\Desktop\end-js\extension.js:19:17
    // or
    // at e.$executeContributedCommand(c:\Users\someone\Desktop\end-js\extension.js:19:17)
    if (!arg0.has_value() || arg0->isEmpty())
    {
        return std::nullopt;
    }

    const QString stack = *arg0;
    const std::optional<QString> topFrame = findFirstFrame(stack);

    // at [^\/]* => line starts with "at" followed by any character except '/' (to not capture unix paths too late)
    // (?:(?:[a-zA-Z]+:)|(?:[\/])|(?:\\\\) => windows drive letter OR unix root OR unc root
    // (?:.+) => simple pattern for the path, only works because of the line/col pattern after
    // :(?:\d+):(?:\d+) => :line:column data
    static const QRegularExpression pattern(
        QStringLiteral("at [^/]*((?:(?:[a-zA-Z]+:)|(?:[/])|(?:\\\\\\\\))(?:.+)):(\\d+):(\\d+)"));
    const QRegularExpressionMatch match = pattern.match(topFrame.value_or(QString()));
    if (match.hasMatch() && match.lastCapturedIndex() == 3)
    {
        return IStackFrame{foundation::URI::file(match.captured(1)), match.captured(2).toInt(),
                           match.captured(3).toInt()};
    }

    return std::nullopt;
}

inline std::optional<QString> findFirstFrame(const std::optional<QString> &stack)
{
    if (!stack.has_value() || stack->isEmpty())
    {
        return stack;
    }

    const qsizetype newlineIndex = stack->indexOf(QLatin1Char('\n'));
    if (newlineIndex == -1)
    {
        return stack;
    }

    return stack->left(newlineIndex);
}

} // namespace nextpilot::plotscope::base

#pragma once

// 对位 VSCode `src/vs/base/common/errorMessage.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `toErrorMessage`（errorMessage.ts:57）、`IErrorWithActions`（:88）、
// `isErrorWithActions`（:92）、`createErrorWithActions`（:96），以及文件内的
// `exceptionToErrorMessage` / `stackToString` / `detectSystemErrorMessage`。
//
// 语言映射：
//   - 基准的 `error: any` 是带 `message` / `stack` / `code` / `errno` / `syscall` / `detail` 的任意对象，
//     此处用 `QJsonValue`（对象或字符串）承载；`Array.isArray(error)` 分支按 `QJsonArray` 处理。
//   - `nls.localize` 的文案取基准英文原文（本仓没有 nls 资源层，消息文本保持与基准逐字一致）。
//   - `IErrorWithActions extends Error` 在 C++ 无 Error 基类可继承，落成携带 `message` 与 `actions`
//     两个字段的 struct（字段面与基准一致）；`Error.actions` 的动态挂载由 `createErrorWithActions` 承载。

#include "base/common/actions.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>

#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

namespace {

inline QString stackToString(const QJsonValue &stack)
{
    if (stack.isArray())
    {
        QStringList lines;
        for (const QJsonValue &line : stack.toArray())
        {
            lines << line.toString();
        }
        return lines.join(QLatin1Char('\n'));
    }

    return stack.isString() ? stack.toString() : QString();
}

inline QString detectSystemErrorMessage(const QJsonValue &exception)
{
    const QJsonObject object = exception.toObject();
    const QString code = object.value(QStringLiteral("code")).toString();
    const QString message = object.value(QStringLiteral("message")).toString();

    // Custom node.js error from us
    if (code == QStringLiteral("ERR_UNC_HOST_NOT_ALLOWED"))
    {
        return message + QStringLiteral(". Please update the 'security.allowedUNCHosts' setting if you want to "
                                        "allow this host.");
    }

    // See https://nodejs.org/api/errors.html#errors_class_system_error
    if (object.value(QStringLiteral("code")).isString() && object.value(QStringLiteral("errno")).isDouble() &&
        object.value(QStringLiteral("syscall")).isString())
    {
        return QStringLiteral("A system error occurred (%1)").arg(message);
    }

    return message.isEmpty() ? QStringLiteral("An unknown error occurred. Please consult the log for more details.")
                             : message;
}

inline QString exceptionToErrorMessage(const QJsonValue &exception, bool verbose)
{
    const QJsonObject object = exception.toObject();
    const QJsonValue stack = object.value(QStringLiteral("stack"));
    const QJsonValue stacktrace = object.value(QStringLiteral("stacktrace"));
    if (verbose && (!stack.isUndefined() || !stacktrace.isUndefined()))
    {
        const QString stackText = stackToString(stack);
        return QStringLiteral("%1: %2").arg(detectSystemErrorMessage(exception),
                                            stackText.isEmpty() ? stackToString(stacktrace) : stackText);
    }

    return detectSystemErrorMessage(exception);
}

} // namespace

/**
 * Tries to generate a human readable error message out of the error. If the verbose parameter
 * is set to true, the error message will include stacktrace details if provided.
 *
 * @returns A string containing the error message.
 */
inline QString toErrorMessage(const QJsonValue &error = QJsonValue(), bool verbose = false)
{
    if (error.isUndefined() || error.isNull())
    {
        return QStringLiteral("An unknown error occurred. Please consult the log for more details.");
    }

    if (error.isArray())
    {
        std::vector<QJsonValue> errors;
        for (const QJsonValue &value : error.toArray())
        {
            if (!value.isUndefined() && !value.isNull())
            {
                errors.push_back(value);
            }
        }
        const QString msg = toErrorMessage(errors.empty() ? QJsonValue() : errors.front(), verbose);

        if (errors.size() > 1)
        {
            return QStringLiteral("%1 (%2 errors in total)").arg(msg).arg(errors.size());
        }

        return msg;
    }

    if (error.isString())
    {
        return error.toString();
    }

    const QJsonObject object = error.toObject();
    const QJsonObject detail = object.value(QStringLiteral("detail")).toObject();
    if (!detail.isEmpty())
    {
        const QJsonValue detailError = detail.value(QStringLiteral("error"));
        if (!detailError.isUndefined())
        {
            return exceptionToErrorMessage(detailError, verbose);
        }

        const QJsonValue detailException = detail.value(QStringLiteral("exception"));
        if (!detailException.isUndefined())
        {
            return exceptionToErrorMessage(detailException, verbose);
        }
    }

    if (!object.value(QStringLiteral("stack")).isUndefined())
    {
        return exceptionToErrorMessage(error, verbose);
    }

    if (!object.value(QStringLiteral("message")).isUndefined())
    {
        return object.value(QStringLiteral("message")).toString();
    }

    return QStringLiteral("An unknown error occurred. Please consult the log for more details.");
}

struct IErrorWithActions
{
    QString message;
    std::vector<IAction> actions;
};

inline bool isErrorWithActions(const QJsonObject &obj)
{
    return obj.contains(QStringLiteral("message")) && obj.value(QStringLiteral("actions")).isArray();
}

inline IErrorWithActions createErrorWithActions(const QString &messageOrError, std::vector<IAction> actions)
{
    return IErrorWithActions{messageOrError, std::move(actions)};
}

inline IErrorWithActions createErrorWithActions(const IErrorWithActions &messageOrError, std::vector<IAction> actions)
{
    IErrorWithActions error = messageOrError;
    error.actions = std::move(actions);

    return error;
}

} // namespace nextpilot::plotscope::base

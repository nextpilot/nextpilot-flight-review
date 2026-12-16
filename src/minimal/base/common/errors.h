#pragma once

// 对位 VSCode base/common/errors.ts（VSCode 1.148.0，commit 661626d0）：
// 按基准行号顺序逐成员移植 —— ErrorListenerCallback / ErrorHandler / errorHandler /
// setUnexpectedErrorHandler / isSigPipeError / onBugIndicatingError / onUnexpectedError /
// onUnexpectedExternalError / getErrorCode / SerializedError / transformErrorForSerialization /
// transformErrorFromSerialization / V8CallSite / canceledName / isCancellationError /
// CancellationError / PendingMigrationError / canceled / illegalArgument / illegalState /
// ReadonlyError / getErrorMessage / NotImplementedError / NotSupportedError / ExpectedError /
// ErrorNoTelemetry / BugIndicatingError。
//
// C++ 承载（语言差异，不破坏基准契约）：
//   - JS 内置 `Error` 的 name / message / stack / cause / code 由 `Error` 类承载（派生
//     std::runtime_error，`what()` 与 `message()` 同源），基准所有错误类都派生它。
//   - listener 用 std::function；`Error | undefined` 返回用 std::optional，或按基准语义回 void。
//   - `transformErrorForSerialization` 需要 `ErrorNoTelemetry` 的完整定义，故声明留在基准位置、
//     定义延到该类之后（C++ 前向引用限制，不影响对外形态）。
//   - `getErrorCode` 基准读对象的 `code` 字段（duck typing），C++ 无该机制：对 std::exception
//     返回空（基准对无 code 的对象同样返回 undefined），另有 QString 重载供显式取值。
//   - `isSigPipeError` 基准读 `code` / `syscall` 两字段，C++ 由调用方显式给出两值。
//
// 基准 errors.ts 无 Result 类型（失败用异常 + undefined/reject）；命令执行契约
// （platform/commands）按此 1:1 承载。contrib 业务层自用的 Result 在 contrib/common/result.h，
// 不属于本工作台错误契约，不在此转发。

#include <QString>
#include <QVariant>

#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位基准 errors.ts:6 ErrorListenerCallback / :10 ErrorListenerUnbind。
using ErrorListenerCallback = std::function<void(const std::exception &)>;
using ErrorListenerUnbind = std::function<void()>;

// 对位基准 JS 内置 Error 的字段面：基准各错误类都以它为基类。
class Error : public std::runtime_error
{
public:
    explicit Error(const QString &message = QString()) : std::runtime_error(message.toStdString()) {}
    ~Error() override = default;

    QString name = QStringLiteral("Error"); // 基准 `error.name`
    QString stack;                          // 基准 `error.stack`
    QString code;                           // 基准 `(error as ErrorWithCode).code`
    std::shared_ptr<Error> cause;           // 基准 `error.cause`

    QString message() const { return QString::fromUtf8(what()); }
};

// 对位基准 errors.ts:15 ErrorHandler：监听器列表 + unexpectedErrorHandler。
// C++ 承载：默认 handler 在 debug 构建断言、release 构建吞掉（避免 headless 进程崩溃）。
class ErrorHandler
{
public:
    ErrorHandler() = default;

    ErrorListenerUnbind addListener(ErrorListenerCallback listener)
    {
        m_listeners.push_back(std::move(listener));
        return [this, listener]() { removeListener(listener); };
    }

    void setUnexpectedErrorHandler(std::function<void(const std::exception &)> handler)
    {
        m_unexpectedErrorHandler = std::move(handler);
    }

    const std::function<void(const std::exception &)> &getUnexpectedErrorHandler() const
    {
        return m_unexpectedErrorHandler;
    }

    // 对位基准 onUnexpectedError：调 handler + emit 所有 listener。
    void onUnexpectedError(const std::exception &error)
    {
        if (m_unexpectedErrorHandler)
            m_unexpectedErrorHandler(error);
        emitError(error);
    }

    // 对位基准 onUnexpectedExternalError：只调 handler，不 emit listener。
    void onUnexpectedExternalError(const std::exception &error)
    {
        if (m_unexpectedErrorHandler)
            m_unexpectedErrorHandler(error);
    }

private:
    void emitError(const std::exception &error)
    {
        for (const auto &listener : m_listeners)
            if (listener)
                listener(error);
    }

    void removeListener(const ErrorListenerCallback &listener)
    {
        for (auto it = m_listeners.begin(); it != m_listeners.end(); ++it)
            if (targetEqual(*it, listener))
            {
                m_listeners.erase(it);
                return;
            }
    }

    static bool targetEqual(const ErrorListenerCallback &a, const ErrorListenerCallback &b)
    {
        return a.target_type() == b.target_type() && a.target<void>() == b.target<void>();
    }

    std::vector<ErrorListenerCallback> m_listeners;
    std::function<void(const std::exception &)> m_unexpectedErrorHandler;
};

// 对位基准 errors.ts:75 errorHandler = new ErrorHandler()（进程级单例）。
inline ErrorHandler &errorHandler()
{
    static ErrorHandler instance;
    return instance;
}

// 对位基准 errors.ts:78 setUnexpectedErrorHandler。
inline void setUnexpectedErrorHandler(std::function<void(const std::exception &)> handler)
{
    errorHandler().setUnexpectedErrorHandler(std::move(handler));
}

// 对位基准 errors.ts:88 isSigPipeError(e)：`code === 'EPIPE' && syscall.toUpperCase() === 'WRITE'`。
// C++ 无 duck-typed 的 code / syscall 字段，由调用方显式给出两值。
inline bool isSigPipeError(const QString &code, const QString &syscall)
{
    return code == QStringLiteral("EPIPE") && syscall.toUpper() == QStringLiteral("WRITE");
}

// 基准 isCancellationError(:217) 被更早的 onUnexpectedError(:107) 使用（TS 函数提升）；
// C++ 的 dynamic_cast 需要目标类型的完整定义，故此处先声明，定义紧随 CancellationError。
class CancellationError;
inline bool isCancellationError(const std::exception &error);

// 对位基准 errors.ts:102 onBugIndicatingError(e)：只用于标识产品 bug 的错误。
inline void onBugIndicatingError(const std::exception &error) { errorHandler().onUnexpectedError(error); }
// 对位基准 errors.ts:107 onUnexpectedError（忽略 CancellationError）。
inline void onUnexpectedError(const std::exception &error)
{
    if (!isCancellationError(error))
        errorHandler().onUnexpectedError(error);
}

// 对位基准 errors.ts:115 onUnexpectedExternalError（忽略 CancellationError）。
inline void onUnexpectedExternalError(const std::exception &error)
{
    if (!isCancellationError(error))
        errorHandler().onUnexpectedExternalError(error);
}

// 对位基准 errors.ts:131 getErrorCode(error)：读对象的 `code` 字段，非 string/number 回 undefined。
// C++ 无 duck typing：std::exception 没有 code 字段（基准同样回 undefined），显式值走 QString 重载。
inline QString getErrorCode(const std::exception &) { return QString(); }
inline QString getErrorCode(const QString &code) { return code; }

// 对位基准 errors.ts:139 SerializedError：跨进程传输的错误快照。
struct SerializedError
{
    bool isError = true; // 基准 `$isError: true`
    QString name;
    QString message;
    QString stack;
    bool noTelemetry = false;
    std::optional<QString> code;
    std::shared_ptr<SerializedError> cause; // 基准 `cause?: SerializedError`（C++ 递归值成员用指针承载）
};

// 对位基准 errors.ts:153 transformErrorForSerialization（定义延到 ErrorNoTelemetry 之后）。
inline SerializedError transformErrorForSerialization(const std::exception &error);
// 对位基准 errors.ts:175 transformErrorFromSerialization（同上）。
inline Error transformErrorFromSerialization(const SerializedError &data);

// 对位基准 errors.ts:195 V8CallSite：V8 调用栈帧接口（全抽象，对应基准 interface）。
class V8CallSite
{
public:
    virtual ~V8CallSite() = default;

    virtual QVariant getThis() const = 0;
    virtual std::optional<QString> getTypeName() const = 0;
    virtual std::function<void()> getFunction() const = 0;
    virtual std::optional<QString> getFunctionName() const = 0;
    virtual std::optional<QString> getMethodName() const = 0;
    virtual std::optional<QString> getFileName() const = 0;
    virtual std::optional<int> getLineNumber() const = 0;
    virtual std::optional<int> getColumnNumber() const = 0;
    virtual std::optional<QString> getEvalOrigin() const = 0;
    virtual bool isToplevel() const = 0;
    virtual bool isEval() const = 0;
    virtual bool isNative() const = 0;
    virtual bool isConstructor() const = 0;
    virtual QString toString() const = 0;
};

// 对位基准 errors.ts:212 canceledName = 'Canceled'。
inline constexpr const char *canceledName = "Canceled";

// 对位基准 errors.ts:226 CancellationError extends Error（同时作为 API 类型，不得改动语义）。
class CancellationError : public Error
{
public:
    CancellationError() : Error(QString::fromUtf8(canceledName)) { name = message(); }
};

// 对位基准 errors.ts:217 isCancellationError。
inline bool isCancellationError(const std::exception &error)
{
    return dynamic_cast<const CancellationError *>(&error) != nullptr || std::string(error.what()) == canceledName;
}

// 对位基准 errors.ts:233 PendingMigrationError extends Error。
class PendingMigrationError : public Error
{
public:
    explicit PendingMigrationError(const QString &message) : Error(message) { name = QString::fromUtf8(_name); }

    static bool is(const std::exception &error)
    {
        return dynamic_cast<const PendingMigrationError *>(&error) != nullptr;
    }

private:
    static constexpr const char *_name = "PendingMigrationError"; // 对位 `private static readonly _name`
};

// 对位基准 errors.ts:250 canceled()：等价 `new CancellationError()`（基准标记 deprecated）。
inline Error canceled()
{
    Error error(QString::fromUtf8(canceledName));
    error.name = error.message();
    return error;
}

// 对位基准 errors.ts:256 illegalArgument(name?)
inline Error illegalArgument(const QString &name = QString())
{
    return Error(name.isEmpty() ? QStringLiteral("Illegal argument")
                                : QStringLiteral("Illegal argument: %1").arg(name));
}

// 对位基准 errors.ts:264 illegalState(name?)
inline Error illegalState(const QString &name = QString())
{
    return Error(name.isEmpty() ? QStringLiteral("Illegal state") : QStringLiteral("Illegal state: %1").arg(name));
}

// 对位基准 errors.ts:272 ReadonlyError extends TypeError。
class ReadonlyError : public Error
{
public:
    explicit ReadonlyError(const QString &propertyName = QString())
        : Error(propertyName.isEmpty() ? QStringLiteral("Cannot change read-only property")
                                       : QStringLiteral("%1 is read-only and cannot be changed").arg(propertyName))
    {
        name = QStringLiteral("TypeError");
    }
};

// 对位基准 errors.ts:278 getErrorMessage(err)：空回 'Error'，有 message 用它，否则取 stack 首行。
inline QString getErrorMessage(const std::exception &error)
{
    const QString message = QString::fromUtf8(error.what());
    return message.isEmpty() ? QStringLiteral("Error") : message;
}

// 对位基准 errors.ts:294 NotImplementedError extends Error。
class NotImplementedError : public Error
{
public:
    explicit NotImplementedError(const QString &message = QString())
        : Error(message.isEmpty() ? QStringLiteral("NotImplemented") : message)
    {
        name = QStringLiteral("Error");
    }
};

// 对位基准 errors.ts:303 NotSupportedError extends Error。
class NotSupportedError : public Error
{
public:
    explicit NotSupportedError(const QString &message = QString())
        : Error(message.isEmpty() ? QStringLiteral("NotSupported") : message)
    {
        name = QStringLiteral("Error");
    }
};

// 对位基准 errors.ts:312 ExpectedError extends Error：预期内的错误（`isExpected = true`）。
class ExpectedError : public Error
{
public:
    using Error::Error; // 基准 ExpectedError 不覆盖构造
    static constexpr bool isExpected = true;
};

// 对位基准 errors.ts:319 ErrorNoTelemetry extends Error：抛出后不作为未处理错误上报。
class ErrorNoTelemetry : public Error
{
public:
    explicit ErrorNoTelemetry(const QString &msg = QString()) : Error(msg)
    {
        name = QStringLiteral("CodeExpectedError");
    }

    static ErrorNoTelemetry fromError(const std::exception &err)
    {
        if (const auto *already = dynamic_cast<const ErrorNoTelemetry *>(&err))
            return *already;
        return ErrorNoTelemetry(QString::fromUtf8(err.what()));
    }

    static bool isErrorNoTelemetry(const std::exception &err)
    {
        return dynamic_cast<const ErrorNoTelemetry *>(&err) != nullptr;
    }
};

// 对位基准 errors.ts:153 transformErrorForSerialization(error)。
inline SerializedError transformErrorForSerialization(const std::exception &error)
{
    SerializedError data;
    data.isError = true;
    data.name = typeid(error).name();
    data.message = QString::fromUtf8(error.what());
    data.stack = QString();
    data.noTelemetry = ErrorNoTelemetry::isErrorNoTelemetry(error);
    if (const auto *withCode = dynamic_cast<const Error *>(&error); withCode && !withCode->code.isEmpty())
        data.code = withCode->code;
    return data;
}

// 对位基准 errors.ts:175 transformErrorFromSerialization(data)。
inline Error transformErrorFromSerialization(const SerializedError &data)
{
    Error error(data.message);
    error.name = data.noTelemetry ? QStringLiteral("CodeExpectedError") : data.name;
    error.stack = data.stack;
    if (data.code)
        error.code = *data.code;
    if (data.cause)
        error.cause = std::make_shared<Error>(transformErrorFromSerialization(*data.cause));
    return error;
}

// 对位基准 errors.ts:348 BugIndicatingError extends Error：标识代码 bug（而非用户输入）的错误。
class BugIndicatingError : public Error
{
public:
    explicit BugIndicatingError(const QString &message = QString())
        : Error(message.isEmpty() ? QStringLiteral("An unexpected bug occurred.") : message)
    {
    }
};

} // namespace nextpilot::plotscope::foundation

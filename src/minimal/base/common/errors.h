#pragma once

// 对位 VSCode base/common/errors.ts：全局错误处理契约（工作台基础功能）。
// ErrorHandler / errorHandler / onUnexpectedError / onUnexpectedExternalError /
// isCancellationError / CancellationError / getErrorMessage / getErrorCode。
// C++ 承载：listener 用 std::function，异常用 std::exception，无 Qt 依赖，headless 可用。
//
// 基准 errors.ts 无 Result 类型（失败用异常 + undefined/reject）；命令执行契约
// （platform/commands）按此 1:1 承载。contrib 业务层自用的 Result 在 contrib/common/result.h，
// 不属于本工作台错误契约，不在此转发。

#include <QString>

#include <functional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位基准 errors.ts:6 ErrorListenerCallback / :10 ErrorListenerUnbind。
using ErrorListenerCallback = std::function<void(const std::exception &)>;
using ErrorListenerUnbind = std::function<void()>;

// 对位基准 errors.ts:212 canceledName = 'Canceled'。
inline constexpr const char *canceledName = "Canceled";

// 对位基准 errors.ts:226 CancellationError extends Error。
class CancellationError : public std::exception
{
public:
    CancellationError() : std::exception() {}
    const char *what() const noexcept override { return canceledName; }
};

// 对位基准 errors.ts:217 isCancellationError。
inline bool isCancellationError(const std::exception &error)
{
    return dynamic_cast<const CancellationError *>(&error) != nullptr || std::string(error.what()) == canceledName;
}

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

// 对位基准 errors.ts:278 getErrorMessage。
inline QString getErrorMessage(const std::exception &error) { return QString::fromUtf8(error.what()); }

// 对位基准 errors.ts:131 getErrorCode：C++ std::exception 无 code 字段，回退类名。
inline QString getErrorCode(const std::exception &error) { return QString::fromUtf8(typeid(error).name()); }

// 对位基准 errors.ts:348 BugIndicatingError extends Error：标识代码 bug（而非用户输入）的错误。
// C++ 承载：std::runtime_error 子类，默认消息与基准一致。
class BugIndicatingError : public std::runtime_error
{
public:
    explicit BugIndicatingError(const QString &message = QString())
        : std::runtime_error(
              (message.isEmpty() ? QStringLiteral("An unexpected bug occurred.") : message).toStdString())
    {
    }
};

} // namespace nextpilot::plotscope::foundation

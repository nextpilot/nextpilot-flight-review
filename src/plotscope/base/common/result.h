#pragma once

// contrib 业务底座（非 VSCode 契约）：轻量错误结果值，服务 contrib 业务层的解析/管道/引擎返回值。
//
// 归属说明：VSCode 基准用异常 + `undefined`/reject 表达失败，没有 Result 类型；
// minimal 工作台契约（platform/commands、workbench/services/commands）按基准用异常承载，
// 不依赖本类型。本文件只服务 src/plotscope/workbench/contrib 业务层（脚本/数据集/绘图/协议等），属 contrib
// 内部 C++ 承载。
//
// 命名空间：`Error` 是「错误码 + 消息」的值语义，与基准 errors.ts 的 `Error`（异常语义）
// 不是同一实体，故整组类型归 contrib 命名空间，不与 foundation 的同名异常类混放。

#include <QString>

namespace nextpilot::plotscope::contrib {

struct Error
{
    QString code;
    QString message;
    bool empty() const { return code.isEmpty(); }
};

template <typename T> class Result
{
public:
    Result(const T &value) : m_value(value), m_ok(true) {}
    Result(T &&value) : m_value(std::move(value)), m_ok(true) {}
    Result(const Error &error) : m_error(error), m_ok(false) {}

    bool ok() const { return m_ok; }
    explicit operator bool() const { return m_ok; }
    const T &value() const { return m_value; }
    T &value() { return m_value; }
    const Error &error() const { return m_error; }

private:
    T m_value{};
    Error m_error;
    bool m_ok = false;
};

// void 特化：只需要成功/失败与错误信息。
template <> class Result<void>
{
public:
    Result() : m_ok(true) {}
    Result(const Error &error) : m_error(error), m_ok(false) {}

    bool ok() const { return m_ok; }
    explicit operator bool() const { return m_ok; }
    const Error &error() const { return m_error; }

private:
    Error m_error;
    bool m_ok = true;
};

inline Error fail(const QString &code, const QString &message) { return Error{code, message}; }

} // namespace nextpilot::plotscope::contrib

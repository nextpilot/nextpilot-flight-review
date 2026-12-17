#pragma once

// 对位 VSCode `src/vs/base/common/jsonRpcProtocol.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`JsonRpcId`（:12）、`IJsonRpcError`（:14）、`IJsonRpcRequest`（:20）、`IJsonRpcNotification`（:27）、
// `IJsonRpcSuccessResponse`（:33）、`IJsonRpcErrorResponse`（:39）、`JsonRpcMessage`（:45）、
// `JsonRpcResponse`（:46）、`IPendingRequest`（:48）、`IJsonRpcProtocolHandlers`（:53）、
// `JsonRpcError`（:58）、`JsonRpcProtocol`（:71）、`isJsonRpcRequest`（:288）、`isJsonRpcResponse`（:292）、
// `isJsonRpcNotification`（:296）。
//
// 承载差异（如实标注）：
//   - `JsonRpcId = string | number` 落 `std::variant<QString, int>`；`Map<JsonRpcId, …>` 落
//     `std::map<JsonRpcId, …>`（variant 自带全序）。
//   - 基准 `DeferredPromise<unknown>` 落 `std::shared_ptr<Deferred<QVariant>>`（见 lifecycle.h 的
//     Promise → Deferred 适配段）；`.finally(...)` 清理落 `onDidResolve`/`onDidReject` 双订阅。
//   - 基准 `Promise<unknown> | unknown` 的 handler 返回落 `std::shared_ptr<Deferred<QVariant>>`：
//     `isThenable` 分支无 C++ 对应，故不搬 `isThenable`（:301），同步返回值以已 resolve 的 Deferred 表达。
//   - 基准 `Promise<T>` 返回落 `std::shared_ptr<Deferred<QVariant>>`（`T` 由调用方按 QVariant 取用）。
//   - 基准 `Omit<IJsonRpcRequest, 'jsonrpc' | 'id'>` / `Omit<IJsonRpcNotification, 'jsonrpc'>` 无 C++
//     结构对应，落完整结构体入参：出站消息的 `jsonrpc` 固定 `"2.0"`、`id` 由协议自生成，
//     入参里的这两个字段不参与构造。
//   - 基准 `error instanceof JsonRpcError` 携带的 `code`/`data` 经 `Deferred::reject(QString)` 只有消息串，
//     拒绝通道不携带错误码；异步 handler 抛出的错误按 `InternalError` 落，同步抛出仍按 `JsonRpcError` 判定。
//   - 基准 `handleMessage(message: M | M[])` 落两个重载（单个 / 数组）。
//   - 基准靠闭包持有入参，C++ 复制消息数组保活后再逐条处理。

#include "base/common/cancellation.h"
#include "base/common/errors.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"

#include <QString>
#include <QVariant>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// cancellation.h / errors.h 落在 `foundation` 命名空间（与基准单文件内同名），本文件在 `base` 内引用。
using foundation::CancellationToken;
using foundation::cancellationTokenNone;
using foundation::CancellationTokenSource;
using foundation::Error;

// jsonRpcProtocol.ts:12 `export type JsonRpcId = string | number`
using JsonRpcId = std::variant<QString, int>;

// jsonRpcProtocol.ts:14 `export interface IJsonRpcError`
struct IJsonRpcError
{
    int code = 0;
    QString message;
    std::optional<QVariant> data;
};

// jsonRpcProtocol.ts:20 `export interface IJsonRpcRequest`
struct IJsonRpcRequest
{
    QString jsonrpc = QStringLiteral("2.0");
    JsonRpcId id;
    QString method;
    std::optional<QVariant> params;
};

// jsonRpcProtocol.ts:27 `export interface IJsonRpcNotification`
struct IJsonRpcNotification
{
    QString jsonrpc = QStringLiteral("2.0");
    QString method;
    std::optional<QVariant> params;
};

// jsonRpcProtocol.ts:33 `export interface IJsonRpcSuccessResponse`
struct IJsonRpcSuccessResponse
{
    QString jsonrpc = QStringLiteral("2.0");
    JsonRpcId id;
    QVariant result;
};

// jsonRpcProtocol.ts:39 `export interface IJsonRpcErrorResponse`
struct IJsonRpcErrorResponse
{
    QString jsonrpc = QStringLiteral("2.0");
    std::optional<JsonRpcId> id;
    IJsonRpcError error;
};

// jsonRpcProtocol.ts:45 `export type JsonRpcMessage = ...`
using JsonRpcMessage =
    std::variant<IJsonRpcRequest, IJsonRpcNotification, IJsonRpcSuccessResponse, IJsonRpcErrorResponse>;
// jsonRpcProtocol.ts:46 `export type JsonRpcResponse = ...`
using JsonRpcResponse = std::variant<IJsonRpcSuccessResponse, IJsonRpcErrorResponse>;

// 前向声明：类体内用到，基准靠函数提升。
inline bool isJsonRpcRequest(const JsonRpcMessage &message);
inline bool isJsonRpcResponse(const JsonRpcMessage &message);
inline bool isJsonRpcNotification(const JsonRpcMessage &message);

// jsonRpcProtocol.ts:48 `interface IPendingRequest`
struct IPendingRequest
{
    std::shared_ptr<Deferred<QVariant>> promise;
    std::shared_ptr<CancellationTokenSource> cts;
};

// jsonRpcProtocol.ts:53 `export interface IJsonRpcProtocolHandlers`
class IJsonRpcProtocolHandlers
{
public:
    virtual ~IJsonRpcProtocolHandlers() = default;
    virtual std::shared_ptr<Deferred<QVariant>> handleRequest(const IJsonRpcRequest &request,
                                                              CancellationToken &token) = 0;
    virtual void handleNotification(const IJsonRpcNotification &notification) = 0;
};

// jsonRpcProtocol.ts:58 `export class JsonRpcError extends Error`
class JsonRpcError : public Error
{
public:
    JsonRpcError(int code, const QString &message, std::optional<QVariant> data = std::nullopt)
        : Error(message), code(code), data(std::move(data))
    {
        name = QStringLiteral("JsonRpcError");
    }

    int code;
    std::optional<QVariant> data;
};

/**
 * Generic JSON-RPC 2.0 protocol helper.
 */
// jsonRpcProtocol.ts:71 `export class JsonRpcProtocol extends Disposable`
class JsonRpcProtocol : public Disposable
{
public:
    // jsonRpcProtocol.ts:72 `private static readonly ParseError = -32700;`
    static constexpr int ParseError = -32700;
    // jsonRpcProtocol.ts:73 `private static readonly MethodNotFound = -32601;`
    static constexpr int MethodNotFound = -32601;
    // jsonRpcProtocol.ts:74 `private static readonly InternalError = -32603;`
    static constexpr int InternalError = -32603;

    JsonRpcProtocol(std::function<void(const JsonRpcMessage &)> send,
                    std::unique_ptr<IJsonRpcProtocolHandlers> handlers)
        : m_send(std::move(send)), m_handlers(std::move(handlers))
    {
    }

    // jsonRpcProtocol.ts:86 `sendNotification(notification): void`
    void sendNotification(const IJsonRpcNotification &notification)
    {
        IJsonRpcNotification message = notification;
        message.jsonrpc = QStringLiteral("2.0");
        m_send(JsonRpcMessage(message));
    }

    // jsonRpcProtocol.ts:93 `sendRequest<T = unknown>(request, token = CancellationToken.None, onCancel?): Promise<T>`
    std::shared_ptr<Deferred<QVariant>>
    sendRequest(const IJsonRpcRequest &request, CancellationToken &token = cancellationTokenNone(),
                std::optional<std::function<void(const JsonRpcId &)>> onCancel = std::nullopt)
    {
        if (m_isDisposed)
        {
            auto rejected = std::make_shared<Deferred<QVariant>>();
            rejected->reject(QString::fromUtf8(foundation::canceledName));
            return rejected;
        }

        const JsonRpcId id = m_nextRequestId++;
        auto promise = std::make_shared<Deferred<QVariant>>();
        auto cts = std::make_shared<CancellationTokenSource>();
        m_pendingRequests.emplace(id, IPendingRequest{promise, cts});

        auto cancelListener = std::make_shared<std::unique_ptr<IDisposable>>(
            token.onCancellationRequested()([this, id, promise, cts, onCancel]() {
                if (!promise->isSettled())
                {
                    m_pendingRequests.erase(id);
                    cts->cancel();
                    if (onCancel)
                    {
                        (*onCancel)(id);
                    }
                    promise->reject(QString::fromUtf8(foundation::canceledName));
                }
                // 基准 `cancelListener.dispose()`：订阅随 promise 生命周期结束统一释放。
            }));

        IJsonRpcRequest message = request;
        message.jsonrpc = QStringLiteral("2.0");
        message.id = id;
        m_send(JsonRpcMessage(message));

        // 基准 `.finally(() => { cancelListener.dispose(); pendingRequests.delete(id); cts.dispose(true); })`
        auto cleanup = [this, id, cancelListener]() mutable {
            if (*cancelListener)
            {
                (*cancelListener)->dispose();
                cancelListener->reset();
            }
            m_pendingRequests.erase(id);
        };
        std::weak_ptr<Deferred<QVariant>> weakPromise = promise;
        promise->onDidResolve()([cleanup](const AsyncResolvedEvent<QVariant> &) mutable { cleanup(); });
        promise->onDidReject()([cleanup](const QString &) mutable { cleanup(); });
        return promise;
    }

    /**
     * Handles one or more incoming JSON-RPC messages.
     *
     * Returns an array of JSON-RPC response objects generated for any incoming
     * requests in the message(s). Notifications and responses to our own
     * outgoing requests do not produce return values. For batch inputs, the
     * returned responses are in the same order as the corresponding requests.
     *
     * Note: responses are also emitted via the `_send` callback, so callers
     * that rely on the return value should not re-send them.
     */
    // jsonRpcProtocol.ts:137 `handleMessage(message: JsonRpcMessage | JsonRpcMessage[]): Promise<JsonRpcResponse[]>`
    std::shared_ptr<Deferred<std::vector<JsonRpcResponse>>> handleMessage(const JsonRpcMessage &message)
    {
        return handleMessage(std::vector<JsonRpcMessage>{message});
    }

    std::shared_ptr<Deferred<std::vector<JsonRpcResponse>>> handleMessage(const std::vector<JsonRpcMessage> &messages)
    {
        auto replies = std::make_shared<std::vector<JsonRpcResponse>>();
        auto out = std::make_shared<Deferred<std::vector<JsonRpcResponse>>>();
        // 基准 `await this._handleMessage(single)` 逐条串行；C++ 以索引递归推进。
        auto messagesCopy = std::make_shared<std::vector<JsonRpcMessage>>(messages);
        auto cursor = std::make_shared<size_t>(0);
        auto self = std::make_shared<std::function<void()>>();
        std::weak_ptr<Deferred<std::vector<JsonRpcResponse>>> weakOut = out;

        *self = [this, messagesCopy, replies, cursor, self, weakOut]() {
            auto outLocked = weakOut.lock();
            if (!outLocked)
            {
                return;
            }
            if (*cursor >= messagesCopy->size())
            {
                outLocked->resolve(replies);
                return;
            }
            auto reply = this->_handleMessage((*messagesCopy)[(*cursor)++]);
            auto consume = [this, reply, replies, self, weakOut]() {
                auto outInner = weakOut.lock();
                if (!outInner)
                {
                    return;
                }
                if (auto *value = reply->object())
                {
                    if (value->has_value())
                    {
                        replies->push_back(**value);
                    }
                    (*self)();
                }
                else
                {
                    outInner->reject(reply->rejectionReason());
                }
            };
            auto weakReply = std::weak_ptr<Deferred<std::optional<JsonRpcResponse>>>(reply);
            reply->onDidResolve()([consume](const AsyncResolvedEvent<std::optional<JsonRpcResponse>> &) { consume(); });
            reply->onDidReject()([weakOut](const QString &reason) {
                if (auto locked = weakOut.lock())
                {
                    locked->reject(reason);
                }
            });
            (void)weakReply;
            // 基准 `await`：已 settle 的 Deferred 不会再触发订阅，故立即推进。
            if (reply->isSettled())
            {
                consume();
            }
        };

        (*self)();
        return out;
    }

    // jsonRpcProtocol.ts:153 `cancelPendingRequest(id: JsonRpcId): void`
    void cancelPendingRequest(const JsonRpcId &id)
    {
        auto it = m_pendingRequests.find(id);
        if (it != m_pendingRequests.end())
        {
            IPendingRequest request = it->second;
            m_pendingRequests.erase(it);
            request.cts->cancel();
            request.promise->reject(QString::fromUtf8(foundation::canceledName));
        }
    }

    // jsonRpcProtocol.ts:163 `cancelAllRequests(): void`
    void cancelAllRequests()
    {
        std::vector<IPendingRequest> pendings;
        for (auto &entry : m_pendingRequests)
        {
            pendings.push_back(entry.second);
        }
        m_pendingRequests.clear();
        for (auto &pending : pendings)
        {
            pending.cts->cancel();
            pending.promise->reject(QString::fromUtf8(foundation::canceledName));
        }
    }

    // jsonRpcProtocol.ts:271 `dispose(): void`
    void dispose() override
    {
        m_isDisposed = true;
        cancelAllRequests();
        Disposable::dispose();
    }

    // jsonRpcProtocol.ts:276 `static createParseError(message, data?): IJsonRpcErrorResponse`
    static IJsonRpcErrorResponse createParseError(const QString &message, std::optional<QVariant> data = std::nullopt)
    {
        IJsonRpcErrorResponse response;
        response.error.code = ParseError;
        response.error.message = message;
        response.error.data = std::move(data);
        return response;
    }

private:
    // jsonRpcProtocol.ts:172 `_handleMessage(message): Promise<JsonRpcResponse | undefined>`
    std::shared_ptr<Deferred<std::optional<JsonRpcResponse>>> _handleMessage(const JsonRpcMessage &message)
    {
        auto out = std::make_shared<Deferred<std::optional<JsonRpcResponse>>>();
        if (isJsonRpcResponse(message))
        {
            if (std::holds_alternative<IJsonRpcSuccessResponse>(message))
            {
                _handleResult(std::get<IJsonRpcSuccessResponse>(message));
            }
            else
            {
                _handleError(std::get<IJsonRpcErrorResponse>(message));
            }
            out->resolve(std::make_shared<std::optional<JsonRpcResponse>>(std::nullopt));
            return out;
        }

        if (isJsonRpcRequest(message))
        {
            return _handleRequest(std::get<IJsonRpcRequest>(message));
        }

        if (isJsonRpcNotification(message))
        {
            m_handlers->handleNotification(std::get<IJsonRpcNotification>(message));
        }

        out->resolve(std::make_shared<std::optional<JsonRpcResponse>>(std::nullopt));
        return out;
    }

    // jsonRpcProtocol.ts:193 `_handleResult(response): void`
    void _handleResult(const IJsonRpcSuccessResponse &response)
    {
        auto it = m_pendingRequests.find(response.id);
        if (it != m_pendingRequests.end())
        {
            IPendingRequest request = it->second;
            m_pendingRequests.erase(it);
            request.promise->resolve(std::make_shared<QVariant>(response.result));
        }
    }

    // jsonRpcProtocol.ts:202 `_handleError(response): void`
    void _handleError(const IJsonRpcErrorResponse &response)
    {
        if (!response.id.has_value())
        {
            return;
        }

        auto it = m_pendingRequests.find(*response.id);
        if (it != m_pendingRequests.end())
        {
            IPendingRequest request = it->second;
            m_pendingRequests.erase(it);
            request.promise->reject(response.error.message);
        }
    }

    // jsonRpcProtocol.ts:215 `_handleRequest(request): Promise<JsonRpcResponse>`
    std::shared_ptr<Deferred<std::optional<JsonRpcResponse>>> _handleRequest(const IJsonRpcRequest &request)
    {
        auto out = std::make_shared<Deferred<std::optional<JsonRpcResponse>>>();
        if (!m_handlers)
        {
            IJsonRpcErrorResponse response;
            response.jsonrpc = QStringLiteral("2.0");
            response.id = request.id;
            response.error.code = JsonRpcProtocol::MethodNotFound;
            response.error.message = QStringLiteral("Method not found: ") + request.method;
            m_send(JsonRpcMessage(response));
            out->resolve(std::make_shared<std::optional<JsonRpcResponse>>(JsonRpcResponse(response)));
            return out;
        }

        auto cts = std::make_shared<CancellationTokenSource>();
        registerDisposable(toDisposable([cts]() { cts->cancel(); }).release());

        std::shared_ptr<Deferred<QVariant>> resultOrThenable;
        try
        {
            // 基准 `isThenable(resultOrThenable) ? await : resultOrThenable`：本仓 handler 一律返 Deferred。
            resultOrThenable = m_handlers->handleRequest(request, cts->token());
        }
        catch (const JsonRpcError &error)
        {
            IJsonRpcErrorResponse response;
            response.jsonrpc = QStringLiteral("2.0");
            response.id = request.id;
            response.error.code = error.code;
            response.error.message = error.message();
            response.error.data = error.data;
            m_send(JsonRpcMessage(response));
            cts->cancel();
            out->resolve(std::make_shared<std::optional<JsonRpcResponse>>(JsonRpcResponse(response)));
            return out;
        }
        catch (const std::exception &error)
        {
            IJsonRpcErrorResponse response;
            response.jsonrpc = QStringLiteral("2.0");
            response.id = request.id;
            response.error.code = JsonRpcProtocol::InternalError;
            response.error.message = QString::fromUtf8(error.what());
            m_send(JsonRpcMessage(response));
            cts->cancel();
            out->resolve(std::make_shared<std::optional<JsonRpcResponse>>(JsonRpcResponse(response)));
            return out;
        }

        auto onSuccess = [this, request, cts, out](const QVariant &result) {
            IJsonRpcSuccessResponse response;
            response.jsonrpc = QStringLiteral("2.0");
            response.id = request.id;
            response.result = result;
            m_send(JsonRpcMessage(response));
            cts->cancel();
            out->resolve(std::make_shared<std::optional<JsonRpcResponse>>(JsonRpcResponse(response)));
        };
        std::weak_ptr<Deferred<QVariant>> weakResult = resultOrThenable;
        resultOrThenable->onDidResolve()([onSuccess](const AsyncResolvedEvent<QVariant> &event) {
            onSuccess(event.object ? *event.object : QVariant());
        });
        resultOrThenable->onDidReject()([this, request, cts, out](const QString &reason) {
            IJsonRpcErrorResponse response;
            response.jsonrpc = QStringLiteral("2.0");
            response.id = request.id;
            response.error.code = JsonRpcProtocol::InternalError;
            response.error.message = reason.isEmpty() ? QStringLiteral("Internal error") : reason;
            m_send(JsonRpcMessage(response));
            cts->cancel();
            out->resolve(std::make_shared<std::optional<JsonRpcResponse>>(JsonRpcResponse(response)));
        });
        if (resultOrThenable->isSettled())
        {
            if (auto *object = resultOrThenable->object())
            {
                onSuccess(*object);
            }
        }
        (void)weakResult;
        return out;
    }

    int m_nextRequestId = 1;
    std::map<JsonRpcId, IPendingRequest> m_pendingRequests;
    std::function<void(const JsonRpcMessage &)> m_send;
    std::unique_ptr<IJsonRpcProtocolHandlers> m_handlers;
    bool m_isDisposed = false;
};

// jsonRpcProtocol.ts:288 `export function isJsonRpcRequest(message): message is IJsonRpcRequest`
inline bool isJsonRpcRequest(const JsonRpcMessage &message) { return std::holds_alternative<IJsonRpcRequest>(message); }

// jsonRpcProtocol.ts:292 `export function isJsonRpcResponse(message): message is ...`
inline bool isJsonRpcResponse(const JsonRpcMessage &message)
{
    return std::holds_alternative<IJsonRpcSuccessResponse>(message) ||
           std::holds_alternative<IJsonRpcErrorResponse>(message);
}

// jsonRpcProtocol.ts:296 `export function isJsonRpcNotification(message): message is IJsonRpcNotification`
inline bool isJsonRpcNotification(const JsonRpcMessage &message)
{
    return std::holds_alternative<IJsonRpcNotification>(message);
}

} // namespace nextpilot::plotscope::base

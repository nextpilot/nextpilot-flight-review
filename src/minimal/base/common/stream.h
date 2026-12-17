#pragma once

// 对位 VSCode `src/vs/base/common/stream.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`ReadableStreamEventPayload`（:13）、`ReadableStreamEvents`（:15）、`ReadableStream`（:47）、
// `Readable`（:74）、`isReadable`（:83）、`WriteableStream`（:96）、`ReadableBufferedStream`（:135）、
// `isReadableStream`（:154）、`isReadableBufferedStream`（:163）、`IReducer`（:172）、
// `IDataTransformer`（:176）、`IErrorTransformer`（:180）、`ITransformer`（:184）、
// `newWriteableStream`（:189）、`WriteableStreamOptions`（:193）、`WriteableStreamImpl`（:203）、
// `consumeReadable`（:471）、`peekReadable`（:487）、`consumeStream`（:535）、`IStreamListener`（:565）、
// `listenStream`（:589）、`peekStream`（:618）、`toStream`（:672）、`emptyStream`（:683）、
// `toReadable`（:693）、`transform`（:712）、`prefixedReadable`（:728）、`prefixedStream`（:758）。
//
// 承载差异（如实标注）：
//   - 基准 `on(event, callback)` 三支重载落"按回调签名分派"的三个 `on` 重载（`(T)` / `(Error)` / `()`）：
//     C++ 无字符串字面量重载，事件名信息由回调签名承载，故 `event` 形参不再保留。
//     同理 `removeListener(event, callback)` 落三个按回调签名分派的 `removeListener` 重载。
//   - 基准按"函数对象相等性"移除监听；C++ 落"按实参对象地址（身份令牌）移除"：
//     监听回调按值复制保存（调用安全），另存 `&callback` 作身份，仅用于比较、不解引用。
//   - 基准 `on(...): void` 落 `std::unique_ptr<IDisposable>`（C++ 惯用退订句柄；忽略返回即基准用法）。
//   - 基准 `write(data): void | Promise<void>` 落 `std::shared_ptr<Deferred<std::monostate>>`，
//     基准 void 分支落空指针；`Promise<void>` 用 `Deferred<std::monostate>` 承载（Deferred 必须带值对象）。
//   - 基准 `read(): T | null` 落 `std::optional<T>`（nullopt 对位 null）。
//   - 基准 `peekReadable(): T | Readable<T>` 落 `std::variant<T, std::shared_ptr<Readable<T>>>`。
//   - 基准 `ReadableStreamEventPayload<T> = T | Error | 'end'` 落
//     `std::variant<T, foundation::Error, std::monostate>`（'end' 字面量由 monostate 承载）。
//   - 基准 `IReducer` / `IDataTransformer` / `IErrorTransformer` 这类"单签名接口"落函数别名。
//   - 基准 `IReducer<T> | null` 落空 `std::function`（空即可调性判定）。
//   - 基准 `isXxx(obj): obj is Xxx` 的结构判定在静态类型下退化为非空判定（编不过的类型本就不会传进来）。
//   - 基准 `emptyStream(): ReadableStream<never>` 落 `ReadableStream<std::monostate>`（C++ 无 never 类型）。
//   - 基准返回对象字面量的工厂（`peekReadable`、`toReadable`、`prefixedReadable`）落函数内局部类，
//     与 json.h 的 `createScanner` 同一做法，不自造模块级具名类型。
//   - 基准 `onUnexpectedError(error)` 落 `foundation::onUnexpectedError(error)`。
//   - 基准 `token?: CancellationToken` 落 `const CancellationToken *token = nullptr`（可选引用语义）。
//   - 基准靠 GC 回收"监听器持有 stream 自身"的环；C++ 中该环在 `dispose`（移除监听）时解除，
//     调用方若中途放弃而不 dispose，会留下自引用（与基准的可达性差异如实标注）。

#include "base/common/cancellation.h"
#include "base/common/errors.h"
#include "base/common/lifecycle.h"

#include <QString>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// stream.ts:13 `export type ReadableStreamEventPayload<T> = T | Error | 'end'`
template <typename T>
using ReadableStreamEventPayload = std::variant<T, foundation::Error, std::monostate>; // 'end' 由 monostate 承载

// stream.ts:15 `export interface ReadableStreamEvents<T>`
template <typename T> class ReadableStreamEvents
{
public:
    virtual ~ReadableStreamEvents() = default;

    // 基准 `on('data', callback)` / `on('error', callback)` / `on('end', callback)` 的三支重载。
    virtual std::unique_ptr<IDisposable> on(const std::function<void(const T &)> &callback) = 0;
    virtual std::unique_ptr<IDisposable> on(const std::function<void(const foundation::Error &)> &callback) = 0;
    virtual std::unique_ptr<IDisposable> on(const std::function<void()> &callback) = 0;
};

// stream.ts:47 `export interface ReadableStream<T> extends ReadableStreamEvents<T>`
template <typename T> class ReadableStream : public ReadableStreamEvents<T>
{
public:
    // 对位基准注释：Stops emitting any events until resume() is called.
    virtual void pause() = 0;
    // 对位基准注释：Starts emitting events again after pause() was called.
    virtual void resume() = 0;
    // 对位基准注释：Destroys the stream and stops emitting any event.
    virtual void destroy() = 0;
    // 对位基准注释：Allows to remove a listener that was previously added.
    virtual void removeListener(const std::function<void(const T &)> &callback) = 0;
    virtual void removeListener(const std::function<void(const foundation::Error &)> &callback) = 0;
    virtual void removeListener(const std::function<void()> &callback) = 0;
};

// stream.ts:74 `export interface Readable<T>`
template <typename T> class Readable
{
public:
    virtual ~Readable() = default;

    // 基准注释：Read data from the underlying source. Will return null to indicate that no more data can be read.
    virtual std::optional<T> read() = 0;
};

// stream.ts:83 `export function isReadable<T>(obj): obj is Readable<T>`
template <typename T> bool isReadable(const Readable<T> *obj) { return obj != nullptr; }

// stream.ts:96 `export interface WriteableStream<T> extends ReadableStream<T>`
template <typename T> class WriteableStream : public ReadableStream<T>
{
public:
    // 基准 `write(data): void | Promise<void>`
    virtual std::shared_ptr<Deferred<std::monostate>> write(const T &data) = 0;
    virtual void error(const foundation::Error &error) = 0;
    // 基准 `end(result?: T)`
    virtual void end(const std::optional<T> &result = std::nullopt) = 0;
};

// stream.ts:135 `export interface ReadableBufferedStream<T>`
template <typename T> struct ReadableBufferedStream
{
    std::shared_ptr<ReadableStream<T>> stream; // The original stream that is being read.
    std::vector<T> buffer;                     // An array of chunks already read from this stream.
    bool ended;                                // Signals if the stream has ended or not.
};

// stream.ts:154 `export function isReadableStream<T>(obj): obj is ReadableStream<T>`
template <typename T> bool isReadableStream(const ReadableStream<T> *obj) { return obj != nullptr; }

// stream.ts:163 `export function isReadableBufferedStream<T>(obj): obj is ReadableBufferedStream<T>`
template <typename T> bool isReadableBufferedStream(const ReadableBufferedStream<T> *obj)
{
    // 基准：isReadableStream(candidate.stream) && Array.isArray(buffer) && typeof ended === 'boolean'
    return obj != nullptr && isReadableStream(obj->stream.get());
}

// stream.ts:172 `export interface IReducer<T, R = T>`
template <typename T, typename R = T> using IReducer = std::function<R(const std::vector<T> &)>;

// stream.ts:176 `export interface IDataTransformer<Original, Transformed>`
template <typename Original, typename Transformed>
using IDataTransformer = std::function<Transformed(const Original &)>;

// stream.ts:180 `export interface IErrorTransformer`
using IErrorTransformer = std::function<foundation::Error(const foundation::Error &)>;

// stream.ts:184 `export interface ITransformer<Original, Transformed>`
template <typename Original, typename Transformed> struct ITransformer
{
    IDataTransformer<Original, Transformed> data;
    std::optional<IErrorTransformer> error;
};

// stream.ts:193 `export interface WriteableStreamOptions`
struct WriteableStreamOptions
{
    // The number of objects to buffer before WriteableStream#write() signals back that the buffer is full.
    std::optional<int> highWaterMark;
};

// stream.ts:203 `class WriteableStreamImpl<T> implements WriteableStream<T>`
template <typename T> class WriteableStreamImpl final : public WriteableStream<T>
{
private:
    // 基准 `listeners.data[i]` 等的元素形状：回调副本（调用用）+ 身份令牌（移除用）。
    struct DataListener
    {
        std::function<void(const T &)> fn;
        const void *identity;
    };
    struct ErrorListener
    {
        std::function<void(const foundation::Error &)> fn;
        const void *identity;
    };
    struct EndListener
    {
        std::function<void()> fn;
        const void *identity;
    };

    // 基准 `private readonly state / buffer / listeners / pendingWritePromises` 四块字段。
    struct State
    {
        bool flowing = false;
        bool ended = false;
        bool destroyed = false;

        std::vector<T> data;
        std::vector<foundation::Error> errors;

        std::vector<DataListener> dataListeners;
        std::vector<ErrorListener> errorListeners;
        std::vector<EndListener> endListeners;

        std::vector<std::shared_ptr<Deferred<std::monostate>>> pendingWritePromises;
    };

public:
    // 基准 `constructor(private reducer: IReducer<T> | null, private options?: WriteableStreamOptions)`
    explicit WriteableStreamImpl(IReducer<T> reducer, std::optional<WriteableStreamOptions> options = std::nullopt)
        : m_state(std::make_shared<State>()), m_reducer(std::move(reducer)), m_options(std::move(options))
    {
    }

    void pause() override
    {
        if (m_state->destroyed)
            return;

        m_state->flowing = false;
    }

    void resume() override
    {
        if (m_state->destroyed)
            return;

        if (!m_state->flowing)
        {
            m_state->flowing = true;

            // emit buffered events
            flowData();
            flowErrors();
            flowEnd();
        }
    }

    std::shared_ptr<Deferred<std::monostate>> write(const T &data) override
    {
        if (m_state->destroyed)
            return nullptr;

        // flowing: directly send the data to listeners
        if (m_state->flowing)
        {
            emitData(data);
            return nullptr;
        }

        // not yet flowing: buffer data until flowing
        m_state->data.push_back(data);

        // highWaterMark: if configured, signal back when buffer reached limits
        if (m_options.has_value() && m_options->highWaterMark.has_value() &&
            static_cast<int>(m_state->data.size()) > *m_options->highWaterMark)
        {
            auto pending = std::make_shared<Deferred<std::monostate>>();
            m_state->pendingWritePromises.push_back(pending);
            return pending;
        }

        return nullptr;
    }

    void error(const foundation::Error &error) override
    {
        if (m_state->destroyed)
            return;

        // flowing: directly send the error to listeners
        if (m_state->flowing)
        {
            emitError(error);
            return;
        }

        // not yet flowing: buffer errors until flowing
        m_state->errors.push_back(error);
    }

    void end(const std::optional<T> &result = std::nullopt) override
    {
        if (m_state->destroyed)
            return;

        // end with data if provided
        if (result.has_value())
            write(*result);

        // flowing: send end event to listeners
        if (m_state->flowing)
        {
            emitEnd();

            destroy();
            return;
        }

        // not yet flowing: remember state
        m_state->ended = true;
    }

    std::unique_ptr<IDisposable> on(const std::function<void(const T &)> &callback) override
    {
        if (m_state->destroyed)
            return toDisposable([] {});

        m_state->dataListeners.push_back(DataListener{callback, &callback});

        // switch into flowing mode as soon as the first 'data'
        // listener is added and we are not yet in flowing mode
        resume();

        std::weak_ptr<State> weak = m_state;
        const void *identity = &callback;
        return toDisposable([weak, identity]() {
            const std::shared_ptr<State> state = weak.lock();
            if (!state)
                return;
            for (auto it = state->dataListeners.begin(); it != state->dataListeners.end(); ++it)
            {
                if (it->identity == identity)
                {
                    state->dataListeners.erase(it);
                    return;
                }
            }
        });
    }

    std::unique_ptr<IDisposable> on(const std::function<void(const foundation::Error &)> &callback) override
    {
        if (m_state->destroyed)
            return toDisposable([] {});

        m_state->errorListeners.push_back(ErrorListener{callback, &callback});

        // emit buffered 'error' events unless done already
        // now that we know that we have at least one listener
        if (m_state->flowing)
            flowErrors();

        std::weak_ptr<State> weak = m_state;
        const void *identity = &callback;
        return toDisposable([weak, identity]() {
            const std::shared_ptr<State> state = weak.lock();
            if (!state)
                return;
            for (auto it = state->errorListeners.begin(); it != state->errorListeners.end(); ++it)
            {
                if (it->identity == identity)
                {
                    state->errorListeners.erase(it);
                    return;
                }
            }
        });
    }

    std::unique_ptr<IDisposable> on(const std::function<void()> &callback) override
    {
        if (m_state->destroyed)
            return toDisposable([] {});

        m_state->endListeners.push_back(EndListener{callback, &callback});

        // emit 'end' event directly if we are flowing
        // and the end has already been reached
        if (m_state->flowing && flowEnd())
            destroy();

        std::weak_ptr<State> weak = m_state;
        const void *identity = &callback;
        return toDisposable([weak, identity]() {
            const std::shared_ptr<State> state = weak.lock();
            if (!state)
                return;
            for (auto it = state->endListeners.begin(); it != state->endListeners.end(); ++it)
            {
                if (it->identity == identity)
                {
                    state->endListeners.erase(it);
                    return;
                }
            }
        });
    }

    void removeListener(const std::function<void(const T &)> &callback) override
    {
        removeByIdentity(&m_state->dataListeners, &callback);
    }

    void removeListener(const std::function<void(const foundation::Error &)> &callback) override
    {
        removeByIdentity(&m_state->errorListeners, &callback);
    }

    void removeListener(const std::function<void()> &callback) override
    {
        removeByIdentity(&m_state->endListeners, &callback);
    }

    void destroy() override
    {
        if (!m_state->destroyed)
        {
            m_state->destroyed = true;
            m_state->ended = true;

            m_state->data.clear();
            m_state->errors.clear();

            m_state->dataListeners.clear();
            m_state->errorListeners.clear();
            m_state->endListeners.clear();

            m_state->pendingWritePromises.clear();
        }
    }

private:
    template <typename Listener> static void removeByIdentity(std::vector<Listener> *listeners, const void *identity)
    {
        for (auto it = listeners->begin(); it != listeners->end(); ++it)
        {
            if (it->identity == identity)
            {
                listeners->erase(it);
                return;
            }
        }
    }

    void emitData(const T &data)
    {
        // slice to avoid listener mutation from delivering event
        const std::vector<DataListener> snapshot = m_state->dataListeners;
        for (const DataListener &listener : snapshot)
            listener.fn(data);
    }

    void emitError(const foundation::Error &error)
    {
        if (m_state->errorListeners.empty())
        {
            foundation::onUnexpectedError(error); // nobody listened to this error so we log it as unexpected
            return;
        }

        const std::vector<ErrorListener> snapshot = m_state->errorListeners;
        for (const ErrorListener &listener : snapshot)
            listener.fn(error);
    }

    void emitEnd()
    {
        const std::vector<EndListener> snapshot = m_state->endListeners;
        for (const EndListener &listener : snapshot)
            listener.fn();
    }

    void flowData()
    {
        // if buffer is empty, nothing to do
        if (m_state->data.empty())
            return;

        // if buffer data can be reduced into a single object, emit the reduced data
        if (m_reducer)
        {
            const T fullDataBuffer = m_reducer(m_state->data);
            emitData(fullDataBuffer);
        }
        else
        {
            // otherwise emit each buffered data instance individually
            for (const T &data : m_state->data)
                emitData(data);
        }

        m_state->data.clear();

        // when the buffer is empty, resolve all pending writers
        const std::vector<std::shared_ptr<Deferred<std::monostate>>> pending = m_state->pendingWritePromises;
        m_state->pendingWritePromises.clear();
        for (const std::shared_ptr<Deferred<std::monostate>> &promise : pending)
            promise->resolve(std::make_shared<std::monostate>());
    }

    void flowErrors()
    {
        if (!m_state->errorListeners.empty())
        {
            for (const foundation::Error &error : m_state->errors)
                emitError(error);

            m_state->errors.clear();
        }
    }

    bool flowEnd()
    {
        if (m_state->ended)
        {
            emitEnd();

            return !m_state->endListeners.empty();
        }

        return false;
    }

    std::shared_ptr<State> m_state;
    IReducer<T> m_reducer;
    std::optional<WriteableStreamOptions> m_options;
};

// stream.ts:189 `export function newWriteableStream<T>(reducer, options?)`
template <typename T>
std::shared_ptr<WriteableStream<T>> newWriteableStream(IReducer<T> reducer,
                                                       std::optional<WriteableStreamOptions> options = std::nullopt)
{
    return std::make_shared<WriteableStreamImpl<T>>(std::move(reducer), std::move(options));
}

// stream.ts:471 `export function consumeReadable<T>(readable, reducer): T`
template <typename T> T consumeReadable(std::shared_ptr<Readable<T>> readable, IReducer<T> reducer)
{
    std::vector<T> chunks;

    std::optional<T> chunk;
    while ((chunk = readable->read()).has_value())
        chunks.push_back(*chunk);

    return reducer(chunks);
}

// stream.ts:487 `export function peekReadable<T>(readable, reducer, maxChunks): T | Readable<T>`
template <typename T>
std::variant<T, std::shared_ptr<Readable<T>>> peekReadable(std::shared_ptr<Readable<T>> readable, IReducer<T> reducer,
                                                           int maxChunks)
{
    std::vector<T> chunks;

    std::optional<T> chunk; // 基准 `chunk: T | null | undefined`
    bool hasChunk = false;  // 基准 `chunk !== undefined`

    while (true)
    {
        std::optional<T> next = readable->read();
        chunk = next;
        hasChunk = next.has_value();
        if (!next.has_value() || static_cast<int>(chunks.size()) >= maxChunks)
            break;
        chunks.push_back(*next);
    }

    // If the last chunk is null, it means we reached the end of
    // the readable and return all the data at once
    if (!chunk.has_value() && !chunks.empty())
        return reducer(chunks);

    // Otherwise, we still have a chunk, it means we reached the maxChunks
    // value and as such we return a new Readable that first returns
    // the existing read chunks and then continues with reading from
    // the underlying readable.
    class PrefixedReadable final : public Readable<T>
    {
    public:
        PrefixedReadable(std::shared_ptr<Readable<T>> source, std::vector<T> buffered, std::optional<T> lastChunk,
                         bool hasLastChunk)
            : m_source(std::move(source)), m_chunks(std::move(buffered)), m_chunk(std::move(lastChunk)),
              m_hasChunk(hasLastChunk)
        {
        }

        std::optional<T> read() override
        {
            // First consume chunks from our array
            if (!m_chunks.empty())
            {
                const T first = m_chunks.front();
                m_chunks.erase(m_chunks.begin());
                return first;
            }

            // Then ensure to return our last read chunk
            if (m_hasChunk)
            {
                const T lastReadChunk = *m_chunk;

                // explicitly use undefined here to indicate that we consumed
                // the chunk, which could have either been null or valued.
                m_hasChunk = false;

                return lastReadChunk;
            }

            // Finally delegate back to the Readable
            return m_source->read();
        }

    private:
        std::shared_ptr<Readable<T>> m_source;
        std::vector<T> m_chunks;
        std::optional<T> m_chunk;
        bool m_hasChunk;
    };

    return std::shared_ptr<Readable<T>>(
        std::make_shared<PrefixedReadable>(std::move(readable), std::move(chunks), chunk, hasChunk));
}

// stream.ts:565 `export interface IStreamListener<T>`
template <typename T> struct IStreamListener
{
    std::function<void(const T &)> onData;
    std::function<void(const foundation::Error &)> onError;
    std::function<void()> onEnd;
};

// stream.ts:589 `export function listenStream<T>(stream, listener, token?)`
template <typename T>
void listenStream(std::shared_ptr<ReadableStreamEvents<T>> stream, IStreamListener<T> listener,
                  const foundation::CancellationToken *token = nullptr)
{
    stream->on(std::function<void(const foundation::Error &)>([listener, token](const foundation::Error &error) {
        if (!token || !token->isCancellationRequested())
            listener.onError(error);
    }));

    stream->on(std::function<void()>([listener, token]() {
        if (!token || !token->isCancellationRequested())
            listener.onEnd();
    }));

    // Adding the `data` listener will turn the stream
    // into flowing mode. As such it is important to
    // add this listener last (DO NOT CHANGE!)
    stream->on(std::function<void(const T &)>([listener, token](const T &data) {
        if (!token || !token->isCancellationRequested())
            listener.onData(data);
    }));
}

// stream.ts:535 `export function consumeStream<T, R = T>(stream, reducer): Promise<R>`
template <typename T, typename R = T>
std::shared_ptr<Deferred<R>> consumeStream(std::shared_ptr<ReadableStreamEvents<T>> stream, IReducer<T, R> reducer)
{
    auto result = std::make_shared<Deferred<R>>();
    auto chunks = std::make_shared<std::vector<T>>();

    IStreamListener<T> listener;
    listener.onData = [chunks](const T &chunk) { chunks->push_back(chunk); };
    listener.onError = [result](const foundation::Error &error) { result->reject(error.message()); };
    listener.onEnd = [result, chunks, reducer]() { result->resolve(std::make_shared<R>(reducer(*chunks))); };

    listenStream<T>(std::move(stream), std::move(listener));

    return result;
}

// stream.ts:536 `export function consumeStream(stream): Promise<undefined>`
template <typename T>
std::shared_ptr<Deferred<std::monostate>> consumeStream(std::shared_ptr<ReadableStreamEvents<T>> stream)
{
    auto result = std::make_shared<Deferred<std::monostate>>();

    IStreamListener<T> listener;
    listener.onData = [](const T &) {};
    listener.onError = [result](const foundation::Error &) { result->resolve(std::make_shared<std::monostate>()); };
    listener.onEnd = [result]() { result->resolve(std::make_shared<std::monostate>()); };

    listenStream<T>(std::move(stream), std::move(listener));

    return result;
}

// stream.ts:618 `export function peekStream<T>(stream, maxChunks): Promise<ReadableBufferedStream<T>>`
template <typename T>
std::shared_ptr<Deferred<ReadableBufferedStream<T>>> peekStream(std::shared_ptr<ReadableStream<T>> stream,
                                                                int maxChunks)
{
    auto result = std::make_shared<Deferred<ReadableBufferedStream<T>>>();
    auto disposables = std::make_shared<DisposableStore>();
    auto buffer = std::make_shared<std::vector<T>>();

    // Data Listener
    const std::function<void(const T &)> dataListener = [stream, maxChunks, result, disposables,
                                                         buffer](const T &chunk) {
        // Add to buffer
        buffer->push_back(chunk);

        // We reached maxChunks and thus need to return
        if (static_cast<int>(buffer->size()) > maxChunks)
        {
            // Dispose any listeners and ensure to pause the
            // stream so that it can be consumed again by caller
            disposables->dispose();
            stream->pause();

            result->resolve(
                std::make_shared<ReadableBufferedStream<T>>(ReadableBufferedStream<T>{stream, *buffer, false}));
        }
    };

    // Error Listener
    const std::function<void(const foundation::Error &)> errorListener = [result,
                                                                          disposables](const foundation::Error &error) {
        disposables->dispose();
        result->reject(error.message());
    };

    // End Listener
    const std::function<void()> endListener = [stream, result, disposables, buffer]() {
        disposables->dispose();
        result->resolve(std::make_shared<ReadableBufferedStream<T>>(ReadableBufferedStream<T>{stream, *buffer, true}));
    };

    disposables->add(std::shared_ptr<IDisposable>(
        toDisposable([stream, errorListener]() { stream->removeListener(errorListener); })));
    stream->on(errorListener);

    disposables->add(
        std::shared_ptr<IDisposable>(toDisposable([stream, endListener]() { stream->removeListener(endListener); })));
    stream->on(endListener);

    // Important: leave the `data` listener last because
    // this can turn the stream into flowing mode and we
    // want `error` events to be received as well.
    disposables->add(
        std::shared_ptr<IDisposable>(toDisposable([stream, dataListener]() { stream->removeListener(dataListener); })));
    stream->on(dataListener);

    return result;
}

// stream.ts:672 `export function toStream<T>(t, reducer): ReadableStream<T>`
template <typename T> std::shared_ptr<ReadableStream<T>> toStream(const T &t, IReducer<T> reducer)
{
    const std::shared_ptr<WriteableStream<T>> stream = newWriteableStream<T>(std::move(reducer));

    stream->end(t);

    return stream;
}

// stream.ts:683 `export function emptyStream(): ReadableStream<never>`
inline std::shared_ptr<ReadableStream<std::monostate>> emptyStream()
{
    // C++ 无 never 类型，用 std::monostate 承载。
    const std::shared_ptr<WriteableStream<std::monostate>> stream =
        newWriteableStream<std::monostate>([](const std::vector<std::monostate> &) -> std::monostate {
            throw foundation::Error(QStringLiteral("not supported"));
        });
    stream->end();

    return stream;
}

// stream.ts:693 `export function toReadable<T>(t): Readable<T>`
template <typename T> std::shared_ptr<Readable<T>> toReadable(const T &t)
{
    class SingleReadable final : public Readable<T>
    {
    public:
        explicit SingleReadable(const T &value) : m_value(value) {}

        std::optional<T> read() override
        {
            if (m_consumed)
                return std::nullopt;

            m_consumed = true;

            return m_value;
        }

    private:
        T m_value;
        bool m_consumed = false;
    };

    return std::make_shared<SingleReadable>(t);
}

// stream.ts:712 `export function transform<Original, Transformed>(stream, transformer, reducer)`
template <typename Original, typename Transformed>
std::shared_ptr<ReadableStream<Transformed>> transform(std::shared_ptr<ReadableStreamEvents<Original>> stream,
                                                       ITransformer<Original, Transformed> transformer,
                                                       IReducer<Transformed> reducer)
{
    const std::shared_ptr<WriteableStream<Transformed>> target = newWriteableStream<Transformed>(std::move(reducer));

    IStreamListener<Original> listener;
    listener.onData = [target, transformer](const Original &data) { target->write(transformer.data(data)); };
    listener.onError = [target, transformer](const foundation::Error &error) {
        target->error(transformer.error.has_value() ? (*transformer.error)(error) : error);
    };
    listener.onEnd = [target]() { target->end(); };

    listenStream<Original>(std::move(stream), std::move(listener));

    return target;
}

// stream.ts:728 `export function prefixedReadable<T>(prefix, readable, reducer): Readable<T>`
template <typename T>
std::shared_ptr<Readable<T>> prefixedReadable(const T &prefix, std::shared_ptr<Readable<T>> readable,
                                              IReducer<T> reducer)
{
    class PrefixedReadable final : public Readable<T>
    {
    public:
        PrefixedReadable(const T &prefix, std::shared_ptr<Readable<T>> source, IReducer<T> reduce)
            : m_prefix(prefix), m_source(std::move(source)), m_reducer(std::move(reduce))
        {
        }

        std::optional<T> read() override
        {
            const std::optional<T> chunk = m_source->read();

            // Handle prefix only once
            if (!m_prefixHandled)
            {
                m_prefixHandled = true;

                // If we have also a read-result, make
                // sure to reduce it to a single result
                if (chunk.has_value())
                    return m_reducer(std::vector<T>{m_prefix, *chunk});

                // Otherwise, just return prefix directly
                return m_prefix;
            }

            return chunk;
        }

    private:
        T m_prefix;
        std::shared_ptr<Readable<T>> m_source;
        IReducer<T> m_reducer;
        bool m_prefixHandled = false;
    };

    return std::make_shared<PrefixedReadable>(prefix, std::move(readable), std::move(reducer));
}

// stream.ts:758 `export function prefixedStream<T>(prefix, stream, reducer): ReadableStream<T>`
template <typename T>
std::shared_ptr<ReadableStream<T>> prefixedStream(const T &prefix, std::shared_ptr<ReadableStream<T>> stream,
                                                  IReducer<T> reducer)
{
    auto prefixHandled = std::make_shared<bool>(false);

    const std::shared_ptr<WriteableStream<T>> target = newWriteableStream<T>(std::move(reducer));

    IStreamListener<T> listener;
    listener.onData = [target, prefixHandled, prefix, reducer](const T &data) {
        // Handle prefix only once
        if (!*prefixHandled)
        {
            *prefixHandled = true;

            target->write(reducer(std::vector<T>{prefix, data}));
            return;
        }

        target->write(data);
    };
    listener.onError = [target](const foundation::Error &error) { target->error(error); };
    listener.onEnd = [target, prefixHandled, prefix]() {
        // Handle prefix only once
        if (!*prefixHandled)
        {
            *prefixHandled = true;

            target->write(prefix);
        }

        target->end();
    };

    listenStream<T>(std::move(stream), std::move(listener));

    return target;
}

} // namespace nextpilot::plotscope::base

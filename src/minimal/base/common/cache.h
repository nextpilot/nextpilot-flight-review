#pragma once

// 对位 VSCode `src/vs/base/common/cache.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `CacheResult`（cache.ts:9）、`Cache`（:13）、`identity`（:37）、`ICacheOptions`（:43）、
// `LRUCachedFunction`（:52）、`CachedFunction`（:92）、`WeakCachedFunction`（:131）。
//
// 语言映射：
//   - `Promise<T>` 落成 `std::shared_future<T>`；`CancellationToken` / `CancellationTokenSource` 取
//     cancellation.h，`CacheResult.dispose` 的闭包（置空 result、cancel 并 dispose 源）用
//     `std::function<void()>` 成员 `_dispose` 承载。
//   - `unknown` 类型的缓存键落成 `QVariant`（按 `QVariant::operator==` 判等，对应基准的严格相等键比较）。
//   - `Map<TArg, TComputed>` / `Map<unknown, TComputed>` / `WeakMap` 落成按插入顺序保存的键值对表
//     （线性查找）。`WeakMap` 的弱引用回收在 C++ 无对应语义，`WeakCachedFunction` 同样保留强引用。

#include "base/common/cancellation.h"
#include "base/common/lifecycle.h"

#include <QVariant>

#include <future>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

template <typename T> struct CacheResult : IDisposable
{
    std::shared_future<T> promise;
    // 对位基准 `dispose: () => { ... }` 闭包（置空缓存结果、取消并释放 token 源）。
    std::function<void()> _dispose;

    CacheResult(std::shared_future<T> promise, std::function<void()> dispose)
        : promise(std::move(promise)), _dispose(std::move(dispose))
    {
    }

    void dispose() override
    {
        if (_dispose)
        {
            _dispose();
        }
    }
};

template <typename T> class Cache
{
private:
    std::optional<CacheResult<T>> result;
    std::function<std::shared_future<T>(const foundation::CancellationToken &)> task;

public:
    explicit Cache(std::function<std::shared_future<T>(const foundation::CancellationToken &)> task)
        : task(std::move(task))
    {
    }

    CacheResult<T> get()
    {
        if (result)
        {
            return *result;
        }

        auto cts = std::make_shared<foundation::CancellationTokenSource>();
        const std::shared_future<T> promise = this->task(cts->token());

        result = CacheResult<T>{promise, [this, cts]() {
                                    result = std::nullopt;
                                    cts->cancel();
                                    cts->dispose();
                                }};

        return *result;
    }
};

template <typename T> T identity(T t) { return t; }

template <typename TArg> struct ICacheOptions
{
    /**
     * The cache key is used to identify the cache entry.
     * Strict equality is used to compare cache keys.
     */
    std::function<QVariant(const TArg &)> getCacheKey;
};

/**
 * Uses a LRU cache to make a given parametrized function cached.
 * Caches just the last key/value.
 */
template <typename TArg, typename TComputed> class LRUCachedFunction
{
private:
    std::optional<TComputed> lastCache;
    QVariant lastArgKey;

    std::function<TComputed(const TArg &)> _fn;
    std::function<QVariant(const TArg &)> _computeKey;

public:
    explicit LRUCachedFunction(std::function<TComputed(const TArg &)> fn)
        : _fn(std::move(fn)), _computeKey([](const TArg &arg) { return QVariant::fromValue(arg); })
    {
    }

    LRUCachedFunction(const ICacheOptions<TArg> &options, std::function<TComputed(const TArg &)> fn)
        : _fn(std::move(fn)), _computeKey(options.getCacheKey)
    {
    }

    TComputed get(const TArg &arg)
    {
        const QVariant key = _computeKey(arg);
        if (lastArgKey != key)
        {
            lastArgKey = key;
            lastCache = _fn(arg);
        }
        return *lastCache;
    }
};

/**
 * Uses an unbounded cache to memoize the results of the given function.
 */
template <typename TArg, typename TComputed> class CachedFunction
{
private:
    std::vector<std::pair<TArg, TComputed>> _map;
    std::vector<std::pair<QVariant, TComputed>> _map2;

public:
    const std::vector<std::pair<TArg, TComputed>> &cachedValues() const { return _map; }

private:
    std::function<TComputed(const TArg &)> _fn;
    std::function<QVariant(const TArg &)> _computeKey;

public:
    explicit CachedFunction(std::function<TComputed(const TArg &)> fn)
        : _fn(std::move(fn)), _computeKey([](const TArg &arg) { return QVariant::fromValue(arg); })
    {
    }

    CachedFunction(const ICacheOptions<TArg> &options, std::function<TComputed(const TArg &)> fn)
        : _fn(std::move(fn)), _computeKey(options.getCacheKey)
    {
    }

    TComputed get(const TArg &arg)
    {
        const QVariant key = _computeKey(arg);
        for (const auto &entry : _map2)
        {
            if (entry.first == key)
            {
                return entry.second;
            }
        }

        TComputed value = _fn(arg);
        _map.emplace_back(arg, value);
        _map2.emplace_back(key, value);
        return value;
    }
};

/**
 * Uses an unbounded cache to memoize the results of the given function.
 */
template <typename TArg, typename TComputed> class WeakCachedFunction
{
private:
    std::vector<std::pair<QVariant, TComputed>> _map;

    std::function<TComputed(const TArg &)> _fn;
    std::function<QVariant(const TArg &)> _computeKey;

public:
    explicit WeakCachedFunction(std::function<TComputed(const TArg &)> fn)
        : _fn(std::move(fn)), _computeKey([](const TArg &arg) { return QVariant::fromValue(arg); })
    {
    }

    WeakCachedFunction(const ICacheOptions<TArg> &options, std::function<TComputed(const TArg &)> fn)
        : _fn(std::move(fn)), _computeKey(options.getCacheKey)
    {
    }

    TComputed get(const TArg &arg)
    {
        const QVariant key = _computeKey(arg);
        for (const auto &entry : _map)
        {
            if (entry.first == key)
            {
                return entry.second;
            }
        }

        TComputed value = _fn(arg);
        _map.emplace_back(key, value);
        return value;
    }
};

} // namespace nextpilot::plotscope::base

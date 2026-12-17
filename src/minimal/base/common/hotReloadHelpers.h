#pragma once

// 对位 VSCode `src/vs/base/common/hotReloadHelpers.ts`（1.148.0，commit 661626d0）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 逐成员对位清单（基准行号 → 本仓符号）：
//   :9 readHotReloadableExport、:14 observeHotReloadableExports、:32 classes、:34 createHotClass。
//
// 承载差异：
//   1. 基准 `values: any[]` 落 `std::vector<QVariant>`（JS 的 any 在 C++ 只有 QVariant 一种载体），
//      `oldExports` 的 `Object.values(...)` 落 `std::map<QString, QVariant>` 的值遍历，
//      `values.includes(v)` 落逐项 `QVariant` 相等比较。
//   2. 基准 `classes` 是一张 `Map<string, ISettableObservable<unknown>>`，用 unknown 串起所有类型；
//      C++ 的 unknown 没有共同载体，落成按 T 各自一份的表（模板函数内的函数级静态），键仍是类名。
//   3. 基准 `const id = (clazz as any).name` 取构造器名；C++ 没有类名反射，id 由调用方给出
//      （多出来的形参见文件头本条，不是新名字）。
//   4. 基准 `setTimeout(() => existing.set(clazz, undefined), 0)` 落 `QTimer::singleShot(0, ...)`，
//      `set` 的第二、三参落 `nullptr` 与 `std::monostate{}`（事务与变更描述未搬，同 observable.h）。
//   5. 热重载开关与 handler 登记沿用 hotReload.h 的 `isHotReloadEnabled` / `registerHotReloadHandler`。

#include "base/common/hotReload.h"
#include "base/common/observable.h"

#include <QString>
#include <QTimer>
#include <QVariant>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 hotReloadHelpers.ts:14 `observeHotReloadableExports(values: any[], reader: IReader | undefined)`。
inline void observeHotReloadableExports(const std::vector<QVariant> &values, const IReader *reader)
{
    if (!isHotReloadEnabled())
    {
        return;
    }

    const std::shared_ptr<IObservable<void>> o = observableSignalFromEvent(
        QStringLiteral("reload"),
        [values](const foundation::EventType<void>::Listener &listener) -> std::unique_ptr<IDisposable> {
            return registerHotReloadHandler(
                [values, listener](const std::map<QString, QVariant> &oldExports, const QString &newSrc,
                                   const IHotReloadConfig &config) -> std::optional<AcceptNewExportsHandler> {
                    (void)newSrc;
                    (void)config;

                    bool stillReferenced = false;
                    for (const auto &entry : oldExports)
                    {
                        for (const QVariant &value : values)
                        {
                            if (entry.second == value)
                            {
                                stillReferenced = true;
                                break;
                            }
                        }
                        if (stillReferenced)
                        {
                            break;
                        }
                    }

                    if (!stillReferenced)
                    {
                        return std::nullopt;
                    }

                    return [listener](const std::map<QString, QVariant> &) {
                        listener();
                        return true;
                    };
                });
        });

    o->read(reader);
}

// 对位 hotReloadHelpers.ts:9 `readHotReloadableExport<T>(value: T, reader: IReader | undefined): T`。
template <typename T> T readHotReloadableExport(const T &value, const IReader *reader)
{
    observeHotReloadableExports({QVariant::fromValue(value)}, reader);
    return value;
}

// 对位 hotReloadHelpers.ts:32 `const classes = new Map<string, ISettableObservable<unknown>>()`：
// 见文件头第 2 条，按 T 各一张表。
template <typename T> std::map<QString, std::shared_ptr<ISettableObservable<T>>> &classes()
{
    static std::map<QString, std::shared_ptr<ISettableObservable<T>>> table;
    return table;
}

// 对位 hotReloadHelpers.ts:34 `createHotClass<T>(clazz: T): IObservable<T>`。
template <typename T> std::shared_ptr<IObservable<T>> createHotClass(const T &clazz, const QString &id)
{
    if (!isHotReloadEnabled())
    {
        return constObservable(clazz);
    }

    auto existing = classes<T>().find(id);
    if (existing == classes<T>().end())
    {
        const std::shared_ptr<ISettableObservable<T>> created = observableValue(id, clazz);
        classes<T>()[id] = created;
        return created;
    }

    // 对位基准 `setTimeout(() => existing.set(clazz, undefined), 0)`
    const std::shared_ptr<ISettableObservable<T>> settable = existing->second;
    QTimer::singleShot(0, [settable, clazz]() { settable->set(clazz, nullptr, std::monostate{}); });

    return settable;
}

} // namespace nextpilot::plotscope::base

#pragma once

// 对位 VSCode `src/vs/base/common/hotReload.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `enableHotReload`（:9）、`isHotReloadEnabled`（:13）、`registerHotReloadHandler`（:16）
// 与三个公开类型 `HotReloadHandler` / `AcceptNewExportsHandler` / `IHotReloadConfig`（:31-33）。
//
// 语言映射：
//   - `Record<string, unknown>` → `std::map<QString, QVariant>`（JS 的未知值在 C++ 只有 QVariant 一种载体）。
//   - 函数值 → `std::function`；`AcceptNewExportsHandler | undefined` → `std::optional<AcceptNewExportsHandler>`。
//   - handler 的匿名对象参数 `{ oldExports, newSrc, config }` 在基准没有具名类型可对位，
//     拆成三个形参承载，避免自造结构体名。
//   - `config.mode?: 'patch-prototype'` → `std::optional<QString>`。
//   - `registerHotReloadHandler` 的 `{ dispose() { } }` 字面量 → lifecycle.h 的 `toDisposable`。
//   - 模块私有的 `hotReloadHandlers`（Set）与 `registerGlobalHotReloadHandler`（:46）、
//     以及 `globalThis.$hotReload_applyNewExports` 注入点（:47-75）：C++ 没有 globalThis 与原型链，
//     落成匿名命名空间内的进程级 handler 表（id → handler，等价 Set 的加入/删除），加载器直接驱动该表。
//   - 文件末尾 `if (isHotReloadEnabled()) { ... }`（:79-115）依赖 JS 原型补丁与
//     `Object.getOwnPropertyDescriptor` / `Object.defineProperty`：C++ 无原型链与运行期属性描述符，
//     该整段无运行期对应，不承载（生产构建下本就不执行）。

#include "base/common/lifecycle.h"

#include <QString>
#include <QVariant>

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>

namespace nextpilot::plotscope::base {

// 对位 hotReload.ts:76 HotReloadConfig（模块私有 interface）。
struct HotReloadConfig
{
    std::optional<QString> mode; // 对位 `mode?: 'patch-prototype'`
};

// 对位 hotReload.ts:33 `IHotReloadConfig = HotReloadConfig`。
using IHotReloadConfig = HotReloadConfig;

// 对位 hotReload.ts:36 AcceptNewExportsHandler。
using AcceptNewExportsHandler = std::function<bool(const std::map<QString, QVariant> &)>;

// 对位 hotReload.ts:84 AcceptNewExportsFn（模块私有 type，语义与 AcceptNewExportsHandler 相同）。
using AcceptNewExportsFn = AcceptNewExportsHandler;

// 对位 hotReload.ts:35 HotReloadHandler：
// 拿到旧导出后返回一个“应用新导出”的函数；返回 undefined 表示本 handler 处理不了该模块。
using HotReloadHandler = std::function<std::optional<AcceptNewExportsHandler>(
    const std::map<QString, QVariant> &oldExports, const QString &newSrc, const IHotReloadConfig &config)>;

namespace {

// 对位 hotReload.ts:4 `_isHotReloadEnabled`：模块级开关。
bool &_isHotReloadEnabled()
{
    static bool enabled = false;
    return enabled;
}

// 对位 hotReload.ts:74 `hotReloadHandlers`：进程级 handler 集合。
// 基准是 Set，删除按 handler 引用；C++ 的 std::function 不能可靠判等，故用自增 id 键控（加入/删除语义等价）。
std::size_t &hotReloadHandlerIdSeq()
{
    static std::size_t seq = 0;
    return seq;
}

// 对位 hotReload.ts:39 registerGlobalHotReloadHandler()：取得/建立进程级 handler 集合。
// 基准把 `$hotReload_applyNewExports` 挂到 globalThis 供加载器调用；C++ 无 globalThis，集合本身就是入口。
std::map<std::size_t, HotReloadHandler> &hotReloadHandlers()
{
    static std::map<std::size_t, HotReloadHandler> handlers;
    return handlers;
}

} // namespace

// 对位 hotReload.ts:9 enableHotReload()。
inline void enableHotReload() { _isHotReloadEnabled() = true; }

// 对位 hotReload.ts:13 isHotReloadEnabled()。
inline bool isHotReloadEnabled() { return _isHotReloadEnabled(); }

// 对位 hotReload.ts:16 registerHotReloadHandler(handler)：热重载未启用时不登记，返回空 disposable。
inline std::unique_ptr<IDisposable> registerHotReloadHandler(HotReloadHandler handler)
{
    if (!isHotReloadEnabled())
    {
        return toDisposable([]() {});
    }
    const std::size_t id = ++hotReloadHandlerIdSeq();
    hotReloadHandlers()[id] = std::move(handler);
    return toDisposable([id]() { hotReloadHandlers().erase(id); });
}

} // namespace nextpilot::plotscope::base

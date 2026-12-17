#pragma once

// 对位 VSCode `src/vs/base/parts/sandbox/common/sandboxTypes.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `ISandboxConfiguration`（sandboxTypes.ts:21）。
//
// 语言映射：
//   - `number` → `int`；`string | undefined` → `std::optional<QString>`；`x?: T` → `std::optional<T>`。
//   - `IProcessEnvironment` 取 `base/common/platform.h:28` 的别名（`std::map<QString, QString>`）。
//   - `IProductConfiguration` 取 `base/common/product.h:99` 的同名契约。
//   - `nls: { messages: string[]; language: string | undefined }` 是内联匿名对象字面量，
//     C++ 无结构类型，按仓内既有约定用 `std::tuple` 按声明顺序承载（first=messages，second=language）。

#include "base/common/platform.h"
#include "base/common/product.h"

#include <QString>

#include <optional>
#include <tuple>
#include <vector>

namespace nextpilot::plotscope::sandbox {

// 对位 sandboxTypes.ts:21 ISandboxConfiguration：沙箱渲染进程所需的最小公共配置面。
struct ISandboxConfiguration
{
    // sandboxTypes.ts:26 windowId
    int windowId = 0;
    // sandboxTypes.ts:35 appRoot
    QString appRoot;
    // sandboxTypes.ts:40 userEnv
    foundation::platform::IProcessEnvironment userEnv;
    // sandboxTypes.ts:45 product
    base::IProductConfiguration product;
    // sandboxTypes.ts:50 zoomLevel?
    std::optional<int> zoomLevel;
    // sandboxTypes.ts:55 codeCachePath?
    std::optional<QString> codeCachePath;
    // sandboxTypes.ts:60-72 nls
    std::tuple<std::vector<QString>, std::optional<QString>> nls;
    // sandboxTypes.ts:77 cssModules?
    std::optional<std::vector<QString>> cssModules;
};

} // namespace nextpilot::plotscope::sandbox

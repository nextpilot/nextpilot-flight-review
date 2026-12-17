// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/native/nativeEditContextRegistry.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_native_nativeEditContextRegistry {

class NativeEditContextRegistryImpl;

// 对位 controller/editContext/native/nativeEditContextRegistry.ts :9 class NativeEditContextRegistryImpl
class NativeEditContextRegistryImpl
{
public:
    std::any nativeEditContextMapping;
    std::function<void()> dispose;
};

// 对位 controller/editContext/native/nativeEditContextRegistry.ts :27 const NativeEditContextRegistry
inline const std::any NativeEditContextRegistry{};

} // namespace nextpilot::plotscope::editor::controller_editContext_native_nativeEditContextRegistry

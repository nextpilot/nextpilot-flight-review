// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/modesRegistry.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::modesRegistry {

class EditorModesRegistry;

// 对位 modesRegistry.ts :15 const Extensions
inline const struct
{ // const 对象 Extensions
    std::any ModesRegistry;
} Extensions{};

// 对位 modesRegistry.ts :19 class EditorModesRegistry
class EditorModesRegistry
{
public:
    std::vector<std::any> languages;
    std::any onDidChangeLanguages;
    std::function<void()> dispose;
};

// 对位 modesRegistry.ts :51 const ModesRegistry
inline const std::any ModesRegistry{};

// 对位 modesRegistry.ts :54 const PLAINTEXT_LANGUAGE_ID
inline const std::any PLAINTEXT_LANGUAGE_ID{};

// 对位 modesRegistry.ts :55 const PLAINTEXT_EXTENSION
inline const std::any PLAINTEXT_EXTENSION{};

} // namespace nextpilot::plotscope::editor::modesRegistry

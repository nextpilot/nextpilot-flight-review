// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/textArea/textAreaEditContextRegistry.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContextRegistry {

class TextAreaEditContextRegistryImpl;

// 对位 controller/editContext/textArea/textAreaEditContextRegistry.ts :9 class TextAreaEditContextRegistryImpl
class TextAreaEditContextRegistryImpl
{
public:
    std::any textAreaEditContextMapping;
    std::function<void()> dispose;
};

// 对位 controller/editContext/textArea/textAreaEditContextRegistry.ts :27 const TextAreaEditContextRegistry
inline const std::any TextAreaEditContextRegistry{};

} // namespace nextpilot::plotscope::editor::controller_editContext_textArea_textAreaEditContextRegistry

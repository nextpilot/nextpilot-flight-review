// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/screenReaderUtils.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_screenReaderUtils {

struct IPagedScreenReaderStrategy;
struct ISimpleScreenReaderContentState;
class SimplePagedScreenReaderStrategy;

// 对位 controller/editContext/screenReaderUtils.ts :16 interface IPagedScreenReaderStrategy
struct IPagedScreenReaderStrategy
{
};

// 对位 controller/editContext/screenReaderUtils.ts :20 interface ISimpleScreenReaderContentState
struct ISimpleScreenReaderContentState
{
    QString value;
    double selectionStart;
    double selectionEnd;
    std::any selection;
    std::any startPositionWithinEditor;
    double newlineCountBeforeSelection;
};

// 对位 controller/editContext/screenReaderUtils.ts :39 class SimplePagedScreenReaderStrategy
class SimplePagedScreenReaderStrategy
{
public:
    std::any value;
    std::any selection;
    std::any startPositionWithinEditor;
    std::any newlineCountBeforeSelection;
};

// 对位 controller/editContext/screenReaderUtils.ts :116 function ariaLabelForScreenReaderContent
inline std::any ariaLabelForScreenReaderContent() { return {}; }

// 对位 controller/editContext/screenReaderUtils.ts :138 function newlinecount
inline std::any newlinecount() { return {}; }

} // namespace nextpilot::plotscope::editor::controller_editContext_screenReaderUtils

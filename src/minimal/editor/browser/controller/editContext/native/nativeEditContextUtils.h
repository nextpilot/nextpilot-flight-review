// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/native/nativeEditContextUtils.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_native_nativeEditContextUtils {

struct ITypeData;
class FocusTracker;

// 对位 controller/editContext/native/nativeEditContextUtils.ts :10 interface ITypeData
struct ITypeData
{
    QString text;
    double replacePrevCharCnt;
    double replaceNextCharCnt;
    double positionDelta;
};

// 对位 controller/editContext/native/nativeEditContextUtils.ts :17 class FocusTracker
class FocusTracker
{
public:
    std::any isFocused;
    std::any isPaused;
    std::any domNode;
    std::function<void()> onFocusChange;
};

// 对位 controller/editContext/native/nativeEditContextUtils.ts :80 function editContextAddDisposableListener
inline std::any editContextAddDisposableListener() { return {}; }

} // namespace nextpilot::plotscope::editor::controller_editContext_native_nativeEditContextUtils

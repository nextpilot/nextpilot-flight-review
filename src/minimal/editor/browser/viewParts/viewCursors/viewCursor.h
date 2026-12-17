// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/viewCursors/viewCursor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_viewCursors_viewCursor {

// 对位 viewParts/viewCursors/viewCursor.ts :38 enum CursorPlurality
enum class CursorPlurality
{
    Single = 0,
    MultiPrimary = 1,
    MultiSecondary = 2,
};

struct IViewCursorRenderData;
class ViewCursorRenderData;
class ViewCursor;

// 对位 viewParts/viewCursors/viewCursor.ts :18 interface IViewCursorRenderData
struct IViewCursorRenderData
{
    std::any domNode;
    std::any position;
    double contentLeft;
    double width;
    double height;
};

// 对位 viewParts/viewCursors/viewCursor.ts :26 class ViewCursorRenderData
class ViewCursorRenderData
{
public:
    std::any top;
    std::any left;
    std::any paddingLeft;
    std::any width;
    std::any height;
    std::any textContent;
    QString textContentClassName;
};

// 对位 viewParts/viewCursors/viewCursor.ts :44 class ViewCursor
class ViewCursor
{
public:
    std::any context;
    std::any domNode;
    std::any cursorStyle;
    double lineCursorWidth;
    double lineCursorHeight;
    double typicalHalfwidthCharacterWidth;
    bool isVisible;
    std::any position;
    QString pluralityClass;
    QString lastRenderedContent;
    std::any renderData;
    std::any contentLeft;
    std::any height;
    std::any width;
};

} // namespace nextpilot::plotscope::editor::viewParts_viewCursors_viewCursor

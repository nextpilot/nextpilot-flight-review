// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/mouseTarget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_mouseTarget {

// 对位 controller/mouseTarget.ts :27 const enum HitTestResultType
enum class HitTestResultType
{
    Unknown = 0,
    Content = 1,
};

class UnknownHitTestResult;
class ContentHitTestResult;
class PointerHandlerLastRenderData;
class MouseTarget;
class ElementPath;
class HitTestContext;
class BareHitTestRequest;
class HitTestRequest;
struct ResolvedHitTestRequest;
class MouseTargetFactory;
class CharWidthReader;

// 对位 controller/mouseTarget.ts :32 class UnknownHitTestResult
class UnknownHitTestResult
{
public:
    std::any hitTarget;
};

// 对位 controller/mouseTarget.ts :39 class ContentHitTestResult
class ContentHitTestResult
{
public:
    std::any position;
    std::any spanNode;
    std::any injectedText;
};

// 对位 controller/mouseTarget.ts :63 class PointerHandlerLastRenderData
class PointerHandlerLastRenderData
{
public:
    std::any lastViewCursorsRenderData;
    std::any lastTextareaPosition;
};

// 对位 controller/mouseTarget.ts :70 class MouseTarget
class MouseTarget
{
public:
    // 行为由对位基准承载
};

// 对位 controller/mouseTarget.ts :157 class ElementPath
class ElementPath
{
public:
    // 行为由对位基准承载
};

// 对位 controller/mouseTarget.ts :237 class HitTestContext
class HitTestContext
{
public:
    std::any viewModel;
    std::any layoutInfo;
    std::any viewDomNode;
    std::any viewLinesGpu;
    double lineHeight;
    bool stickyTabStops;
    double typicalHalfwidthCharacterWidth;
    std::any lastRenderData;
    std::any context;
    std::any viewHelper;
    std::any viewZoneId;
    std::any afterLineNumber;
    std::any positionBefore;
    std::any positionAfter;
    std::any position;
    std::any range;
    std::any isAfterLines;
    std::any editorPos;
    std::any pos;
    std::any relativePos;
    double mouseVerticalOffset;
    bool isInMarginArea;
    bool isInContentArea;
    double mouseContentHorizontalOffset;
    double mouseColumn;
    std::any ctx;
    std::any eventTarget;
    bool useHitTestTarget;
    std::any targetPathCacheElement;
    std::any targetPathCacheValue;
    std::any target;
    std::any horizontalDistanceToText;
    std::any glyphMarginLeft;
    std::any glyphMarginWidth;
    std::any lineNumbersWidth;
    std::any offsetX;
    std::any injectedText;
    std::any mightBeForeignElement;
    std::any cache;
    std::any canvas;
};

// 对位 controller/mouseTarget.ts :392 class BareHitTestRequest
class BareHitTestRequest
{
public:
    std::any editorPos;
    std::any pos;
    std::any relativePos;
    double mouseVerticalOffset;
    bool isInMarginArea;
    bool isInContentArea;
    double mouseContentHorizontalOffset;
    double mouseColumn;
};

// 对位 controller/mouseTarget.ts :417 class HitTestRequest
class HitTestRequest
{
public:
    std::any ctx;
    std::any eventTarget;
    bool useHitTestTarget;
    std::any targetPathCacheElement;
    std::any targetPathCacheValue;
    std::any target;
    std::any isAfterLines;
    std::any horizontalDistanceToText;
    std::any context;
    std::any viewHelper;
    std::any glyphMarginLeft;
    std::any glyphMarginWidth;
    std::any lineNumbersWidth;
    std::any offsetX;
    std::any injectedText;
    std::any mightBeForeignElement;
    std::any cache;
    std::any canvas;
};

// 对位 controller/mouseTarget.ts :504 interface ResolvedHitTestRequest
struct ResolvedHitTestRequest
{
    std::any target;
};

// 对位 controller/mouseTarget.ts :517 class MouseTargetFactory
class MouseTargetFactory
{
public:
    std::any context;
    std::any viewHelper;
    std::any isAfterLines;
    std::any glyphMarginLeft;
    std::any glyphMarginWidth;
    std::any lineNumbersWidth;
    std::any offsetX;
    std::any injectedText;
    std::any mightBeForeignElement;
    std::any cache;
    std::any canvas;
};

// 对位 controller/mouseTarget.ts :1192 class CharWidthReader
class CharWidthReader
{
public:
    std::any cache;
    std::any canvas;
};

} // namespace nextpilot::plotscope::editor::controller_mouseTarget

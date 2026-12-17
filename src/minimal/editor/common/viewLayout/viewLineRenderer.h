// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewLayout/viewLineRenderer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewLayout_viewLineRenderer {

// 对位 viewLayout/viewLineRenderer.ts :17 const enum RenderWhitespace
enum class RenderWhitespace
{
    None = 0,
    Boundary = 1,
    Selection = 2,
    Trailing = 3,
    All = 4,
};

// 对位 viewLayout/viewLineRenderer.ts :211 const enum CharacterMappingConstants
enum class CharacterMappingConstants
{
    CHAR_INDEX_OFFSET = 0,
    PART_INDEX_OFFSET = 16,
};

// 对位 viewLayout/viewLineRenderer.ts :364 const enum ForeignElementType
enum class ForeignElementType
{
    None = 0,
    Before = 1,
    After = 2,
};

// 对位 viewLayout/viewLineRenderer.ts :614 const enum Constants
enum class Constants
{
    LongToken = 50,
};

struct IRenderLineInputOptions;
class RenderLineInput;
class DomPosition;
class CharacterMapping;
class RenderLineOutput;
class RenderLineOutput2;
class ResolvedRenderLineInput;

// 对位 viewLayout/viewLineRenderer.ts :25 interface IRenderLineInputOptions
struct IRenderLineInputOptions
{
    bool useMonospaceOptimizations;
    bool canUseHalfwidthRightwardsArrow;
    QString lineContent;
    bool continuesWithWrappedLine;
    bool isBasicASCII;
    bool containsRTL;
    double fauxIndentLength;
    std::any lineTokens;
    std::vector<std::any> lineDecorations;
    double tabSize;
    double startVisibleColumn;
    double spaceWidth;
    double middotWidth;
    double wsmiddotWidth;
    double stopRenderingLineAfter;
    QString renderWhitespace;
    bool renderControlCharacters;
    bool fontLigatures;
    std::any selectionsOnLine;
    std::any textDirection;
    double verticalScrollbarSize;
    bool renderNewLineWhenEmpty;
    bool useTwoCellFullwidthCharacters;
};

// 对位 viewLayout/viewLineRenderer.ts :51 class RenderLineInput
class RenderLineInput
{
public:
    bool useMonospaceOptimizations;
    bool canUseHalfwidthRightwardsArrow;
    QString lineContent;
    bool continuesWithWrappedLine;
    bool isBasicASCII;
    bool containsRTL;
    double fauxIndentLength;
    std::any lineTokens;
    std::vector<std::any> lineDecorations;
    double tabSize;
    double startVisibleColumn;
    double spaceWidth;
    double renderSpaceWidth;
    double renderSpaceCharCode;
    double stopRenderingLineAfter;
    std::any renderWhitespace;
    bool renderControlCharacters;
    bool fontLigatures;
    std::any textDirection;
    double verticalScrollbarSize;
    std::any selectionsOnLine;
    bool renderNewLineWhenEmpty;
    bool useTwoCellFullwidthCharacters;
    std::any middotWidth;
    std::any wsmiddotWidth;
    std::any partIndex;
    double charIndex;
    double length;
    std::any data;
    std::any horizontalOffset;
    std::any renderLineOutputBrand;
    std::any characterMapping;
    std::any containsForeignElements;
    std::any html;
    std::any fontIsMonospace;
    std::any len;
    std::any isOverflowing;
    std::any overflowingCharCount;
    std::any parts;
};

// 对位 viewLayout/viewLineRenderer.ts :219 class DomPosition
class DomPosition
{
public:
    std::any partIndex;
    double charIndex;
};

// 对位 viewLayout/viewLineRenderer.ts :229 class CharacterMapping
class CharacterMapping
{
public:
    double length;
    std::any data;
    std::any horizontalOffset;
    std::any renderLineOutputBrand;
    std::any characterMapping;
    std::any containsForeignElements;
    std::any html;
    std::any fontIsMonospace;
    std::any canUseHalfwidthRightwardsArrow;
    std::any lineContent;
    std::any len;
    std::any isOverflowing;
    std::any overflowingCharCount;
    std::any parts;
    std::any fauxIndentLength;
    std::any tabSize;
    std::any startVisibleColumn;
    std::any spaceWidth;
    std::any renderSpaceCharCode;
    std::any renderWhitespace;
    std::any renderControlCharacters;
    bool useTwoCellFullwidthCharacters;
};

// 对位 viewLayout/viewLineRenderer.ts :370 class RenderLineOutput
class RenderLineOutput
{
public:
    std::any renderLineOutputBrand;
    std::any characterMapping;
    std::any containsForeignElements;
};

// 对位 viewLayout/viewLineRenderer.ts :382 function renderViewLine
inline std::any renderViewLine() { return {}; }

// 对位 viewLayout/viewLineRenderer.ts :436 class RenderLineOutput2
class RenderLineOutput2
{
public:
    std::any characterMapping;
    std::any html;
    std::any containsForeignElements;
};

// 对位 viewLayout/viewLineRenderer.ts :445 function renderViewLine2
inline std::any renderViewLine2() { return {}; }

// 对位 viewLayout/viewLineRenderer.ts :451 class ResolvedRenderLineInput
class ResolvedRenderLineInput
{
public:
    std::any fontIsMonospace;
    std::any canUseHalfwidthRightwardsArrow;
    std::any lineContent;
    std::any len;
    std::any isOverflowing;
    std::any overflowingCharCount;
    std::any parts;
    std::any containsForeignElements;
    std::any fauxIndentLength;
    std::any tabSize;
    std::any startVisibleColumn;
    std::any spaceWidth;
    std::any renderSpaceCharCode;
    std::any renderWhitespace;
    std::any renderControlCharacters;
    bool useTwoCellFullwidthCharacters;
};

} // namespace nextpilot::plotscope::editor::viewLayout_viewLineRenderer

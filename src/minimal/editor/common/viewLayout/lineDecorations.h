// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewLayout/lineDecorations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewLayout_lineDecorations {

class LineDecoration;
class DecorationSegment;
class Stack;
class LineDecorationsNormalizer;

// 对位 viewLayout/lineDecorations.ts :11 class LineDecoration
class LineDecoration
{
public:
    std::any lineDecorationBrand;
    std::any startColumn;
    std::any endColumn;
    std::any className;
    std::any type;
    double startOffset;
    double endOffset;
    double metadata;
    double count;
    std::vector<double> stopOffsets;
    std::vector<QString> classNames;
};

// 对位 viewLayout/lineDecorations.ts :123 class DecorationSegment
class DecorationSegment
{
public:
    double startOffset;
    double endOffset;
    QString className;
    double metadata;
};

// 对位 viewLayout/lineDecorations.ts :137 class Stack
class Stack
{
public:
    double count;
    std::vector<double> stopOffsets;
    std::vector<QString> classNames;
    std::vector<double> metadata;
};

// 对位 viewLayout/lineDecorations.ts :209 class LineDecorationsNormalizer
class LineDecorationsNormalizer
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::viewLayout_lineDecorations

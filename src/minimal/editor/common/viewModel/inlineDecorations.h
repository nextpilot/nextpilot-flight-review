// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModel/inlineDecorations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModel_inlineDecorations {

// 对位 viewModel/inlineDecorations.ts :12 const enum InlineDecorationType
enum class InlineDecorationType
{
    Regular = 0,
    Before = 1,
    After = 2,
    RegularAffectingLetterSpacing = 3,
    WidthOnly = 4,
};

class InlineDecoration;
struct IViewDecorationsCollection;
struct IInlineDecorationsComputer;
struct IInlineModelDecorationsComputerContext;
class InlineModelDecorationsComputer;
struct IInjectedTextInlineDecorationsComputerContext;
class InjectedTextInlineDecorationsComputer;

// 对位 viewModel/inlineDecorations.ts :27 class InlineDecoration
class InlineDecoration
{
public:
    std::any range;
    std::any inlineClassName;
    std::any type;
};

// 对位 viewModel/inlineDecorations.ts :38 interface IViewDecorationsCollection
struct IViewDecorationsCollection
{
    std::vector<std::any> decorations;
    std::vector<std::vector<std::any>> inlineDecorations;
    std::vector<bool> hasVariableFonts;
};

// 对位 viewModel/inlineDecorations.ts :53 interface IInlineDecorationsComputer
struct IInlineDecorationsComputer
{
};

// 对位 viewModel/inlineDecorations.ts :60 interface IInlineModelDecorationsComputerContext
struct IInlineModelDecorationsComputerContext
{
};

// 对位 viewModel/inlineDecorations.ts :67 class InlineModelDecorationsComputer
class InlineModelDecorationsComputer
{
public:
    std::any decorationsCache;
    std::any context;
    std::any model;
    std::any coordinatesConverter;
    std::any decorations;
    std::any inlineDecorations;
};

// 对位 viewModel/inlineDecorations.ts :194 interface IInjectedTextInlineDecorationsComputerContext
struct IInjectedTextInlineDecorationsComputerContext
{
};

// 对位 viewModel/inlineDecorations.ts :217 class InjectedTextInlineDecorationsComputer
class InjectedTextInlineDecorationsComputer
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::viewModel_inlineDecorations

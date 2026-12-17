// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/abstractSyntaxTokenBackend.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_abstractSyntaxTokenBackend {

class AttachedViews;
class AttachedViewState;
class AttachedViewImpl;
class AttachedViewHandler;
class AbstractSyntaxTokenBackend;

// 对位 tokens/abstractSyntaxTokenBackend.ts :24 class AttachedViews
class AttachedViews
{
public:
    std::any visibleLineRanges;
    std::any owner;
    std::any equalsFn;
};

// 对位 tokens/abstractSyntaxTokenBackend.ts :69 class AttachedViewState
class AttachedViewState
{
public:
    std::any visibleLineRanges;
    std::any stabilized;
};

// 对位 tokens/abstractSyntaxTokenBackend.ts :89 class AttachedViewImpl
class AttachedViewImpl
{
public:
    std::any state;
    std::function<void()> handleStateChange;
};

// 对位 tokens/abstractSyntaxTokenBackend.ts :108 class AttachedViewHandler
class AttachedViewHandler
{
public:
    std::vector<std::any> computedLineRanges;
    std::vector<std::any> lineRanges;
};

// 对位 tokens/abstractSyntaxTokenBackend.ts :138 class AbstractSyntaxTokenBackend
class AbstractSyntaxTokenBackend
{
public:
    std::any onDidChangeTokens;
    std::any onDidChangeFontTokens;
    std::any languageIdCodec;
    std::any textModel;
};

} // namespace nextpilot::plotscope::editor::tokens_abstractSyntaxTokenBackend

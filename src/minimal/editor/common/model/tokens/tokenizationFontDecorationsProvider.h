// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/tokenizationFontDecorationsProvider.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_tokenizationFontDecorationsProvider {

struct IFontTokenAnnotation;
class TokenizationFontDecorationProvider;

// 对位 tokens/tokenizationFontDecorationsProvider.ts :19 interface IFontTokenAnnotation
struct IFontTokenAnnotation
{
    QString decorationId;
    std::any fontToken;
};

// 对位 tokens/tokenizationFontDecorationsProvider.ts :24 class TokenizationFontDecorationProvider
class TokenizationFontDecorationProvider
{
public:
    std::any fontAnnotatedString;
    std::any textModel;
    std::any tokenizationTextModelPart;
    std::any range;
    std::any annotation;
    std::any fontToken;
    std::any id;
    std::any options;
    std::any description;
    std::any inlineClassName;
    std::any lineHeight;
    std::any ownerId;
};

} // namespace nextpilot::plotscope::editor::tokens_tokenizationFontDecorationsProvider

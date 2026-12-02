#pragma once

#include <QString>

namespace nextpilot::plotscope::theme {

// 语法高亮的 token 样式表：scope -> 取色 token 名 + 字形。
// 对位 VSCode `TokenTheme`（`vs/editor/common/languages/supports/tokenization.ts`）：
// VSCode 的 TokenTheme 由 ColorMap 构造、对外只给 colorId 与 metadata；
// 本类给出 token 名与字形，实色由调用方经 IThemeService 解析，本类不持有颜色。
class TokenTheme
{
public:
    enum class Scope
    {
        Comment,
        String,
        Preprocessor,
        Keyword,
        Number,
        Heading,
        Emphasis,
        Section,
    };

    static QString token(Scope scope);
    static bool bold(Scope scope);
    static bool italic(Scope scope);
};

} // namespace nextpilot::plotscope::theme

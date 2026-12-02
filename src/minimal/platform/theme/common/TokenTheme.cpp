#include "platform/theme/common/TokenTheme.h"

namespace nextpilot::plotscope::theme {

QString TokenTheme::token(Scope scope)
{
    switch (scope)
    {
        case Scope::Comment: return QStringLiteral("comment");
        case Scope::String: return QStringLiteral("string");
        case Scope::Preprocessor: return QStringLiteral("preprocessor");
        case Scope::Keyword: return QStringLiteral("keyword");
        case Scope::Number: return QStringLiteral("number");
        case Scope::Heading: return QStringLiteral("heading");
        case Scope::Emphasis: return QStringLiteral("emphasis");
        case Scope::Section: return QStringLiteral("section");
    }
    return QString();
}

bool TokenTheme::bold(Scope scope) { return scope == Scope::Heading; }

bool TokenTheme::italic(Scope scope) { return scope == Scope::Emphasis; }

} // namespace nextpilot::plotscope::theme

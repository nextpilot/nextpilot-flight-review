// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/abstractCodeEditorService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::services_abstractCodeEditorService {

// 对位 services/abstractCodeEditorService.ts :861 const enum ModelDecorationCSSRuleType
enum class ModelDecorationCSSRuleType
{
    ClassName = 0,
    InlineClassName = 1,
    GlyphMarginClassName = 2,
    BeforeContentClassName = 3,
    AfterContentClassName = 4,
    BeforeInjectedTextClassName = 5,
    AfterInjectedTextClassName = 6,
};

class AbstractCodeEditorService;
class ModelTransientSettingWatcher;
class RefCountedStyleSheet;
class GlobalStyleSheet;
struct IModelDecorationOptionsProvider;
class DecorationSubTypeOptionsProvider;
struct ProviderArguments;
class DecorationTypeOptionsProvider;
class DecorationCSSRules;
class CSSNameHelper;

// 对位 services/abstractCodeEditorService.ts :22 class AbstractCodeEditorService
class AbstractCodeEditorService
{
public:
    std::any onCodeEditorAdd;
    std::any onCodeEditorRemove;
    std::any onDiffEditorAdd;
    std::any onDiffEditorRemove;
    std::any onDidChangeTransientModelProperty;
    std::any onDecorationTypeRegistered;
    std::any codeEditors;
    std::any diffEditors;
    std::any globalStyleSheet;
    std::any styleSheet;
    std::any key;
    std::any parentTypeKey;
    std::any options;
    std::function<void()> dispose;
    QString uri;
    std::any values;
    std::any parent;
    QString editorId;
    double refCount;
    std::any beforeContentRules;
    std::any afterContentRules;
    QString description;
    std::any className;
    std::any inlineClassName;
    std::any inlineClassNameAffectsLetterSpacing;
    std::any beforeContentClassName;
    std::any afterContentClassName;
    std::any glyphMarginClassName;
    bool isWholeLine;
    std::any lineHeight;
    std::any fontSize;
    std::any fontFamily;
    std::any fontWeight;
    std::any fontStyle;
    std::any overviewRuler;
    std::any stickiness;
    std::any beforeInjectedText;
    std::any afterInjectedText;
    std::any content;
    std::any color;
    std::any darkColor;
    std::any position;
    std::any before;
    std::any after;
    std::any opacity;
    std::any backgroundColor;
    std::any outline;
    std::any outlineColor;
    std::any outlineStyle;
    std::any outlineWidth;
    std::any border;
    std::any borderColor;
    std::any borderRadius;
    std::any borderSpacing;
    std::any borderStyle;
    std::any borderWidth;
    std::any textDecoration;
    std::any cursor;
    std::any letterSpacing;
    std::any gutterIconPath;
    std::any gutterIconSize;
    std::any contentText;
    std::any contentIconPath;
    std::any margin;
    std::any padding;
    std::any width;
    std::any height;
    std::any verticalAlign;
    std::any theme;
    QString unThemedSelector;
    bool hasContent;
    bool hasLetterSpacing;
    std::any ruleType;
    std::any themeListener;
    std::any providerArgs;
    bool usesThemeColors;
};

// 对位 services/abstractCodeEditorService.ts :298 class ModelTransientSettingWatcher
class ModelTransientSettingWatcher
{
public:
    QString uri;
    std::any values;
};

// 对位 services/abstractCodeEditorService.ts :323 class RefCountedStyleSheet
class RefCountedStyleSheet
{
public:
    std::any parent;
    QString editorId;
    std::any styleSheet;
    double refCount;
};

// 对位 services/abstractCodeEditorService.ts :362 class GlobalStyleSheet
class GlobalStyleSheet
{
public:
    std::any styleSheet;
};

// 对位 services/abstractCodeEditorService.ts :388 interface IModelDecorationOptionsProvider
struct IModelDecorationOptionsProvider
{
    double refCount;
};

// 对位 services/abstractCodeEditorService.ts :394 class DecorationSubTypeOptionsProvider
class DecorationSubTypeOptionsProvider
{
public:
    std::any styleSheet;
    double refCount;
    QString parentTypeKey;
    std::any beforeContentRules;
    std::any afterContentRules;
};

// 对位 services/abstractCodeEditorService.ts :441 interface ProviderArguments
struct ProviderArguments
{
    std::any styleSheet;
    QString key;
    std::optional<QString> parentTypeKey;
    std::any options;
};

// 对位 services/abstractCodeEditorService.ts :449 class DecorationTypeOptionsProvider
class DecorationTypeOptionsProvider
{
public:
    std::any styleSheet;
    double refCount;
    QString description;
    std::any className;
    std::any inlineClassName;
    std::any inlineClassNameAffectsLetterSpacing;
    std::any beforeContentClassName;
    std::any afterContentClassName;
    std::any glyphMarginClassName;
    bool isWholeLine;
    std::any lineHeight;
    std::any fontSize;
    std::any fontFamily;
    std::any fontWeight;
    std::any fontStyle;
    std::any overviewRuler;
    std::any stickiness;
    std::any beforeInjectedText;
    std::any afterInjectedText;
    std::any content;
    std::any color;
    std::any darkColor;
    std::any position;
    std::any before;
    std::any after;
};

// 对位 services/abstractCodeEditorService.ts :585 const _CSS_MAP
inline const struct
{ // const 对象 _CSS_MAP
} _CSS_MAP{};

// 对位 services/abstractCodeEditorService.ts :624 class DecorationCSSRules
class DecorationCSSRules
{
public:
    std::any theme;
    QString className;
    QString unThemedSelector;
    bool hasContent;
    bool hasLetterSpacing;
    std::any ruleType;
    std::any themeListener;
    std::any providerArgs;
    bool usesThemeColors;
};

// 对位 services/abstractCodeEditorService.ts :871 class CSSNameHelper
class CSSNameHelper
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::services_abstractCodeEditorService

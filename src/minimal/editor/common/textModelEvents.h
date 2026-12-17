// 本文件对位 VSCode 1.148.0 src/vs/editor/common/textModelEvents.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelEvents {

// 对位 textModelEvents.ts :221 const enum RawContentChangedType
enum class RawContentChangedType
{
    Flush = 1,
    LineChanged = 2,
    LinesDeleted = 3,
    LinesInserted = 4,
    EOLChanged = 5,
};

struct IModelLanguageChangedEvent;
struct IModelLanguageConfigurationChangedEvent;
struct IModelContentChangedEvent;
struct ISerializedModelContentChangedEvent;
struct IModelDecorationsChangedEvent;
struct IModelTokensChangedEvent;
struct IFontTokenOption;
struct IModelFontTokensChangedEvent;
struct IModelOptionsChangedEvent;
class ModelRawFlush;
struct FixedWidthInjectedTextRange;
class LineInjectedText;
class ModelRawLineChanged;
class ModelLineHeightChanged;
class ModelFontChanged;
class ModelRawLinesDeleted;
class ModelRawLinesInserted;
class ModelRawEOLChanged;
class ModelRawContentChangedEvent;
class ModelInjectedTextChangedEvent;
class ModelLineHeightChangedEvent;
class ModelFontChangedEvent;
class InternalModelContentChangeEvent;

// 对位 textModelEvents.ts :17 interface IModelLanguageChangedEvent
struct IModelLanguageChangedEvent
{
    QString oldLanguage;
    QString newLanguage;
    QString source;
};

// 对位 textModelEvents.ts :36 interface IModelLanguageConfigurationChangedEvent
struct IModelLanguageConfigurationChangedEvent
{
    // 类型别名式/标记接口
};

// 对位 textModelEvents.ts :42 interface IModelContentChangedEvent
struct IModelContentChangedEvent
{
    std::vector<std::any> changes;
    QString eol;
    double versionId;
    bool isUndoing;
    bool isRedoing;
    bool isFlush;
    bool isEolChange;
    std::vector<std::any> detailedReasons;
    std::vector<double> detailedReasonsChangeLengths;
};

// 对位 textModelEvents.ts :87 interface ISerializedModelContentChangedEvent
struct ISerializedModelContentChangedEvent
{
    std::vector<std::any> changes;
    QString eol;
    double versionId;
    bool isUndoing;
    bool isRedoing;
    bool isFlush;
    bool isEolChange;
    std::any detailedReason;
};

// 对位 textModelEvents.ts :129 interface IModelDecorationsChangedEvent
struct IModelDecorationsChangedEvent
{
    bool affectsMinimap;
    bool affectsOverviewRuler;
    bool affectsGlyphMargin;
    bool affectsLineNumber;
};

// 对位 textModelEvents.ts :140 interface IModelTokensChangedEvent
struct IModelTokensChangedEvent
{
    bool semanticTokensApplied;
    std::any ranges;
    double fromLineNumber;
    double toLineNumber;
};

// 对位 textModelEvents.ts :157 interface IFontTokenOption
struct IFontTokenOption
{
    std::optional<QString> fontFamily;
    std::optional<double> fontSizeMultiplier;
    std::optional<double> lineHeightMultiplier;
};

// 对位 textModelEvents.ts :176 interface IModelFontTokensChangedEvent
struct IModelFontTokensChangedEvent
{
    std::any changes;
};

// 对位 textModelEvents.ts :183 type FontTokensUpdate
using FontTokensUpdate = std::any;

// 对位 textModelEvents.ts :188 function serializeFontTokenOptions
inline std::any serializeFontTokenOptions() { return {}; }

// 对位 textModelEvents.ts :201 function deserializeFontTokenOptions
inline std::any deserializeFontTokenOptions() { return {}; }

// 对位 textModelEvents.ts :211 interface IModelOptionsChangedEvent
struct IModelOptionsChangedEvent
{
    bool tabSize;
    bool indentSize;
    bool insertSpaces;
    bool trimAutoWhitespace;
};

// 对位 textModelEvents.ts :233 class ModelRawFlush
class ModelRawFlush
{
public:
    // 行为由对位基准承载
};

// 对位 textModelEvents.ts :241 interface FixedWidthInjectedTextRange
struct FixedWidthInjectedTextRange
{
    double startOffset;
    double endOffset;
    double widthInEm;
};

// 对位 textModelEvents.ts :259 class LineInjectedText
class LineInjectedText
{
public:
    std::any ownerId;
    std::any lineNumber;
    std::any column;
    std::any options;
    double order;
};

// 对位 textModelEvents.ts :352 class ModelRawLineChanged
class ModelRawLineChanged
{
public:
    double lineNumber;
    double lineNumberPostEdit;
};

// 对位 textModelEvents.ts :374 class ModelLineHeightChanged
class ModelLineHeightChanged
{
public:
    double ownerId;
    QString decorationId;
    double lineNumber;
    std::any lineHeightMultiplier;
};

// 对位 textModelEvents.ts :404 class ModelFontChanged
class ModelFontChanged
{
public:
    double ownerId;
    double lineNumber;
};

// 对位 textModelEvents.ts :424 class ModelRawLinesDeleted
class ModelRawLinesDeleted
{
public:
    double fromLineNumber;
    double toLineNumber;
    double lastUntouchedLinePostEdit;
};

// 对位 textModelEvents.ts :450 class ModelRawLinesInserted
class ModelRawLinesInserted
{
public:
    double fromLineNumber;
    double fromLineNumberPostEdit;
    double count;
};

// 对位 textModelEvents.ts :488 class ModelRawEOLChanged
class ModelRawEOLChanged
{
public:
    // 行为由对位基准承载
};

// 对位 textModelEvents.ts :495 type ModelRawChange
using ModelRawChange = std::any;

// 对位 textModelEvents.ts :501 class ModelRawContentChangedEvent
class ModelRawContentChangedEvent
{
public:
    std::vector<std::any> changes;
    double versionId;
    bool isUndoing;
    bool isRedoing;
    std::any resultingSelection;
};

// 对位 textModelEvents.ts :550 class ModelInjectedTextChangedEvent
class ModelInjectedTextChangedEvent
{
public:
    std::vector<std::any> changes;
};

// 对位 textModelEvents.ts :563 class ModelLineHeightChangedEvent
class ModelLineHeightChangedEvent
{
public:
    std::vector<std::any> changes;
};

// 对位 textModelEvents.ts :594 class ModelFontChangedEvent
class ModelFontChangedEvent
{
public:
    std::vector<std::any> changes;
};

// 对位 textModelEvents.ts :606 class InternalModelContentChangeEvent
class InternalModelContentChangeEvent
{
public:
    std::any rawContentChangedEvent;
    std::any contentChangedEvent;
    std::any changes;
    std::any eol;
    std::any isEolChange;
    std::any versionId;
    std::any isUndoing;
    std::any isRedoing;
    std::any isFlush;
    std::any detailedReasons;
    std::any detailedReasonsChangeLengths;
};

} // namespace nextpilot::plotscope::editor::textModelEvents

#pragma once

// 对位 VSCode editor/common/model.ts：ITextModel / ITextSnapshot 契约。
// C++ 承载：纯接口。行号基准 1-based（对位基准 getLineContent(lineNumber:number)）。
// 本仓 dataset 通道经 ChannelTextModel 实现此接口：逻辑行=t,value；snapshot 为视口
// LOD 投影（x,min,max）。minimal 侧只认文本行语义，不认识 dataset——保持零业务壳纯净。
// 方法名逐字对齐基准。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/core/wordHelper.h"

#include <QList>
#include <QString>

#include <algorithm>
#include <utility>
#include <memory>

namespace nextpilot::plotscope::editor {

// 前置声明：ITextModel 装饰查询的返回元素（定义在本文件下方）。
struct IModelDecoration;
// 前置声明：ITextModel 查找 API 的返回/参数类型（定义在本文件下方；对位 VSCode 查找走 model 面）。
class FindMatch;
class SearchData;

// ===== model.ts 文本/装饰枚举契约（const enum → enum class 一比一）=====

// 对位 model.ts :493 EndOfLineSequence。
enum class EndOfLineSequence
{
    LF = 0,  // :498
    CRLF = 1 // :502
};
// 对位 model.ts :479 DefaultEndOfLine。
enum class DefaultEndOfLine
{
    LF = 1,  // :484
    CRLF = 2 // :488
};
// 对位 model.ts :461 EndOfLinePreference。
enum class EndOfLinePreference
{
    TextDefined = 0, // :466
    LF = 1,          // :470
    CRLF = 2         // :474
};
// 对位 model.ts :686 TrackedRangeStickiness。
enum class TrackedRangeStickiness
{
    AlwaysGrowsWhenTypingAtEdges = 0, // :689
    NeverGrowsWhenTypingAtEdges = 1,  // :690
    GrowsOnlyWhenTypingBefore = 2,    // :691
    GrowsOnlyWhenTypingAfter = 3,     // :692
};
// 对位 model.ts :1466 PositionAffinity。
enum class PositionAffinity
{
    Left = 0,  // :1470
    Right = 1, // :1474
};
// 对位 model.ts :46 GlyphMarginLane。
enum class GlyphMarginLane
{
    Left = 1,   // :48
    Center = 2, // :49
    Right = 3,  // :50
};
// 对位 model.ts :374 InjectedTextCursorStops。
enum class InjectedTextCursorStops
{
    Both = 0,  // :376
    Right = 1, // :377
    Left = 2,  // :378
    None = 3,  // :379
};
// 对位 model.ts :79 MinimapPosition。
enum class MinimapPosition
{
    Inline = 1, // :81
    Gutter = 2, // :82
};
// 对位 model.ts :87 MinimapSectionHeaderStyle。
enum class MinimapSectionHeaderStyle
{
    Normal = 1,     // :89
    Underlined = 2, // :90
};
// 对位 model.ts :325 TextDirection。
enum class TextDirection
{
    LTR = 0, // :327
    RTL = 1, // :328
};
// 对位 model.ts :1512 ModelConstants。
enum class ModelConstants
{
    FIRST_LINE_DETECTION_LENGTH_LIMIT = 1000, // :1514
};
// 对位 model.ts :36 OverviewRulerLane。
enum class OverviewRulerLane
{
    Left = 1,   // :38
    Center = 2, // :39
    Right = 4,  // :40
    Full = 7,   // :41
};

// 对位基准 ITextSnapshot（model.ts:698）：内容快照，read() 返回文本。
class ITextSnapshot
{
public:
    virtual ~ITextSnapshot() = default;
    // 对位基准 read(): string | null。
    virtual QString read() const = 0;
};

// 对位基准 ITextModel（model.ts 接口子集）。
// 事件用 foundation::Event<void>（C++ 零参数特化）；onDidChangeContent 对位基准
// ITextModel.onDidChangeContent（model.ts:1329），此处简化为 void（无变更事件载荷）。
class ITextModel
{
public:
    virtual ~ITextModel() = default;

    // 对位基准 readonly uri: URI。
    virtual const foundation::URI &uri() const = 0;

    // 对位基准 getVersionId(): number。数据代际版本号。
    virtual int getVersionId() const = 0;

    // 对位基准 getValue(eol?, preserveBOM?): string。C++ 省略 eol/BOM 参数。
    virtual QString getValue() const = 0;

    // 对位基准 ITextModel.getEncoding(): string | undefined（model.ts，editorStatus 的
    // encoding 状态栏项数据源）。默认 UTF-8：本仓多数实现（ChannelTextModel/SyntheticTextModel）
    // 不携带编码元数据，按基准"未指定"的兜底显示；编辑器实现（ScintillaEditorWidget）覆写为真实编码。
    virtual QString getEncoding() const { return QStringLiteral("UTF-8"); }

    // 对位基准 ITextModel.getEOL(): string（model.ts，editorStatus 的 EOL 状态栏项数据源）。
    // 返回 "\r\n" 或 "\n"；默认 "\n"（本仓文本行以 \n 归一）。
    virtual QString getEOL() const { return QStringLiteral("\n"); }

    // 对位基准 ITextModel.getOptions().tabSize + insertSpaces（model.ts，editorStatus 的
    // indentation 项数据源）。本仓简化为一对取值，默认 4 空格。
    virtual int tabSize() const { return 4; }
    virtual bool insertSpaces() const { return true; }

    // 对位基准 ITextModel.getLanguageId(): string（editorStatus 的 mode 项数据源）。
    // 默认空串（未标记语言）；SimpleTextEditorModel / SyntheticTextModel 覆写为真实值。
    virtual QString getLanguageId() const { return {}; }

    // 对位基准 createSnapshot(preserveBOM?): ITextSnapshot。
    virtual std::unique_ptr<ITextSnapshot> createSnapshot() const = 0;

    // 对位基准 getLineCount(): number。
    virtual int getLineCount() const = 0;

    // 对位基准 getLineContent(lineNumber): string（1-based）。
    virtual QString getLineContent(int lineNumber) const = 0;

    // 对位基准 isReadonly(): boolean（本仓只需 bool，不需要 IMarkdownString）。
    virtual bool isReadonly() const = 0;

    // 对位基准 onDidChangeContent: Event。
    virtual foundation::Event<void> onDidChangeContent() const = 0;

    // 对位基准 onWillDispose: Event<void>。
    virtual foundation::Event<void> onWillDispose() const = 0;

    // 对位基准 dispose(): void。
    virtual void dispose() = 0;

    // ---- 编辑区标准命令消费面（对位 model.ts 的撤销栈与区间取文）----
    // 默认实现给只读模型（ChannelTextModel / SyntheticTextModel）：它们没有撤销栈，
    // 文本不可变，undo/redo/pushStackElement 静默无操作；getLineMaxColumn 按行内容长度
    // 推出（基准 getLineMaxColumn = 行字符数 + 1），getValueInRange 按行拼。
    //   ITextModel.getLineMaxColumn(lineNumber)   → model.ts（列上限，1 基）
    //   ITextModel.pushStackElement()             → model.ts:1242
    //   ITextModel.undo()                         → model.ts:1307
    //   ITextModel.redo()                         → model.ts:1318
    //   ITextModel.getValueInRange(range)         → model.ts:836
    //   ITextModel.getFullModelRange()            → model.ts:967
    virtual int getLineMaxColumn(int lineNumber) const { return getLineContent(lineNumber).size() + 1; }
    virtual void pushStackElement() {}
    virtual void undo() {}
    virtual void redo() {}
    // 对位 textModel.ts:742 ITextModel.mightContainUnusualLineTerminators(): boolean。
    virtual bool mightContainUnusualLineTerminators() const { return false; }
    // 对位 textModel.ts:750 ITextModel.removeUnusualLineTerminators(selections)。
    // 删除全文的 Line Separator (U+2028) / Paragraph Separator (U+2029)；selections
    // 用于编辑后的选区保持（基准经 pushEditOperations 的 selections 参数承载）。
    virtual void removeUnusualLineTerminators(const QList<core::Selection> &selections) { Q_UNUSED(selections); }
    virtual core::Range getFullModelRange() const
    {
        const int lineCount = getLineCount();
        return core::Range(1, 1, lineCount, getLineMaxColumn(lineCount));
    }
    virtual QString getValueInRange(const core::Range &range) const
    {
        const core::Range r = range; // 构造已归一（start <= end）
        if (r.startLineNumber == r.endLineNumber)
            return getLineContent(r.startLineNumber).mid(r.startColumn - 1, r.endColumn - r.startColumn);
        QString value = getLineContent(r.startLineNumber).mid(r.startColumn - 1);
        for (int line = r.startLineNumber + 1; line < r.endLineNumber; ++line)
        {
            value += QLatin1Char('\n');
            value += getLineContent(line);
        }
        value += QLatin1Char('\n');
        value += getLineContent(r.endLineNumber).left(r.endColumn - 1);
        return value;
    }

    // ---- 位置↔偏移（对位基准 model.ts ITextModel.getOffsetAt/getPositionAt）----
    // 载体差异：基准由文本模型 O(1) 索引实现（getPositionAt 二分 piece tree）；
    // 本仓契约子集以默认实现按行遍历 O(n) 推导，接口名与语义对位基准。
    // 本仓文本行以 \n 归一（每行 EOL 计 1 字符），与 getEOL() 默认 "\n" 一致。
    //
    //   ITextModel.getOffsetAt(position)  → model.ts（1-based 行列 → 0-based 偏移）
    //   ITextModel.getPositionAt(offset)  → model.ts（0-based 偏移 → 1-based 行列）
    virtual int getOffsetAt(const core::Position &position) const
    {
        int offset = 0;
        for (int line = 1; line < position.lineNumber; ++line)
        {
            offset += getLineContent(line).size() + 1; // +1 为 EOL
        }
        offset += position.column - 1;
        return offset;
    }

    virtual core::Position getPositionAt(int offset) const
    {
        if (offset <= 0)
        {
            return core::Position{1, 1};
        }
        const int lineCount = getLineCount();
        int remaining = offset;
        for (int line = 1; line <= lineCount; ++line)
        {
            const int len = getLineContent(line).size();
            if (remaining <= len)
            {
                return core::Position{line, remaining + 1};
            }
            remaining -= len + 1; // +1 为 EOL
        }
        // 越过末尾：钳到末行末列（对位基准 getPositionAt 溢出行为）。
        return core::Position{lineCount, getLineMaxColumn(lineCount)};
    }

    // ---- 词查询（对位 model.ts:2108 ITextModel.getWordAtPosition）----
    // 逐字对位基准签名：返回 IWordAtPosition | null（本仓 std::optional）。基准由
    // tokenization 段实现（getWordAtText + getLineContent）；本仓默认实现以
    // core::getWordAtText(DEFAULT_WORD_REGEXP) + getLineContent 承载，词Definition 取
    // 基准默认（本仓 ITextModel 暂无独立 wordDefinition option 面，载体差异登记）。
    virtual std::optional<core::IWordAtPosition> getWordAtPosition(const core::Position &position) const
    {
        const QString lineContent = getLineContent(position.lineNumber);
        return core::getWordAtText(position.column, core::DEFAULT_WORD_REGEXP(), lineContent, 0);
    }

    // ---- 装饰查询（对位 model.ts ITextModel 装饰查询面，IL43YG）----
    // 三个成员逐字对位基准签名（model.ts:1153 / :1174 / :1188），参数顺序/可选性不变。
    // 载体差异：基准 ownerId?: number，本仓 IModelDecoration.ownerId 为 QString（装饰归属者标签），
    // 故用 const QString& 承载（空串 = 不过滤，对位 undefined）；filterOutValidation /
    // filterFontDecorations 按基准语义承载，本仓装饰表暂无 validation / font 分类，
    // 故默认实现不剔除任何项（按「无该类装饰」处理），头注登记。查询只读：不改表、不重绘。
    virtual QList<IModelDecoration> getLinesDecorations(int startLineNumber, int endLineNumber,
                                                        const QString &ownerId = {}, bool filterOutValidation = false,
                                                        bool filterFontDecorations = false) const
    {
        Q_UNUSED(startLineNumber);
        Q_UNUSED(endLineNumber);
        Q_UNUSED(ownerId);
        Q_UNUSED(filterOutValidation);
        Q_UNUSED(filterFontDecorations);
        return {};
    }
    virtual QList<IModelDecoration> getAllDecorations(const QString &ownerId = {}, bool filterOutValidation = false,
                                                      bool filterFontDecorations = false) const
    {
        Q_UNUSED(ownerId);
        Q_UNUSED(filterOutValidation);
        Q_UNUSED(filterFontDecorations);
        return {};
    }
    virtual QList<IModelDecoration> getOverviewRulerDecorations(const QString &ownerId = {},
                                                                bool filterOutValidation = false,
                                                                bool filterFontDecorations = false) const
    {
        Q_UNUSED(ownerId);
        Q_UNUSED(filterOutValidation);
        Q_UNUSED(filterFontDecorations);
        return {};
    }

    // 查找（对位 model.ts ITextModel.findMatches / findMatchesLineByLine）：contrib 走 model 面，
    // 承载层翻译成 SCI 搜索。默认实现在 FindMatch/SearchData 定义之后给出（空结果）。
    virtual QList<FindMatch> findMatchesLineByLine(const core::Range &searchRange, const SearchData &searchData,
                                                   bool captureMatches, int limitResultCount) const;
};

// ===== model.ts 数据契约 class（值语义承载）=====

// 对位 model.ts :667 FindMatch。
class FindMatch
{
public:
    FindMatch(const core::Range &range, const QStringList &matches) : range(range), matches(matches) {}
    core::Range range;   // 对位 range
    QStringList matches; // 对位 matches: string[] | null（空表 = null）
};

// 对位 model.ts :571 TextModelResolvedOptions（模型解析后的缩进/EOL 选项）。
// 载体差异：bracketPairColorizationOptions（bool enabled + independentColorPool）以内嵌字段承载。
class TextModelResolvedOptions
{
public:
    struct Src
    {
        int tabSize = 4;
        int indentSize = 4; // -1 表示 'tabSize'
        bool insertSpaces = true;
        DefaultEndOfLine defaultEOL = DefaultEndOfLine::LF;
        bool trimAutoWhitespace = false;
        bool bracketColorizationEnabled = true;
        bool independentColorPoolPerBracketType = false;
    };

    explicit TextModelResolvedOptions(const Src &src)
        : tabSize(std::max(1, src.tabSize)), indentSize(src.indentSize < 0 ? std::max(1, src.tabSize) : src.indentSize),
          m_indentSizeIsTabSize(src.indentSize < 0), insertSpaces(src.insertSpaces), defaultEOL(src.defaultEOL),
          trimAutoWhitespace(src.trimAutoWhitespace), bracketColorizationEnabled(src.bracketColorizationEnabled),
          independentColorPoolPerBracketType(src.independentColorPoolPerBracketType)
    {
    }

    // 对位 get originalIndentSize(): number | 'tabSize'（-1 表示 tabSize）。
    int originalIndentSize() const { return m_indentSizeIsTabSize ? -1 : indentSize; }

    int tabSize;
    int indentSize;
    bool insertSpaces;
    DefaultEndOfLine defaultEOL;
    bool trimAutoWhitespace;
    bool bracketColorizationEnabled;
    bool independentColorPoolPerBracketType;

private:
    bool m_indentSizeIsTabSize;
};

// 前置声明：SearchData/ApplyEditsResult 的依赖契约（详见 I* 接口补齐）。
namespace core {
class WordCharacterClassifier; // 对位 wordCharacterClassifier.ts，定义于 core/wordCharacterClassifier.h。
}
class IValidEditOperation;
class IInternalModelContentChange;

// 对位 model.ts :1575 SearchData。
// 载体差异：RegExp → QString（正则源），wordSeparators → 分类器指针。
class SearchData
{
public:
    SearchData(const QString &regex, core::WordCharacterClassifier *wordSeparators, const QString &simpleSearch,
               bool matchCase = false)
        : regex(regex), wordSeparators(wordSeparators), simpleSearch(simpleSearch), matchCase(matchCase)
    {
    }
    QString regex;                                           // 对位 regex: RegExp → 源串
    core::WordCharacterClassifier *wordSeparators = nullptr; // 对位 wordSeparators（非空 = wholeWord）
    QString simpleSearch;                                    // 对位 simpleSearch（空 = null）
    // 载体差异：基准 matchCase 编码在 RegExp 的 ignoreCase flag；本仓 regex 为源串无 flags 位，
    // 显式 bool 承载（承载层映射到 SCFIND_MATCHCASE）。
    bool matchCase = false;
};

// ITextModel::findMatchesLineByLine 默认实现（空结果），定义在 FindMatch/SearchData 之后。
inline QList<FindMatch> ITextModel::findMatchesLineByLine(const core::Range &searchRange, const SearchData &searchData,
                                                          bool captureMatches, int limitResultCount) const
{
    Q_UNUSED(searchRange);
    Q_UNUSED(searchData);
    Q_UNUSED(captureMatches);
    Q_UNUSED(limitResultCount);
    return {};
}

// 对位 model.ts :1608 ApplyEditsResult。
// 载体差异：IValidEditOperation[]/IInternalModelContentChange[] → 指针列表（具名契约见 model.ts 接口补齐）。
class ApplyEditsResult
{
public:
    ApplyEditsResult() = default;
    ApplyEditsResult(QList<IValidEditOperation *> reverseEdits, QList<IInternalModelContentChange *> changes,
                     const QList<int> &trimAutoWhitespaceLineNumbers)
        : reverseEdits(std::move(reverseEdits)), changes(std::move(changes)),
          trimAutoWhitespaceLineNumbers(trimAutoWhitespaceLineNumbers)
    {
    }
    QList<IValidEditOperation *> reverseEdits;    // 对位 reverseEdits（空表 = null）
    QList<IInternalModelContentChange *> changes; // 对位 changes
    QList<int> trimAutoWhitespaceLineNumbers;     // 对位 trimAutoWhitespaceLineNumbers（空表 = null）
};

// ===== model.ts 编辑操作契约（具名 struct，字段对齐基准）=====

// 对位 model.ts :508 ISingleEditOperationIdentifier。
struct ISingleEditOperationIdentifier
{
    int major = 0; // :513
    int minor = 0; // :517
};

// 对位 model.ts :522 IIdentifiedSingleEditOperation extends ISingleEditOperation。
// 载体差异：继承 core::ISingleEditOperation 的 range/text/forceMoveMarkers 由本结构字段承载。
struct IIdentifiedSingleEditOperation
{
    core::Range range;
    QString text;
    bool forceMoveMarkers = false;
    std::optional<ISingleEditOperationIdentifier> identifier; // :527（nullopt = null）
    bool isAutoWhitespaceEdit = false;                        // :531
};

// 对位 model.ts IValidEditOperation（Identifier + range/text 的合法编辑）。
struct IValidEditOperation
{
    ISingleEditOperationIdentifier identifier;
    core::Range range;
    QString text;
};

// 对位 model.ts :1519 ValidAnnotatedEditOperation implements IIdentifiedSingleEditOperation。
class ValidAnnotatedEditOperation
{
public:
    ValidAnnotatedEditOperation(const ISingleEditOperationIdentifier *identifier, const core::Range &range,
                                const QString &text, bool forceMoveMarkers, bool isAutoWhitespaceEdit, bool isTracked)
        : identifier(identifier), range(range), text(text), forceMoveMarkers(forceMoveMarkers),
          isAutoWhitespaceEdit(isAutoWhitespaceEdit), isTracked(isTracked)
    {
    }
    const ISingleEditOperationIdentifier *identifier = nullptr;
    core::Range range;
    QString text;
    bool forceMoveMarkers = false;
    bool isAutoWhitespaceEdit = false;
    bool isTracked = false; // 对位 _isTracked
};

// 对位 model.ts :1621 IInternalModelContentChange extends IModelContentChange。
struct IInternalModelContentChange
{
    core::Range range;        // 对位 range
    core::Range rangeOffsets; // 对位 rangeOffsets
    QString text;             // 对位 text
    int forceMoveMarkers = 0; // 对位 forceMoveMarkers
};

// 前置声明（装饰选项依赖）。
struct ITextBuffer;

// 对位 model.ts :95 IDecorationOptions。
struct IDecorationOptions
{
    QString color;     // 对位 color: string | ThemeColor（QString 承载）
    QString darkColor; // 对位 darkColor?（空 = 未设置）
};

// 对位 model.ts :105 IModelDecorationGlyphMarginOptions。
struct IModelDecorationGlyphMarginOptions
{
    GlyphMarginLane position = GlyphMarginLane::Left;
    bool persistLane = false;
};

// 对位 model.ts :121 IModelDecorationOverviewRulerOptions extends IDecorationOptions。
struct IModelDecorationOverviewRulerOptions : IDecorationOptions
{
    OverviewRulerLane position = OverviewRulerLane::Full;
};

// 对位 model.ts :130 IModelDecorationMinimapOptions extends IDecorationOptions。
struct IModelDecorationMinimapOptions : IDecorationOptions
{
    MinimapPosition position = MinimapPosition::Inline;
    MinimapSectionHeaderStyle sectionHeaderStyle = MinimapSectionHeaderStyle::Normal;
    QString sectionHeaderText;
};

// 对位 model.ts :330 InjectedTextOptions。
struct InjectedTextOptions
{
    QString content;
    QString inlineClassName;
    bool inlineClassNameAffectsLetterSpacing = false;
    double widthInEm = 0.0;
    InjectedTextCursorStops cursorStops = InjectedTextCursorStops::Both;
};

// 对位 model.ts :145 IModelDecorationOptions：模型装饰选项（核心字段子集）。
struct IModelDecorationOptions
{
    QString description;
    TrackedRangeStickiness stickiness = TrackedRangeStickiness::AlwaysGrowsWhenTypingAtEdges;
    QString className;
    std::optional<IModelDecorationOverviewRulerOptions> overviewRuler;
    std::optional<IModelDecorationMinimapOptions> minimap;
    std::optional<IModelDecorationGlyphMarginOptions> glyphMargin;
    // 对位 model.ts:224 glyphMarginClassName?: string | null（空 = 未设置）。
    // 装饰事件 affectsGlyphMargin 的判据只认这一项（textModel.ts:2663 `!!options.glyphMarginClassName`）。
    QString glyphMarginClassName;
    // 对位 model.ts:261 lineNumberClassName?: string | null（空 = 未设置）。
    // 装饰事件 affectsLineNumber 的判据只认这一项（textModel.ts:2664 `!!options.lineNumberClassName`）。
    QString lineNumberClassName;
    std::optional<InjectedTextOptions> injectedText;
    bool isWholeLine = false;
};

// 对位 model.ts IGlyphMarginLanesModel。
struct IGlyphMarginLanesModel
{
    int requiredLanes = 0;
};

// 对位 model.ts IModelDecoration：一条模型装饰。
struct IModelDecoration
{
    QString id;
    QString ownerId;
    core::Range range;
    const IModelDecorationOptions *options = nullptr;
};

// 对位 model.ts IModelDeltaDecoration：新装饰描述。
struct IModelDeltaDecoration
{
    core::Range range;
    IModelDecorationOptions options;
};

// 对位 model.ts IModelDecorationsChangeAccessor：装饰批量变更访问器。
class IModelDecorationsChangeAccessor
{
public:
    virtual ~IModelDecorationsChangeAccessor() = default;
    virtual QString addDecoration(const IModelDeltaDecoration &decoration)
    {
        Q_UNUSED(decoration);
        return {};
    }
    virtual void removeDecoration(const QString &id) { Q_UNUSED(id); }
    virtual void changeDecoration(const QString &id, const IModelDeltaDecoration &decoration)
    {
        Q_UNUSED(id);
        Q_UNUSED(decoration);
    }
    // 对位 model.ts IModelDecorationsChangeAccessor.deltaDecorations(remove, add): string[]
    // —— 返回新装饰 id 列表，供 EditorDecorationsCollection.set/append 记账。
    virtual QStringList deltaDecorations(const QStringList &remove, const QList<IModelDeltaDecoration> &add)
    {
        Q_UNUSED(remove);
        Q_UNUSED(add);
        return {};
    }
};

// 对位 model.ts ICursorStateComputer。
class ICursorStateComputer
{
public:
    virtual ~ICursorStateComputer() = default;
    // 对位 (invertedTextEdit: IIdentifiedSingleEditOperation[], editCount: number) => IIdentifiedSingleEditOperation[] | null。
    virtual QList<IIdentifiedSingleEditOperation> compute(const QList<IIdentifiedSingleEditOperation> &invertedEdits,
                                                          int editCount)
    {
        Q_UNUSED(invertedEdits);
        Q_UNUSED(editCount);
        return {};
    }
};

// 对位 model.ts IAttachedView：模型附加视图（setVisibleLines 面）。
class IAttachedView
{
public:
    virtual ~IAttachedView() = default;
    virtual void setVisibleLines(const QList<core::Range> &visibleLines, bool stabilized)
    {
        Q_UNUSED(visibleLines);
        Q_UNUSED(stabilized);
    }
};

// 对位 model.ts ITextModelUpdateOptions / ITextModelCreationOptions（模型选项）。
struct ITextModelUpdateOptions
{
    std::optional<int> tabSize;
    std::optional<int> indentSize;
    std::optional<bool> insertSpaces;
    std::optional<bool> trimAutoWhitespace;
};
struct ITextModelCreationOptions : ITextModelUpdateOptions
{
    DefaultEndOfLine defaultEOL = DefaultEndOfLine::LF;
};

// 对位 model.ts BracketPairColorizationOptions（装饰色池选项）。
struct BracketPairColorizationOptions
{
    bool enabled = true;
    bool independentColorPoolPerBracketType = false;
};

// ===== model.ts 文本缓冲区契约 =====

// 前置声明（缓冲区接口互引）。
class ITextBuffer;
class ITextBufferFactory;

// 对位 model.ts :1532 IReadonlyTextBuffer（只读文本缓冲契约，核心方法面）。
// 载体差异：Event<void> → 无事件面（回调由实现层提供），RegExp/Position/Range 用本仓类型。
class IReadonlyTextBuffer
{
public:
    virtual ~IReadonlyTextBuffer() = default;
    virtual bool equals(const ITextBuffer *other) const
    {
        Q_UNUSED(other);
        return false;
    }
    virtual bool mightContainRTL() const { return false; }
    virtual bool mightContainUnusualLineTerminators() const { return false; }
    virtual void resetMightContainUnusualLineTerminators() {}
    virtual bool mightContainNonBasicASCII() const { return false; }
    virtual QString getBOM() const { return {}; }
    virtual QString getEOL() const { return QStringLiteral("\n"); }
    virtual int getOffsetAt(int lineNumber, int column) const
    {
        Q_UNUSED(lineNumber);
        Q_UNUSED(column);
        return 0;
    }
    virtual core::Position getPositionAt(int offset) const
    {
        Q_UNUSED(offset);
        return core::Position{1, 1};
    }
    virtual core::Range getRangeAt(int offset, int length) const
    {
        Q_UNUSED(offset);
        Q_UNUSED(length);
        return {};
    }
    virtual QString getValueInRange(const core::Range &range, EndOfLinePreference eol) const
    {
        Q_UNUSED(range);
        Q_UNUSED(eol);
        return {};
    }
    virtual std::unique_ptr<ITextSnapshot> createSnapshot(bool preserveBOM) const
    {
        Q_UNUSED(preserveBOM);
        return nullptr;
    }
    virtual int getValueLengthInRange(const core::Range &range, EndOfLinePreference eol) const
    {
        Q_UNUSED(range);
        Q_UNUSED(eol);
        return 0;
    }
    virtual int getCharacterCountInRange(const core::Range &range, EndOfLinePreference eol) const
    {
        Q_UNUSED(range);
        Q_UNUSED(eol);
        return 0;
    }
    virtual int getLength() const { return 0; }
    virtual int getLineCount() const { return 0; }
    virtual QStringList getLinesContent() const { return {}; }
    virtual QString getLineContent(int lineNumber) const
    {
        Q_UNUSED(lineNumber);
        return {};
    }
    virtual int getLineLength(int lineNumber) const
    {
        Q_UNUSED(lineNumber);
        return 0;
    }
    virtual int getLineMinColumn(int lineNumber) const
    {
        Q_UNUSED(lineNumber);
        return 1;
    }
    virtual int getLineMaxColumn(int lineNumber) const
    {
        Q_UNUSED(lineNumber);
        return 1;
    }
    virtual int getLineFirstNonWhitespaceColumn(int lineNumber) const
    {
        Q_UNUSED(lineNumber);
        return 1;
    }
    virtual int getLineLastNonWhitespaceColumn(int lineNumber) const
    {
        Q_UNUSED(lineNumber);
        return 1;
    }
    virtual QList<FindMatch> findMatchesLineByLine(const core::Range &searchRange, const SearchData &searchData,
                                                   bool captureMatches, int limitResultCount) const
    {
        Q_UNUSED(searchRange);
        Q_UNUSED(searchData);
        Q_UNUSED(captureMatches);
        Q_UNUSED(limitResultCount);
        return {};
    }
    virtual QString getNearestChunk(int offset) const
    {
        Q_UNUSED(offset);
        return {};
    }
};

// 对位 model.ts :1600 ITextBuffer extends IReadonlyTextBuffer, IDisposable。
class ITextBuffer : public IReadonlyTextBuffer, public base::IDisposable
{
public:
    virtual void setEOL(const QString &newEOL) { Q_UNUSED(newEOL); }
    virtual ApplyEditsResult applyEdits(const QList<ValidAnnotatedEditOperation *> &rawOperations,
                                        bool recordTrimAutoWhitespace, bool computeUndoEdits)
    {
        Q_UNUSED(rawOperations);
        Q_UNUSED(recordTrimAutoWhitespace);
        Q_UNUSED(computeUndoEdits);
        return {};
    }
};

// 对位 model.ts :1504 ITextBufferFactory。
class ITextBufferFactory
{
public:
    virtual ~ITextBufferFactory() = default;
    struct Created
    {
        ITextBuffer *textBuffer = nullptr;
        base::IDisposable *disposable = nullptr;
    };
    virtual Created create(DefaultEndOfLine defaultEOL) const
    {
        Q_UNUSED(defaultEOL);
        return {};
    }
    virtual QString getFirstLineText(int lengthLimit) const
    {
        Q_UNUSED(lengthLimit);
        return {};
    }
};

// 对位 model.ts :1496 ITextBufferBuilder。
class ITextBufferBuilder
{
public:
    virtual ~ITextBufferBuilder() = default;
    virtual void acceptChunk(const QString &chunk) { Q_UNUSED(chunk); }
    virtual ITextBufferFactory *finish() { return nullptr; }
};

} // namespace nextpilot::plotscope::editor

#pragma once

// 对位 VSCode src/vs/editor/common/viewModel.ts 的 IViewModel（编辑区命令所需子集）。
// C++ 承载：基准的 ICoordinatesConverter / 折行信息 / 装饰等大面按需裁剪，这里只保留
// 「命令拿到模型、读到/写入光标状态」这一条线，供 coreCommands 的 SelectAll 等对位。
//   IViewModel.model                  → model()（viewModel.ts:29）
//   IViewModel.getPrimaryCursorState  → getPrimaryCursorState()（:96）
//   IViewModel.getCursorStates        → getCursorStates()（:98）
//   IViewModel.setCursorStates        → setCursorStates()（:99）

#include "editor/common/cursorCommon.h"
#include "editor/common/cursorEvents.h"
#include "editor/common/model.h"
#include "editor/common/core/range.h"

#include <QVariant>

#include <optional>
#include <vector>

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 IViewModel：视图模型（命令侧唯一入口，区别于 ICodeEditor 的呈现面）。
class IViewModel
{
public:
    virtual ~IViewModel() = default;

    // 对位 readonly model: ITextModel。
    virtual ITextModel &model() = 0;

    // 对位 getPrimaryCursorState(): CursorState。
    virtual CursorState getPrimaryCursorState() const = 0;
    // 对位 getCursorStates(): CursorState[]。
    virtual std::vector<CursorState> getCursorStates() const = 0;
    // 对位 setCursorStates(source, reason, states): boolean。
    // 返回是否真的改了状态（基准语义：无变化返回 false）。
    virtual bool setCursorStates(const QString &source, CursorChangeReason reason,
                                 const std::vector<PartialCursorState> &states) = 0;
};

// ==================== viewModel.ts 其余具名契约 ====================
// 复杂对象（IViewLineTokens/InlineDecoration/IModelDecorationOptions）本仓无对应具名承载，
// 以 QVariant 承载字段位置，字段名与方法签名逐字对齐基准。

// 对位 IEditorWhitespace（viewModel.ts:159）。
struct IEditorWhitespace
{
    QString id;              // :160
    int afterLineNumber = 0; // :161
    int height = 0;          // :162
};

// 对位 IViewWhitespaceViewportData（viewModel.ts:215）。
struct IViewWhitespaceViewportData
{
    QString id;              // :216
    int afterLineNumber = 0; // :217
    int verticalOffset = 0;  // :218
    int height = 0;          // :219
};

// 对位 IPartialViewLinesViewportData（viewModel.ts:179）。
struct IPartialViewLinesViewportData
{
    int bigNumbersDelta = 0;                  // :183
    int startLineNumber = 0;                  // :187
    int endLineNumber = 0;                    // :191
    std::vector<int> relativeVerticalOffset;  // :195
    int centeredLineNumber = 0;               // :199
    int completelyVisibleStartLineNumber = 0; // :203
    int completelyVisibleEndLineNumber = 0;   // :207
    int lineHeight = 0;                       // :212
};

// 对位 Viewport（viewModel.ts:222）：视口矩形，构造时按整数截断（|0）。
class Viewport
{
public:
    Viewport(int top, int left, int width, int height) : top(top), left(left), width(width), height(height) {}
    int top = 0;    // :225
    int left = 0;   // :226
    int width = 0;  // :227
    int height = 0; // :228
};

// 对位 ViewLineData（viewModel.ts:251）：一行视图的内容与 token 数据。
// tokens/inlineDecorations 以 QVariant 承载（本仓无 IViewLineTokens/InlineDecoration 具名类型）。
struct ViewLineData
{
    ViewLineData(QString content, bool continuesWithWrappedLine, int minColumn, int maxColumn, int startVisibleColumn,
                 QVariant tokens, QVariant inlineDecorations)
        : content(std::move(content)), continuesWithWrappedLine(continuesWithWrappedLine), minColumn(minColumn),
          maxColumn(maxColumn), startVisibleColumn(startVisibleColumn), tokens(std::move(tokens)),
          inlineDecorations(std::move(inlineDecorations))
    {
    }
    QString content;                       // :257
    bool continuesWithWrappedLine = false; // :261
    int minColumn = 0;                     // :265
    int maxColumn = 0;                     // :269
    int startVisibleColumn = 0;            // :273
    QVariant tokens;                       // :277
    QVariant inlineDecorations;            // :282
};

// 对位 MinimapLinesRenderingData（viewModel.ts:238）。
struct MinimapLinesRenderingData
{
    MinimapLinesRenderingData(int tabSize, std::vector<std::optional<ViewLineData>> data)
        : tabSize(tabSize), data(std::move(data))
    {
    }
    int tabSize = 0;                               // :239
    std::vector<std::optional<ViewLineData>> data; // :240 Array<ViewLineData | null>
};

// 对位 ViewLineRenderingData（viewModel.ts:303）：渲染一行的完整数据。
// containsRTL/isBasicASCII 由构造入参直接承载（基准由静态方法推导，载体差异）。
struct ViewLineRenderingData
{
    ViewLineRenderingData(int minColumn, int maxColumn, QString content, bool continuesWithWrappedLine,
                          bool containsRTL, bool isBasicASCII, QVariant tokens, QVariant inlineDecorations, int tabSize,
                          int startVisibleColumn, int textDirection, bool hasVariableFonts)
        : minColumn(minColumn), maxColumn(maxColumn), content(std::move(content)),
          continuesWithWrappedLine(continuesWithWrappedLine), containsRTL(containsRTL), isBasicASCII(isBasicASCII),
          tokens(std::move(tokens)), inlineDecorations(std::move(inlineDecorations)), tabSize(tabSize),
          startVisibleColumn(startVisibleColumn), textDirection(textDirection), hasVariableFonts(hasVariableFonts)
    {
    }
    int minColumn = 0;                     // :307
    int maxColumn = 0;                     // :311
    QString content;                       // :315
    bool continuesWithWrappedLine = false; // :319
    bool containsRTL = false;              // :323
    bool isBasicASCII = true;              // :327
    QVariant tokens;                       // :331
    QVariant inlineDecorations;            // :335
    int tabSize = 0;                       // :339
    int startVisibleColumn = 0;            // :343
    int textDirection = 0;                 // :347 TextDirection
    bool hasVariableFonts = false;         // :351
};

// 对位 ViewModelDecoration（viewModel.ts:398）。
struct ViewModelDecoration
{
    ViewModelDecoration(core::Range range, QVariant options) : range(range), options(std::move(options)) {}
    core::Range range; // :401
    QVariant options;  // :402 IModelDecorationOptions
};

// 对位 OverviewRulerDecorationsGroup（viewModel.ts:410）：缩略图装饰分组，data 按 3*i 编码。
struct OverviewRulerDecorationsGroup
{
    OverviewRulerDecorationsGroup(QString color, int zIndex, std::vector<int> data)
        : color(std::move(color)), zIndex(zIndex), data(std::move(data))
    {
    }
    QString color;         // :413
    int zIndex = 0;        // :414
    std::vector<int> data; // :421

    // 对位 compareByRenderingProps（:424）：zIndex 升序，同值按 color 字典序。
    static int compareByRenderingProps(const OverviewRulerDecorationsGroup &a, const OverviewRulerDecorationsGroup &b)
    {
        if (a.zIndex == b.zIndex)
            return a.color < b.color ? -1 : (a.color > b.color ? 1 : 0);
        return a.zIndex < b.zIndex ? -1 : 1;
    }
};

// 对位 IWhitespaceChangeAccessor（viewModel.ts:168）。
class IWhitespaceChangeAccessor
{
public:
    virtual ~IWhitespaceChangeAccessor() = default;
    virtual QString insertWhitespace(int afterLineNumber, int ordinal, int heightInPx, int minWidth) = 0;
    virtual void changeOneWhitespace(const QString &id, int newAfterLineNumber, int newHeight) = 0;
    virtual void removeWhitespace(const QString &id) = 0;
};

// 对位 ILineHeightChangeAccessor（viewModel.ts:174）。
class ILineHeightChangeAccessor
{
public:
    virtual ~ILineHeightChangeAccessor() = default;
    virtual void insertOrChangeCustomLineHeight(const QString &decorationId, int startLineNumber, int endLineNumber,
                                                int lineHeight) = 0;
    virtual void removeCustomLineHeight(const QString &decorationId) = 0;
};

// 对位 IViewLayout（viewModel.ts:119）：视口/滚动布局契约。
// Scrollable/INewScrollPosition/IScrollPosition 本仓无具名承载，以 QVariant 承载。
class IViewLayout
{
public:
    virtual ~IViewLayout() = default;
    virtual QVariant getScrollable() const = 0;                                        // :121
    virtual int getScrollWidth() const = 0;                                            // :123
    virtual int getScrollHeight() const = 0;                                           // :125
    virtual int getCurrentScrollLeft() const = 0;                                      // :127
    virtual int getCurrentScrollTop() const = 0;                                       // :129
    virtual Viewport getCurrentViewport() const = 0;                                   // :128（见下方 Viewport）
    virtual Viewport getFutureViewport() const = 0;                                    // :130
    virtual void setScrollPosition(const QVariant &position, int type) = 0;            // :132
    virtual void deltaScrollNow(int deltaScrollLeft, int deltaScrollTop) = 0;          // :133
    virtual QVariant validateScrollPosition(const QVariant &scrollPosition) const = 0; // :135
    virtual void setMaxLineWidth(int maxLineWidth) = 0;                                // :137
    virtual void setOverlayWidgetsMinWidth(int overlayWidgetsMinWidth) = 0;            // :138
    virtual IPartialViewLinesViewportData getLinesViewportData() const = 0;            // :140
    virtual IPartialViewLinesViewportData getLinesViewportDataAtScrollTop(int scrollTop) const = 0;        // :141
    virtual std::vector<IEditorWhitespace> getWhitespaces() const = 0;                                     // :142
    virtual bool isAfterLines(int verticalOffset) const = 0;                                               // :144
    virtual bool isInTopPadding(int verticalOffset) const = 0;                                             // :145
    virtual bool isInBottomPadding(int verticalOffset) const = 0;                                          // :146
    virtual int getLineNumberAtVerticalOffset(int verticalOffset) const = 0;                               // :147
    virtual int getVerticalOffsetForLineNumber(int lineNumber, bool includeViewZones = false) const = 0;   // :148
    virtual int getVerticalOffsetAfterLineNumber(int lineNumber, bool includeViewZones = false) const = 0; // :149
    virtual int getLineHeightForLineNumber(int lineNumber) const = 0;                                      // :150
    virtual std::optional<IViewWhitespaceViewportData>
    getWhitespaceAtVerticalOffset(int verticalOffset) const = 0;                            // :151
    virtual std::vector<IViewWhitespaceViewportData> getWhitespaceViewportData() const = 0; // :156
};

} // namespace nextpilot::plotscope::editor

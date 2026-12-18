#pragma once

// 对位 VSCode src/vs/editor/browser/editorBrowser.ts 的 ICodeEditor，以及
// src/vs/editor/browser/services/codeEditorService.ts 的 ICodeEditorService。
// 契约在基准属 editor 层：文件落在 editor/browser，namespace 亦为 nextpilot::plotscope::editor，
// 与基准 IActiveCodeEditor extends ICodeEditor、IDiffEditor extends IEditor 的继承链一比一。
//
// 实现范围声明（同 debugService.h 骨架范式）：契约名/方法名逐字对齐基准；本仓无
// URI / ITextModel / Position / Selection 全套，以字符串 uri + int 行号承载；只实现
// 调试接入需要的方法子集，其余基准方法不注册空实现。
//   ICodeEditor.hasModel()                 → editorBrowser.ts:1272
//   ICodeEditor.getModel().uri             → editorBrowser.ts:890（本仓 modelUri()）
//   ICodeEditor.getModel().getValue()      → 本仓 modelValue()（QByteArray）
//   ICodeEditor.getPosition().lineNumber   → editorBrowser.ts:1290（本仓 currentLine()）
//   ICodeEditor.getSelections()            → editorBrowser.ts:1300（本仓 selectedLines()）
//   ICodeEditorService.getFocusedCodeEditor / getActiveCodeEditor → codeEditorService.ts:44/59

#include "editor/common/core/2d/dimension.h"
#include "editor/common/core/editOperation.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/cursorEvents.h"
#include "editor/common/textModelEvents.h"
#include "editor/common/model.h"
#include "editor/common/viewModel.h"
#include "editor/common/config/editorOptions.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <any>
#include <optional>
#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <functional>
#include <memory>
#include <optional>
#include <variant>

namespace nextpilot::plotscope::editor {

// 内容变更事件负载：基准 textModelEvents.IModelContentChangedEvent 落在本仓
// editor::textModelEvents 子命名空间。此处引入 editor 层别名，便于 ICodeEditor 契约签名
// 以 editor::IModelContentChangedEvent 表达（与 issue IL42CQ 负载类型口径一致）。
using IModelContentChangedEvent = textModelEvents::IModelContentChangedEvent;
// 装饰变更事件负载：基准 textModelEvents.IModelDecorationsChangedEvent（同批事件一律带 payload）。
using IModelDecorationsChangedEvent = textModelEvents::IModelDecorationsChangedEvent;

// 对位 ICodeEditor：编辑器视图契约（qobject_cast 取实现，实现方为 QObject）。
class ICodeEditor
{
public:
    virtual ~ICodeEditor() = default;

    // 对位 ICodeEditor.hasModel()：编辑器是否已绑定文档模型。
    virtual bool hasModel() const = 0;
    // 对位 ICodeEditor.getModel().uri：文档资源标识（本仓为文件路径）。
    virtual QString modelUri() const = 0;
    // 对位 ICodeEditor.getModel().getValue()：文档当前源码。
    virtual QByteArray modelValue() const = 0;
    // 对位 ICodeEditor.getPosition().lineNumber：光标所在行（1 基）。
    virtual int currentLine() const = 0;
    // 对位 ICodeEditor.getPosition().column：光标所在列（1 基）。默认 1，
    // 不支持列的编辑器（如测试替身）退化为首列；Scintilla 覆写以承载真实状态栏列号。
    virtual int currentColumn() const { return 1; }
    // 对位 ICodeEditor.getSelections() 各 selection 的 position.lineNumber（1 基）。
    virtual QList<int> selectedLines() const = 0;

    // ---- 状态栏编辑器项的数据源与可写入面（对位 VSCode editorStatus.ts 的 6 项）----
    // 这些是带默认实现的虚函数：FakeCodeEditorService 的测试实现与无元数据编辑器走默认，
    // 真实 ScintillaEditorWidget 覆写以承载/切换状态。默认文案与 ITextModel 兜底一致。
    // selection → workbench.action.gotoLine
    virtual QString encoding() const { return QStringLiteral("UTF-8"); }
    virtual QString eol() const { return QStringLiteral("\n"); }
    virtual QString languageId() const { return {}; }
    virtual int tabSize() const { return 4; }
    virtual bool insertSpaces() const { return true; }

    // 变更入口（对位基准 textModel.setEncoding / pushEOL / setLanguageId / updateOptions）：
    // 默认实现只更新可写状态允许的字段（无编辑器时静默），真实实现落到文档/视图。
    virtual void setEncoding(const QString &) {}
    virtual void setEol(const QString &) {}
    virtual void setLanguageId(const QString &) {}
    virtual void setIndentation(int, bool) {}
    // gotoLine：把光标移到 1 基行号（对位 IEditor.revealLine(lineNumber, scrollType?)，editorCommon.ts:326）。
    // 默认无操作；scrollType 带默认值，兼容既有单参调用方（对位基准 Smooth≈0 / Immediate≈1 两档）。
    virtual void revealLine(int, ScrollType = ScrollType::Immediate) {}
    // 对位 ICodeEditor.revealPosition(position)：行列定位（1 基）。
    // 默认退化为只跳行——不支持列的编辑器不会因此失效（对位基准的 revealPosition 允许列忽略）。
    virtual void revealPosition(int lineNumber, int column)
    {
        (void)column;
        revealLine(lineNumber);
    }

    // 对位 ICodeEditor.trigger(source, handlerId, payload)（editorCommon.ts:467）：
    // 按基准 Handler 值（'cut' / 'paste' / …，editorCommon.ts:750）派发编辑器内建动作；
    // payload 对位基准第三参（Paste 用 {text} 承载剪贴板文本）。未识别 handlerId 静默无操作，
    // 与基准 handler 注册表查不到即返回一致。
    virtual void trigger(const QString &source, const QString &handlerId, const QVariant &payload = QVariant())
    {
        (void)source;
        (void)handlerId;
        (void)payload;
    }

    // ---- 编辑区标准命令的契约面（对位 editorCommon.ts IEditor / editorBrowser.ts ICodeEditor）----
    // IEditor.getId(): string（editorCommon.ts:239）：编辑器实例标识。本仓 ICodeEditor 按既有
    // 承载惯例内联 IEditor 方法面（不继承 IEditor，与下方 focus/getModel 等一致），对位基准
    // ICodeEditor extends editorCommon.IEditor 所继承的 getId；供 ICodeEditorService 注册表
    // 以 id 为键（基准 addCodeEditor/removeCodeEditor 的 editor.getId()）。
    virtual QString getId() const { return {}; }
    // IEditor.getEditorType(): string（editorCommon.ts:245）：类型判别键，供 isCodeEditor 使用。
    // 本仓内联承载惯例（不继承 IEditor），默认空串表示非代码编辑器。
    virtual QString getEditorType() const { return {}; }
    // ICodeEditor.getModel(): ITextModel | null（editorBrowser.ts:890）。
    virtual editor::ITextModel *getModel() const { return nullptr; }
    // IEditor.hasTextFocus(): boolean（editorCommon.ts:283）：文本区是否持键盘焦点
    // （基准 clipboard 命令的前置守卫，区别于控件本身有无焦点）。
    virtual bool hasTextFocus() const { return false; }
    // ICodeEditor.getSelection(): Selection（editorBrowser.ts:1295）。
    virtual editor::core::Selection getSelection() const { return {}; }
    // IEditor.setSelection(selection, source?): void（editorCommon.ts:389）。
    virtual void setSelection(const editor::core::Selection &, const QString &source = QString()) { (void)source; }
    // ICodeEditor._getViewModel(): IViewModel（editorBrowser.ts，@internal）：命令侧视图模型入口。
    virtual editor::IViewModel *_getViewModel() { return nullptr; }
    // IEditor.revealRangeInCenter(range, scrollType)（editorCommon.ts:377）：区间居中显示。
    // 默认退化为 revealPosition(起始位置)——不支持居中的编辑器不因此失效。
    virtual void revealRangeInCenter(const editor::core::Range &range, editor::ScrollType scrollType)
    {
        (void)scrollType;
        revealPosition(range.startLineNumber, range.startColumn);
    }
    // IEditor.focus()（editorCommon.ts:271）：把键盘焦点移入编辑区（picker accept 后回焦）。
    virtual void focus() {}
    // IEditor.saveViewState()（editorCommon.ts:401）：当前视口快照；无快照时为空。
    virtual std::optional<editor::ICodeEditorViewState> saveViewState() { return std::nullopt; }
    // IEditor.restoreViewState(state)（editorCommon.ts:407）：按快照恢复视口。
    virtual void restoreViewState(const editor::ICodeEditorViewState &) {}

    // 对位 ICodeEditor.onDidChangeCursorPosition: Event<ICursorPositionChangedEvent>（editorBrowser.ts:632）。
    // C++ 承载：回调 + IDisposable 句柄（语言差异，同 IConfigurationService.onDidChangeConfiguration）；
    // 负载 ICursorPositionChangedEvent 为事件时刻快照，对位基准 fire(e)，不用回调里 getter 回读顶替。
    // 无事件源的替身实现返回空句柄，调用方按"不订阅"处理。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeCursorPosition(std::function<void(const editor::ICursorPositionChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 模型与内容 ====================
    // 对位 ICodeEditor.getValue(): string（editorBrowser.ts:945）。默认空串：无文档的替身编辑器。
    virtual QString getValue() const { return {}; }
    // 对位 ICodeEditor.setValue(value): void（editorBrowser.ts:951）：整篇替换，撤销栈随之重置。
    virtual void setValue(const QString &) {}
    // 对位 ICodeEditor.onDidChangeModelContent: Event<IModelContentChangedEvent>（editorBrowser.ts:627）。
    // C++ 承载：回调 + IDisposable 句柄（同 onDidChangeCursorPosition）；负载为事件时刻快照。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeModelContent(std::function<void(const editor::IModelContentChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 位置与选区 ====================
    // 对位 ICodeEditor.getPosition(): Position | null（editorBrowser.ts:1290）。本仓无位置时返回 {1,1}。
    virtual editor::core::Position getPosition() const { return {}; }
    // 对位 IEditor.setPosition(position, source?): void（editorCommon.ts:321，ICodeEditor 继承面）。
    virtual void setPosition(const editor::core::Position &, const QString &source = QString()) { (void)source; }
    // 对位 ICodeEditor.getSelections(): Selection[]（editorBrowser.ts:1300）。
    virtual QList<editor::core::Selection> getSelections() const { return {}; }
    // 对位 IEditor.setSelections(selections, source?): void（editorCommon.ts:406，ICodeEditor 继承面）。
    virtual void setSelections(const QList<editor::core::Selection> &, const QString &source = QString())
    {
        (void)source;
    }
    // 对位 ICodeEditor.onDidChangeCursorSelection: Event<ICursorSelectionChangedEvent>（editorBrowser.ts:657）。
    // 负载 ICursorSelectionChangedEvent 含 oldSelections（事件前选区快照），对位基准每次通知携带。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeCursorSelection(std::function<void(const editor::ICursorSelectionChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 可见区与滚动 ====================
    // 对位 ICodeEditor.getScrollTop(): number（editorBrowser.ts:979）。本仓按行承载（首可见行，0 基），
    // 与 getVisibleRanges() 同单位；像素级滚动量在 Scintilla 承载下不单独暴露。
    virtual int getScrollTop() const { return 0; }
    // 对位 ICodeEditor.getVisibleRanges(): Range[]（editorBrowser.ts:1108）：当前可见的模型区间。
    virtual QList<editor::core::Range> getVisibleRanges() const { return {}; }
    // 对位 ICodeEditor.onDidScrollChange: Event<IScrollEvent>（editorBrowser.ts:829）。
    // 负载 IScrollEvent 为事件时刻快照（scrollTop/Left 及变化位），对位基准 fire(e)。
    virtual std::unique_ptr<base::IDisposable>
    onDidScrollChange(std::function<void(const editor::IScrollEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 编辑与撤销 ====================
    // 对位 ICodeEditor.executeEdits(source, edits, endCursorState?): boolean（editorBrowser.ts:1030）。
    // 第三参承载基准的 Selection[] 分支（多光标终态）；基准的 ICursorStateComputer 回调分支
    // 本仓暂无消费者，随命令层接入时补第二重载。返回是否落地。
    virtual bool executeEdits(const QString &source, const QList<editor::core::ISingleEditOperation> &edits,
                              const std::optional<QList<editor::core::Selection>> &endCursorState = std::nullopt)
    {
        (void)source;
        (void)edits;
        (void)endCursorState;
        return false;
    }
    // 对位 ICodeEditor.pushUndoStop(): boolean（editorBrowser.ts:1016）。
    virtual bool pushUndoStop() { return false; }
    // 对位 ICodeEditor.popUndoStop(): boolean（editorBrowser.ts:1021）。
    virtual bool popUndoStop() { return false; }

    // ==================== 装饰 ====================
    // 对位 ICodeEditor.onDidChangeModelDecorations: Event<IModelDecorationsChangedEvent>（editorBrowser.ts:672）。
    // 负载为事件时刻快照（affected 四类影响面），同批事件一律带 payload，不在回调里回读状态。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeModelDecorations(std::function<void(const editor::IModelDecorationsChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }
    // 对位 ICodeEditor.getLineDecorations(lineNumber): IModelDecoration[] | null（editorBrowser.ts:1059）。
    // C++ 承载：无装饰时返回空列表（替代基准的 null）。
    virtual QList<IModelDecoration> getLineDecorations(int /*lineNumber*/) const { return {}; }
    // 对位 ICodeEditor.getDecorationsInRange(range): IModelDecoration[] | null（editorBrowser.ts:1064）。
    virtual QList<IModelDecoration> getDecorationsInRange(const editor::core::Range & /*range*/) const { return {}; }
    // 对位 ICodeEditor.deltaDecorations(oldDecorations, newDecorations): string[]（editorBrowser.ts:1077）。
    // 旧 id 回收、新装饰入表，返回新 id 列表；id 语义照 IModel。
    virtual QStringList deltaDecorations(const QStringList & /*oldDecorations*/,
                                         const QList<IModelDeltaDecoration> & /*newDecorations*/)
    {
        return {};
    }
    // changeDecorations 属 IActiveCodeEditor 面（editorBrowser.ts:1343），见下方 IActiveCodeEditor。

    // ---- 选项面（对位 editorBrowser.ts:647 onDidChangeConfiguration / :905 getOptions /
    //      :910 getOption / :915 getRawOptions；updateOptions 承 IEditor，editorCommon.ts:250）----
    // 基准 ICodeEditor 的选项面全部委托给内部 IEditorConfiguration.options；
    // 本仓 Scintilla 承载以选项快照实现该委托（载体差异，见承载头注）。
    // 对位 ICodeEditor.onDidChangeConfiguration: Event<ConfigurationChangedEvent>（editorBrowser.ts:647）。
    // 负载按 EditorOption 逐项给「是否变化」标志（config::ConfigurationChangedEvent::hasChanged）。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeConfiguration(std::function<void(const config::ConfigurationChangedEvent &)> /*listener*/)
    {
        return nullptr;
    }
    virtual const config::IComputedEditorOptions &getOptions() const
    {
        static const config::IComputedEditorOptions empty;
        return empty;
    }
    // C++ 无 TS 的条件返回类型，按 EditorOption id 返回 std::any 生效值（语言差异）。
    virtual std::any getOption(config::EditorOption /*id*/) const { return {}; }
    virtual config::IEditorOptions getRawOptions() const { return {}; }
    virtual void updateOptions(const config::IEditorOptions & /*newOptions*/) {}

    // ---- 滚动/布局面（对位 editorBrowser.ts:819 onDidLayoutChange / :992 setScrollPosition /
    //      :1102 getLayoutInfo）----
    // 说明：基准 ScrollType（editorCommon.ts:216 / standaloneEnums.ts:851）仅 Smooth/Immediate 两值，
    // 与本仓一致；issue 所列 Relative/Top/Center/Bottom/PageUp/PageDown 非 ScrollType 成员，
    // 按不自造名原则不追加（滚动落点在基准由 reveal/setScrollTop 等 API 表达，已另有承载）。
    // 负载 EditorLayoutInfo 为事件时刻快照（fire(layoutInfo)）：期间再发生布局，前一次回调仍拿旧快照。
    virtual std::unique_ptr<base::IDisposable>
    onDidLayoutChange(std::function<void(const config::EditorLayoutInfo &)> /*listener*/)
    {
        return nullptr;
    }
    // 第二参对位基准 scrollType?（editorBrowser.ts:992）：可省略，默认 Immediate。
    virtual void setScrollPosition(const INewScrollPosition & /*position*/,
                                   ScrollType /*scrollType*/ = ScrollType::Immediate)
    {
    }
    virtual config::EditorLayoutInfo getLayoutInfo() const { return {}; }
};

// ICodeEditorService 载体已归位基准 browser/services/codeEditorService.ts，
// 见同批 services/codeEditorService.h（含 createDecorator 服务标识）。

// ==================== editorBrowser.ts 视图契约（editor 层） ====================
// 对位 editorBrowser.ts:126 ContentWidgetPositionPreference。
enum class ContentWidgetPositionPreference
{
    EXACT,
    ABOVE,
    BELOW
};

// 对位 editorBrowser.ts:238 OverlayWidgetPositionPreference。
enum class OverlayWidgetPositionPreference
{
    TOP_RIGHT_CORNER,
    BOTTOM_RIGHT_CORNER,
    TOP_CENTER
};

// 对位 editorBrowser.ts:358 MouseTargetType。
enum class MouseTargetType
{
    UNKNOWN,
    TEXTAREA,
    GUTTER_GLYPH_MARGIN,
    GUTTER_LINE_NUMBERS,
    GUTTER_LINE_DECORATIONS,
    GUTTER_VIEW_ZONE,
    CONTENT_TEXT,
    CONTENT_EMPTY,
    CONTENT_VIEW_ZONE,
    CONTENT_WIDGET,
    OVERVIEW_RULER,
    SCROLLBAR,
    OVERLAY_WIDGET,
    OUTSIDE_EDITOR,
};

// 对位 editorBrowser.ts:1349 DiffEditorState。
enum class DiffEditorState
{
    Idle,
    ComputingDiff,
    DiffComputed
};

// 对位 editorBrowser.ts:36 IViewZone。
struct IViewZone
{
    int afterLineNumber = 0;
    std::optional<int> afterColumn;
    int afterColumnAffinity = 0;
    bool showInHiddenAreas = false;
    std::optional<int> ordinal;
    bool suppressMouseDown = false;
    std::optional<int> heightInLines;
    std::optional<int> heightInPx;
    std::optional<int> minWidthInPx;
    QVariant domNode;
    QVariant marginDomNode;
    std::function<void(int)> onDomNodeTop;
    std::function<void(int)> onComputedHeight;
};

// 对位 editorBrowser.ts:104 IViewZoneChangeAccessor。
class IViewZoneChangeAccessor
{
public:
    virtual ~IViewZoneChangeAccessor() = default;
    virtual QString addZone(const IViewZone &zone) = 0;
    virtual void removeZone(const QString &id) = 0;
    virtual void layoutZone(const QString &id) = 0;
};

// 对位 editorBrowser.ts:143 IContentWidgetPosition。
struct IContentWidgetPosition
{
    std::optional<core::Position> position;
    std::optional<core::Position> secondaryPosition;
    QList<ContentWidgetPositionPreference> preference;
    std::optional<int> positionAffinity;
};

// 对位 editorBrowser.ts:223 IContentWidgetRenderedCoordinate。
struct IContentWidgetRenderedCoordinate
{
    int top = 0;
    int left = 0;
};

// 对位 editorBrowser.ts:177 IContentWidget。
class IContentWidget
{
public:
    virtual ~IContentWidget() = default;
    virtual bool allowEditorOverflow() const { return false; }
    virtual bool useDisplayNone() const { return false; }
    virtual bool suppressMouseDown() const { return false; }
    virtual QString getId() const = 0;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual std::optional<IContentWidgetPosition> getPosition() const = 0;
    virtual std::optional<base::IDimension> beforeRender() { return std::nullopt; }
    virtual void afterRender(std::optional<ContentWidgetPositionPreference>,
                             std::optional<IContentWidgetRenderedCoordinate>)
    {
    }
};

// 对位 editorBrowser.ts:259 IOverlayWidgetPositionCoordinates。
struct IOverlayWidgetPositionCoordinates
{
    int top = 0;
    int left = 0;
};

// 对位 editorBrowser.ts:275 IOverlayWidgetPosition。
struct IOverlayWidgetPosition
{
    std::variant<int, IOverlayWidgetPositionCoordinates> preference;
    std::optional<int> stackOrdinal;
};

// 对位 editorBrowser.ts:290 IOverlayWidget。
class IOverlayWidget
{
public:
    virtual ~IOverlayWidget() = default;
    virtual foundation::Event<void> onDidLayout() const { return foundation::eventNoneVoid(); }
    virtual bool allowEditorOverflow() const { return false; }
    virtual QString getId() const = 0;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual std::optional<IOverlayWidgetPosition> getPosition() const = 0;
    virtual std::optional<int> getMinContentWidthInPx() const { return std::nullopt; }
};

// 对位 editorBrowser.ts:339 IGlyphMarginWidgetPosition。
struct IGlyphMarginWidgetPosition
{
    int lane = 0;
    int zIndex = 0;
    core::Range range;
};

// 对位 editorBrowser.ts:321 IGlyphMarginWidget。
class IGlyphMarginWidget
{
public:
    virtual ~IGlyphMarginWidget() = default;
    virtual QString getId() const = 0;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual IGlyphMarginWidgetPosition getPosition() const = 0;
};

// 对位 editorBrowser.ts:570 IOverviewRuler。
class IOverviewRuler
{
public:
    virtual ~IOverviewRuler() = default;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual void dispose() {}
    virtual void setZones(const QVariantList &zones) { Q_UNUSED(zones); }
    virtual void setLayout(const QVariant &position) { Q_UNUSED(position); }
};

// 对位 editorBrowser.ts:581 IEditorAriaOptions。
struct IEditorAriaOptions
{
    std::optional<QString> activeDescendant;
    std::optional<QString> role;
};

// 对位 editorBrowser.ts:548 IPasteEvent。
struct IPasteEvent
{
    core::Range range;
    std::optional<QString> languageId;
    QVariant clipboardEvent;
};

// 对位 editorBrowser.ts:557 PastePayload。
struct PastePayload
{
    QString text;
    bool pasteOnNewLine = false;
    QVariant multicursorText;
    std::optional<QString> mode;
    std::optional<bool> isBlock;
    QVariant clipboardEvent;
};

// ==================== MouseTarget 体系（对位 editorBrowser.ts:416-543） ====================

// 对位 editorBrowser.ts:416 IBaseMouseTarget。
struct IBaseMouseTarget
{
    QVariant element;
    std::optional<core::Position> position;
    int mouseColumn = 0;
    std::optional<core::Range> range;
    MouseTargetType type = MouseTargetType::UNKNOWN;
};

// 各具体 target 共享 IBaseMouseTarget 字段，按基准以 detail 类型与 type 区分。
// 对位 IMouseTargetUnknown / IMouseTargetTextarea / IMouseTargetMargin / IMouseTargetViewZone /
// IMouseTargetContentText / IMouseTargetContentEmpty / IMouseTargetContentWidget /
// IMouseTargetOverlayWidget / IMouseTargetScrollbar / IMouseTargetOverviewRuler /
// IMouseTargetOutsideEditor。
struct IMouseTargetUnknown : IBaseMouseTarget
{
};
struct IMouseTargetTextarea : IBaseMouseTarget
{
};

// 对位 editorBrowser.ts:442 IMouseTargetMarginData。
struct IMouseTargetMarginData
{
    bool isAfterLines = false;
    int glyphMarginLeft = 0;
    int glyphMarginWidth = 0;
    int glyphMarginLane = 0;
    int lineNumbersWidth = 0;
    int offsetX = 0;
};
struct IMouseTargetMargin : IBaseMouseTarget
{
    IMouseTargetMarginData detail;
};

// 对位 editorBrowser.ts:456 IMouseTargetViewZoneData。
struct IMouseTargetViewZoneData
{
    QString viewZoneId;
    std::optional<core::Position> positionBefore;
    std::optional<core::Position> positionAfter;
    core::Position position;
    int afterLineNumber = 0;
};
struct IMouseTargetViewZone : IBaseMouseTarget
{
    IMouseTargetViewZoneData detail;
};

// 对位 editorBrowser.ts:469 IMouseTargetContentTextData。
struct IMouseTargetContentTextData
{
    bool mightBeForeignElement = false;
    QVariant injectedText;
};
struct IMouseTargetContentText : IBaseMouseTarget
{
    IMouseTargetContentTextData detail;
};

// 对位 editorBrowser.ts:482 IMouseTargetContentEmptyData。
struct IMouseTargetContentEmptyData
{
    bool isAfterLines = false;
    std::optional<int> horizontalDistanceToText;
};
struct IMouseTargetContentEmpty : IBaseMouseTarget
{
    IMouseTargetContentEmptyData detail;
};

struct IMouseTargetContentWidget : IBaseMouseTarget
{
    QString detail;
};
struct IMouseTargetOverlayWidget : IBaseMouseTarget
{
    QString detail;
};
struct IMouseTargetScrollbar : IBaseMouseTarget
{
};
struct IMouseTargetOverviewRuler : IBaseMouseTarget
{
};

// 对位 editorBrowser.ts:512 IMouseTargetOutsideEditor。
struct IMouseTargetOutsideEditor : IBaseMouseTarget
{
    QString outsidePosition;
    int outsideDistance = 0;
};

// 对位 editorBrowser.ts:520 IMouseTarget（联合，用 variant 忠实承载）。
using IMouseTarget = std::variant<IMouseTargetUnknown, IMouseTargetTextarea, IMouseTargetMargin, IMouseTargetViewZone,
                                  IMouseTargetContentText, IMouseTargetContentEmpty, IMouseTargetContentWidget,
                                  IMouseTargetOverlayWidget, IMouseTargetScrollbar, IMouseTargetOverviewRuler,
                                  IMouseTargetOutsideEditor>;

// 对位 editorBrowser.ts:536 IEditorMouseEvent / :540 IPartialEditorMouseEvent。
struct IEditorMouseEvent
{
    QVariant event;
    IMouseTarget target;
};
struct IPartialEditorMouseEvent
{
    QVariant event;
    std::optional<IMouseTarget> target;
};

// 对位 editorBrowser.ts:586 IDiffEditorConstructionOptions。
struct IDiffEditorConstructionOptions
{
    QVariant overflowWidgetsDomNode;
    std::optional<QString> originalAriaLabel;
    std::optional<QString> modifiedAriaLabel;
};

// 对位 editorBrowser.ts:1286 IActiveCodeEditor extends ICodeEditor：
// 激活态特化，覆写 getModel() 为非空 ITextModel、getSelection()/saveViewState() 为非空，
// 并补齐 getPosition()/getSelections()/getDomNode()/getLineDecorations() 等。
class IActiveCodeEditor : public ICodeEditor
{
public:
    ~IActiveCodeEditor() override = default;
    // 对位 getPosition(): Position（editorBrowser.ts:1290）。
    virtual core::Position getPosition() const = 0;
    // 对位 getSelection(): Selection（:1295），收窄 ICodeEditor::getSelection() 为非空。
    virtual core::Selection getSelection() const = 0;
    // 对位 getSelections(): Selection[]（:1300）。
    virtual QList<core::Selection> getSelections() const = 0;
    // 对位 getModel(): ITextModel（:1310），收窄 ICodeEditor::getModel() 为非空。
    virtual editor::ITextModel *getModel() const = 0;
    // 对位 getDomNode(): HTMLElement（:1325）。
    virtual QVariant getDomNode() const { return QVariant(); }
    // 对位 IActiveCodeEditor.changeDecorations<T>(callback): T（editorBrowser.ts:1343）。
    // 基准归 IActiveCodeEditor（非 ICodeEditor）：仅激活态编辑器可批量改装饰。
    // C++ 承载：回调经 IModelDecorationsChangeAccessor 批量增删；泛型返回值由捕获带回。
    virtual void changeDecorations(const std::function<void(IModelDecorationsChangeAccessor &)> & /*callback*/) {}
};

// 对位 editorBrowser.ts:1358 IDiffEditor。
class IDiffEditor
{
public:
    virtual ~IDiffEditor() = default;
    // 对位基准 IDiffEditor extends editorCommon.IEditor 所继承的 IEditor.getId()
    //（editorCommon.ts:239）：同 ICodeEditor，按本仓内联承载惯例补 id 面，供
    // AbstractCodeEditorService 的 diff 编辑器注册表以 id 为键。
    virtual QString getId() const { return {}; }
    // IEditor.getEditorType(): string（editorCommon.ts:245）：diff 编辑器类型判别键。
    virtual QString getEditorType() const { return {}; }
    virtual bool ignoreTrimWhitespace() const { return false; }
    virtual bool renderSideBySide() const { return true; }
    virtual QVariant getOriginalEditor() const = 0;
    virtual QVariant getModifiedEditor() const = 0;
};

// ---- 编辑器类型判别辅助（对位 editorBrowser.ts:1478 isCodeEditor / :1510 getCodeEditor）----
// 基准用 getEditorType() 字符串判别以避免 instanceof；本仓 QString 承载 EditorType 值，逐字对位。
inline bool isCodeEditor(const ICodeEditor *editor)
{
    return editor != nullptr && editor->getEditorType() == EditorType::ICodeEditor;
}

inline bool isDiffEditor(const IDiffEditor *editor)
{
    return editor != nullptr && editor->getEditorType() == EditorType::IDiffEditor;
}

// 对位 getCodeEditor(thing)：code editor 直接返回；diff editor 取 modified 侧。
// 本仓无 composite editor（基准 isCompositeEditor 分支），按基准顺序保留前两支。
inline ICodeEditor *getCodeEditor(ICodeEditor *editor) { return isCodeEditor(editor) ? editor : nullptr; }

// 对位 getCodeEditor 的 diff 分支（editorBrowser.ts:1514）：取 getModifiedEditor()。
// IDiffEditor::getModifiedEditor() 在本仓以 QVariant 承载，故按 QObject* 取出后收窄。
inline ICodeEditor *getCodeEditor(IDiffEditor *editor)
{
    if (!isDiffEditor(editor))
        return nullptr;
    auto *modified = editor->getModifiedEditor().value<QObject *>();
    return dynamic_cast<ICodeEditor *>(modified);
}

} // namespace nextpilot::plotscope::editor

#include <QObject>
Q_DECLARE_INTERFACE(nextpilot::plotscope::editor::ICodeEditor, "nextpilot.ps.ICodeEditor/1.0")
Q_DECLARE_INTERFACE(nextpilot::plotscope::editor::IActiveCodeEditor, "nextpilot.ps.IActiveCodeEditor/1.0")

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
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"
#include "editor/common/viewModel.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <QByteArray>
#include <QList>
#include <QString>
#include <QVariant>

#include <functional>
#include <memory>
#include <optional>
#include <variant>

namespace nextpilot::plotscope::editor {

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
    // gotoLine：把光标移到 1 基行号（对位 revealLine）。默认无操作。
    virtual void revealLine(int) {}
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

    // 对位 ICodeEditor.onDidChangeCursorPosition: Event<ICursorPositionChangedEvent>。
    // C++ 承载：回调 + IDisposable 句柄（语言差异，同 IConfigurationService.onDidChangeConfiguration）。
    // 无事件源的替身实现返回空句柄，调用方按"不订阅"处理。
    virtual std::unique_ptr<base::IDisposable> onDidChangeCursorPosition(std::function<void()> listener)
    {
        (void)listener;
        return nullptr;
    }
};

// 对位 ICodeEditorService：取聚焦/激活的代码编辑器（视图层，区别于文件级 IEditorService）。
class ICodeEditorService
{
public:
    virtual ~ICodeEditorService() = default;

    // 对位 getFocusedCodeEditor()：当前键盘聚焦的代码编辑器。
    virtual ICodeEditor *getFocusedCodeEditor() const = 0;
    // 对位 getActiveCodeEditor()：当前激活组的代码编辑器（无聚焦时回退）。
    virtual ICodeEditor *getActiveCodeEditor() const = 0;

    // 对位 onDidActiveCodeEditorChange: Event<ICodeEditor | null>（codeEditorService.ts:44）。
    // 激活编辑器（含激活组切换、页签切换、组内清空）变化即通知；回调参数为新的活动编辑器。
    virtual std::unique_ptr<base::IDisposable> onDidActiveCodeEditorChange(std::function<void(ICodeEditor *)> listener)
    {
        (void)listener;
        return nullptr;
    }
};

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
};

// 对位 editorBrowser.ts:1358 IDiffEditor。
class IDiffEditor
{
public:
    virtual ~IDiffEditor() = default;
    virtual bool ignoreTrimWhitespace() const { return false; }
    virtual bool renderSideBySide() const { return true; }
    virtual QVariant getOriginalEditor() const = 0;
    virtual QVariant getModifiedEditor() const = 0;
};

} // namespace nextpilot::plotscope::editor

#include <QObject>
Q_DECLARE_INTERFACE(nextpilot::plotscope::editor::ICodeEditor, "nextpilot.ps.ICodeEditor/1.0")

namespace nextpilot::plotscope::editor {
namespace Extensions {
// 对位 VSCode codeEditorService.ts 中 ICodeEditorService 的服务标识。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<ICodeEditorService> CodeEditorService{
    "codeEditorService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::editor

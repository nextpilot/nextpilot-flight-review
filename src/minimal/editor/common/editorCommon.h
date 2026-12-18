#pragma once

// 对位 VSCode src/vs/editor/common/editorCommon.ts 的 Handler / TypePayload /
// ReplacePreviousCharPayload（本仓只落 Handler，payload 由 QVariantMap 承载）。
// C++ 承载：const enum 的字符串值 → 一组 QString 常量（值逐字对齐，不做大小写/前缀改造）。
//   Handler.CompositionStart       = 'compositionStart'（editorCommon.ts:751）
//   Handler.CompositionEnd         = 'compositionEnd'
//   Handler.Type                   = 'type'
//   Handler.ReplacePreviousChar    = 'replacePreviousChar'
//   Handler.CompositionType        = 'compositionType'
//   Handler.Paste                  = 'paste'
//   Handler.Cut                    = 'cut'

#include <QList>
#include <QString>

#include <optional>
#include <variant>

#include "base/common/lifecycle.h"
#include "editor/common/core/selection.h"
#include "editor/common/model.h"
#include "editor/common/textModelEvents.h"

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 Handler（editorCommon.ts:750）：ICodeEditor.trigger 的 handlerId 取值集合。
namespace Handler {
inline const QString CompositionStart = QStringLiteral("compositionStart");
inline const QString CompositionEnd = QStringLiteral("compositionEnd");
inline const QString Type = QStringLiteral("type");
inline const QString ReplacePreviousChar = QStringLiteral("replacePreviousChar");
inline const QString CompositionType = QStringLiteral("compositionType");
inline const QString Paste = QStringLiteral("paste");
inline const QString Cut = QStringLiteral("cut");
} // namespace Handler

// ===== editorCommon.ts 契约类型（接口 → 具名 struct / class）=====

// 对位 editorCommon.ts :178 ICursorState。
struct ICursorState
{
    bool inSelectionMode = false;
    core::Position selectionStart;
    core::Position position;
};

// 对位 editorCommon.ts :186 IViewState。
struct IViewState
{
    int scrollTop = 0;
    int scrollTopWithoutViewZones = 0;
    int scrollLeft = 0;
    core::Position firstPosition;
    int firstPositionDeltaTop = 0;
};

// 对位 ICodeEditorViewState（editorCommon.ts:198）：编辑器视口快照。
struct ICodeEditorViewState
{
    QList<ICursorState> cursorState;
    IViewState viewState;
};

// 对位 editorCommon.ts :206 IDiffEditorViewState。
struct IDiffEditorViewState
{
    ICodeEditorViewState *original = nullptr;
    ICodeEditorViewState *modified = nullptr;
};

// 对位 editorCommon.ts :214 `type IEditorViewState = ICodeEditorViewState | IDiffEditorViewState`。
using IEditorViewState = std::variant<ICodeEditorViewState, IDiffEditorViewState>;

// 对位 editorCommon.ts :97 IDiffEditorModel。
struct IDiffEditorModel
{
    ITextModel *original = nullptr;
    ITextModel *modified = nullptr;
};

// 对位 editorCommon.ts :173 `type IEditorModel = ITextModel | IDiffEditorModel | IDiffEditorViewModel`。
// 载体差异：IDiffEditorViewModel 以 ITextModel* 占位（本仓无独立 ViewModel 类型）。
using IEditorModel = std::variant<ITextModel *, IDiffEditorModel *>;

// 对位 editorCommon.ts :54 ICursorStateComputerData。
class ICursorStateComputerData
{
public:
    virtual ~ICursorStateComputerData() = default;
    virtual QList<IValidEditOperation> getInverseEditOperations() const { return {}; }
    virtual core::Selection getTrackedSelection(const QString &id) const
    {
        Q_UNUSED(id);
        return {};
    }
};

// 对位 editorCommon.ts :23 IEditOperationBuilder。
class IEditOperationBuilder
{
public:
    virtual ~IEditOperationBuilder() = default;
    virtual void addEditOperation(const core::Range &range, const QString &text, bool forceMoveMarkers = false)
    {
        Q_UNUSED(range);
        Q_UNUSED(text);
        Q_UNUSED(forceMoveMarkers);
    }
    virtual void addTrackedEditOperation(const core::Range &range, const QString &text, bool forceMoveMarkers = false)
    {
        Q_UNUSED(range);
        Q_UNUSED(text);
        Q_UNUSED(forceMoveMarkers);
    }
    virtual void trackSelection(const core::Selection &selection, bool trackPreviousOnEmpty = false)
    {
        Q_UNUSED(selection);
        Q_UNUSED(trackPreviousOnEmpty);
    }
};

// 对位 editorCommon.ts :117 IModelChangedEvent。
struct IModelChangedEvent
{
    QString oldModelUrl;
    QString newModelUrl;
};

// 对位 editorCommon.ts :130 IScrollEvent。
struct IScrollEvent
{
    int scrollTop = 0;
    int scrollLeft = 0;
    int scrollWidth = 0;
    int scrollHeight = 0;
    bool scrollTopChanged = false;
    bool scrollLeftChanged = false;
    bool scrollWidthChanged = false;
    bool scrollHeightChanged = false;
};

// 对位 editorCommon.ts :142 IContentSizeChangedEvent。
struct IContentSizeChangedEvent
{
    int contentWidth = 0;
    int contentHeight = 0;
    bool contentWidthChanged = false;
    bool contentHeightChanged = false;
};

// 对位 editorCommon.ts :153 ITriggerEditorOperationEvent。
struct ITriggerEditorOperationEvent
{
    QString source;
    QString handlerId;
};

// 对位 editorCommon.ts :159 INewScrollPosition。
struct INewScrollPosition
{
    std::optional<int> scrollLeft;
    std::optional<int> scrollTop;
};

// 对位 editorCommon.ts :763 TypePayload。
struct TypePayload
{
    QString text;
};
// 对位 editorCommon.ts :770 ReplacePreviousCharPayload。
struct ReplacePreviousCharPayload
{
    QString text;
    int replaceCharCnt = 0;
};
// 对位 editorCommon.ts :778 CompositionTypePayload。
struct CompositionTypePayload
{
    QString text;
    int replacePrevCharCnt = 0;
    int replaceNextCharCnt = 0;
    int positionDelta = 0;
};

// 对位 ScrollType（editorCommon.ts:216）：revealRange 等滚动动作的平滑度。
// 基准是 const enum，取值按声明顺序；本仓只区分平滑与立即两档。
enum class ScrollType
{
    Smooth = 0,
    Immediate = 1
};

// ===== 装饰渲染选项契约（editorCommon.ts :619-745，string 样式字段对齐）=====

// 对位 editorCommon.ts :619 IThemeDecorationRenderOptions。
struct IThemeDecorationRenderOptions
{
    QString backgroundColor;
    QString outline;
    QString outlineColor;
    QString outlineStyle;
    QString outlineWidth;
    QString border;
    QString borderColor;
    QString borderRadius;
    QString borderSpacing;
    QString borderStyle;
    QString borderWidth;
    QString fontStyle;
    QString fontWeight;
    QString fontFamily;
    QString fontSize;
    double lineHeight = 0.0;
    QString textDecoration;
    QString cursor;
    QString color;
    QString opacity;
    QString letterSpacing;
    QString gutterIconPath;
    QString gutterIconSize;
    QString overviewRulerColor;
};

// 对位 editorCommon.ts :698 IDecorationRenderOptions extends IThemeDecorationRenderOptions。
struct IDecorationRenderOptions : IThemeDecorationRenderOptions
{
    bool isWholeLine = false;
    TrackedRangeStickiness rangeBehavior = TrackedRangeStickiness::AlwaysGrowsWhenTypingAtEdges;
    OverviewRulerLane overviewRulerLane = OverviewRulerLane::Full;
    std::optional<IThemeDecorationRenderOptions> light;
    std::optional<IThemeDecorationRenderOptions> dark;
};

// 对位 editorCommon.ts :672 IContentDecorationRenderOptions。
struct IContentDecorationRenderOptions
{
    QString contentText;
    QString contentIconPath;
    QString border;
    QString borderColor;
    QString borderRadius;
    QString fontStyle;
    QString fontWeight;
    QString fontSize;
    QString fontFamily;
    QString textDecoration;
    QString color;
    QString backgroundColor;
    QString opacity;
    QString verticalAlign;
    QString margin;
    QString padding;
    QString width;
    QString height;
};

// 对位 editorCommon.ts :710 IThemeDecorationInstanceRenderOptions。
struct IThemeDecorationInstanceRenderOptions
{
    std::optional<IContentDecorationRenderOptions> before;
    std::optional<IContentDecorationRenderOptions> after;
};

// 对位 editorCommon.ts :724 IDecorationInstanceRenderOptions extends IThemeDecorationInstanceRenderOptions。
struct IDecorationInstanceRenderOptions : IThemeDecorationInstanceRenderOptions
{
    std::optional<IThemeDecorationInstanceRenderOptions> light;
    std::optional<IThemeDecorationInstanceRenderOptions> dark;
};

// 对位 editorCommon.ts :732 IDecorationOptions。
// 重名异义：model.ts :95 已有同名 IDecorationOptions（编辑器自动装饰项），此处为手动
// 装饰选项（range/hoverMessage/renderOptions），按铁律放 editorcommon namespace。
namespace editorcommon {
struct IDecorationOptions
{
    core::Range range;
    QString hoverMessage;
    std::optional<IDecorationInstanceRenderOptions> renderOptions;
};
} // namespace editorcommon

// ===== 编辑器核心契约接口 =====

// 对位 editorCommon.ts :70 ICommand。
class ICommand
{
public:
    virtual ~ICommand() = default;
    virtual void getEditOperations(ITextModel *model, IEditOperationBuilder &builder)
    {
        Q_UNUSED(model);
        Q_UNUSED(builder);
    }
    virtual ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper)
    {
        Q_UNUSED(model);
        Q_UNUSED(helper);
        return {};
    }
    bool insertsAutoWhitespace = false;
};

// 对位 editorCommon.ts :164 IEditorAction。
class IEditorAction
{
public:
    virtual ~IEditorAction() = default;
    QString id;
    QString label;
    QString alias;
    virtual bool isSupported() const { return true; }
    virtual void run() {}
};

// 对位 editorCommon.ts:741 EditorType 常量对象：isCodeEditor 用字符串判别编辑器种类，
// 避免 instanceof（基准原注）。本仓 QString 承载，值与基准逐字一致。
struct EditorType
{
    static inline const QString ICodeEditor = QStringLiteral("vs.editor.ICodeEditor");
    static inline const QString IDiffEditor = QStringLiteral("vs.editor.IDiffEditor");
};

// 对位 editorCommon.ts :224 IEditor（编辑器基础契约，核心方法面）。
class IEditor
{
public:
    virtual ~IEditor() = default;
    virtual QString getId() const { return {}; }
    virtual QString getEditorType() const { return {}; }
    virtual void focus() {}
    virtual QList<IEditorAction *> getSupportedActions() const { return {}; }
};

// 对位 editorCommon.ts :506 IDiffEditor extends IEditor。
// 重名异义：editorBrowser.ts:1358 已有同名 IDiffEditor（贡献接口），此处为编辑器核心
// 模型接口，按铁律放 editorcommon namespace。
namespace editorcommon {
class IDiffEditor : public IEditor
{
public:
    virtual IDiffEditorModel *getModel() const { return nullptr; }
    virtual IEditor *getOriginalEditor() const { return nullptr; }
    virtual IEditor *getModifiedEditor() const { return nullptr; }
};

// 对位 editorCommon.ts :101 IDiffEditorViewModel extends IDisposable。
class IDiffEditorViewModel : public base::IDisposable
{
public:
    virtual const IDiffEditorModel &model() const = 0;
};
} // namespace editorcommon

// 对位 editorCommon.ts :527 ICompositeCodeEditor。
class ICompositeCodeEditor
{
public:
    virtual ~ICompositeCodeEditor() = default;
    virtual IEditor *getEditor() const { return nullptr; }
};

// 对位 editorCommon.ts :602 IDiffEditorContribution。
class IDiffEditorContribution
{
public:
    virtual ~IDiffEditorContribution() = default;
    virtual void dispose() {}
};

// 对位 editorCommon.ts :544 IEditorDecorationsCollection：一批装饰的句柄。
// set/append 返回新装饰 id 列表（基准 readonly IModelDeltaDecoration[]）；clear 清空本集合。
// 语言差异（逐条登记）：
//   - `readonly onDidChange: Event<IModelDecorationsChangedEvent>` → 与全仓事件一致，承载为
//     返回 disposable 的订阅函数；
//   - `length` 取属性语法 → `length()`（C++ 无属性访问器语义）。
class IEditorDecorationsCollection
{
public:
    virtual ~IEditorDecorationsCollection() = default;
    // 非本集合的 set/clear 引起的装饰变化也在此发（基准注释语义）。
    virtual std::unique_ptr<base::IDisposable>
    onDidChange(std::function<void(const textModelEvents::IModelDecorationsChangedEvent &)> listener) = 0;
    virtual int length() const = 0;
    virtual std::optional<core::Range> getRange(int index) const = 0;
    virtual QList<core::Range> getRanges() const = 0;
    virtual bool has(const IModelDecoration &decoration) const = 0;
    virtual QStringList set(const QList<IModelDeltaDecoration> &newDecorations) = 0;
    virtual QStringList append(const QList<IModelDeltaDecoration> &newDecorations) = 0;
    virtual void clear() = 0;
};

// 对位 IEditorContribution（editorCommon.ts:583）：编辑器贡献生命周期契约——
// 贡献的生命周期绑定到具体编辑器实例，随编辑器销毁/切换文档而终结。
// 基准由 Disposable 基类承载 dispose；C++ 承载为纯虚契约，各贡献实现真实清理。
class IEditorContribution
{
public:
    virtual ~IEditorContribution() = default;
    // 对位 dispose()（editorCommon.ts:587）：撤销订阅、清装饰、置空宿主引用。幂等。
    virtual void dispose() = 0;
};

} // namespace nextpilot::plotscope::editor

#pragma once

// 对位 VSCode `vs/workbench/common/editor.ts`（1.148.0）的 C++ 唯一承载头。
// 基准 editor.ts 的顶层契约一律落在本文件：默认编辑器身份（:39 DEFAULT_EDITOR_ASSOCIATION）
// 与顶层枚举/选项结构；不再散居 editorGroupModel.h / editorInput.h / workingCopyService.h。
//
// 对位 VSCode `vs/workbench/common/editor.ts:39` 的 DEFAULT_EDITOR_ASSOCIATION：
// 默认（内置文本）编辑器的静态身份三字段，逐字对齐基准 id / displayName / providerDisplayName。
// 本仓 Scintilla 文本编辑器即默认编辑器，注册 id 即本常量的 id（"default"）。
// 模块内所有默认编辑器身份判断一律引用本常量，不散落字符串字面量。

#include <QString>
#include <QVariantMap>

#include <optional>

namespace nextpilot::plotscope::workbench {

struct DefaultEditorAssociationInfo
{
    const char *id;
    const char *displayName;
    const char *providerDisplayName;
};

inline constexpr DefaultEditorAssociationInfo DEFAULT_EDITOR_ASSOCIATION = {
    "default",
    "Text Editor",
    "Built-in",
};

// 对位基准 editor.ts:713 const enum SaveReason：保存原因。
// 逐字对齐基准枚举值 1-4（EXPLICIT 用户显式、AUTO 定时自动、FOCUS_CHANGE 焦点切换、WINDOW_CHANGE 窗口切换）。
enum class SaveReason
{
    Explicit = 1,
    Auto = 2,
    FocusChange = 3,
    WindowChange = 4
};

// 对位基准 editor.ts:736 SaveSource = string：保存请求来源（基准为字符串，C++ 以 QString 承载）。
using SaveSource = QString;

// 对位基准 EditorInputCapabilities（vs/workbench/common/editor.ts:822）：位标志，
// 数值与基准逐位一致（Readonly=1<<1、Untitled=1<<2 …… ProvidesTitle=1<<14）。
// 只列全量枚举，生产实现目前只用到 Readonly/Untitled；其余位为 1:1 预留，不自创。
enum class EditorInputCapabilities : int
{
    None = 0,
    Readonly = 1 << 1,
    Untitled = 1 << 2,
    Singleton = 1 << 3,
    RequiresTrust = 1 << 4,
    CanSplitInGroup = 1 << 5,
    ForceDescription = 1 << 6,
    CanDropIntoEditor = 1 << 7,
    MultipleEditors = 1 << 8,
    Scratchpad = 1 << 9,
    ForceReveal = 1 << 10,
    RequiresModal = 1 << 11,
    ExcludeFromEditorLimit = 1 << 12,
    CannotClose = 1 << 13,
    ProvidesTitle = 1 << 14,
};

// 以 static_cast 判定位标志，不定义 operator|/&：手写运算符会参与 ADS DockWidgetArea
// 的重载解析（Q_DECLARE_FLAGS 的 operator| 在全局），导致 int→DockWidgetArea 编译错误。
// 生产只返回单个标志，无需组合能力位。
inline bool hasCapability(EditorInputCapabilities caps, EditorInputCapabilities flag)
{
    const int c = static_cast<int>(caps);
    const int f = static_cast<int>(flag);
    return f == 0 ? c == 0 : (c & f) != 0;
}

// 对位基准 editor.ts:1185 enum EditorCloseContext（枚举值逐项一致）。
enum class EditorCloseContext
{
    Unknown, // 基准 UNKNOWN：显式用户手势等无特定上下文
    Replace, // 基准 REPLACE：被另一个编辑器替换掉
    Move,    // 基准 MOVE：被移到别的组
    Unpin,   // 基准 UNPIN：另一个编辑器转为预览，本编辑器原为预览
};

// 对位基准 editor.ts:1266 const enum GroupModelChangeKind（枚举值逐项、顺序一致）。
enum class GroupModelChangeKind
{
    GroupActive,
    GroupIndex,
    GroupLabel,
    GroupLocked,
    EditorsSelection,
    EditorOpen,
    EditorClose,
    EditorMove,
    EditorActive,
    EditorLabel,
    EditorCapabilities,
    EditorPin,
    EditorTransient,
    EditorSticky,
    EditorDirty,
    EditorWillDispose,
};

// 对位基准 editor.ts:1371 SideBySideEditor（本仓无 SideBySideEditorInput，签章保留）。
enum class SideBySideEditor
{
    Primary = 1,
    Secondary = 2,
    Both = 3,
    Any = 4,
};

// 对位基准 editor.ts:1393 IMatchEditorOptions（editorGroupModel.ts 的匹配入参）。
// 基准 supportSideBySide 形参是 SideBySideEditor.ANY | .BOTH 联合，C++ 用 optional 承载
// 「未指定」，取值只在 Any/Both 上由匹配实现判定。
struct IMatchEditorOptions
{
    bool strictEquals = false;
    std::optional<SideBySideEditor> supportSideBySide;
};

// 对位基准 editor.ts:88 IEditorPane（extends IComposite）：编辑器页签的身份与视图状态。
// 基准还声明 layout()/setVisible()/setInput()/clearInput()/create() 等 IComposite 面，本仓编辑器
// 视图是 QWidget（layout 由 Qt 承载、输入由 EditorPaneDescriptor::instantiate 注入），故只保留
// 身份与 viewState 三方法；未对位的 IComposite 面如实记为未实现，不虚标已对齐。
class IEditorPane
{
public:
    virtual ~IEditorPane() = default;
    virtual QString getId() const = 0;
    virtual QVariantMap getViewState() const { return {}; }
    virtual void setViewState(const QVariantMap &) {}
};

// 对位基准 editor.ts:1264 `type GroupIdentifier = number`：编辑器组的数字身份。
using GroupIdentifier = int;

// 对位基准 editor.ts:1736 const enum EditorsOrder（读取顺序）。
enum class EditorsOrder
{
    MostRecentlyActive, // 基准 MOST_RECENTLY_ACTIVE：读 mru，最近激活优先
    Sequential          // 基准 SEQUENTIAL：读 editors，顺序
};

} // namespace nextpilot::plotscope::workbench

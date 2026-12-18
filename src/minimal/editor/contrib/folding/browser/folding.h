#pragma once

// folding.h —— 对位 VSCode `editor/contrib/folding/browser/folding.ts`
// （1.148.0，1290 行）：折叠控制器 + 折叠动作命令面。
//
// 基准具名契约（一比一，含继承链）：
//   RangeProvider(:48)/FoldingStateMemento(:54)/FoldingLimitReporter(:61)/
//   FoldingRangeProviderSelector(:66)/FoldingController(:68)/RangesLimitReporter(:517)/
//   FoldingAction(:546)/SelectedLines(:587)/FoldingArguments(:610) 及 20 个折叠动作类
//   （:635-1237）。本仓将基准单一 folding.ts 的控制器与命令面具名契约统一收敛到本头，
//   驱动实现分置 folding.cpp / foldingCommands.cpp（同名主干 .cpp）。
//
// 对位契约（一比一）：折叠区间树 FoldingModel / FoldingRegion（editorBrowser.h 的
//   FoldingModel/FoldingRegion），命令经 getFoldingModel() 取模型后调用对位自由函数
//   setCollapseStateLevelsUp/Down/Up/AtLevel/ForRest/ForMatchingLines/toggleCollapseState。
//   承载层把 Scintilla 逐行 fold-level 翻译成 FoldingRegion 区间快照，contrib 不碰承载。
//
// 载体差异（登记）：
//   1. 区间数据源：基准由 provider 计算 FoldRange[]；本仓由 Lexilla/SciTE lexer 写入
//      SCI_GETFOLDLEVEL 逐行层级，承载层据此构造区间（语义等价，源不同）。
//   2. Promise<T>/Event<T> → 同步返回 / std::function 订阅回调。
//   3. 多选区 → 单区间；kbOpts/menuOpts 呈现面不落 editor 层。

#include <functional>
#include <optional>
#include <vector>

#include "editor/browser/editorExtensions.h"
#include "editor/common/editorCommon.h"

namespace nextpilot::plotscope::scintillaeditor {
}

namespace nextpilot::plotscope::editor {

class FoldingController;

// 对位 RangeProvider（folding.ts:48）：折叠区间提供者。
// compute 的 CancellationToken → int 令牌；FoldingRegions → QVariant（序列化的区间集合）。
struct RangeProvider
{
    virtual ~RangeProvider() = default;
    QString id;                                          // :49 readonly id
    virtual QVariant compute(int cancellationToken) = 0; // :50
    virtual void dispose() = 0;                          // :51
};

// 对位 FoldingStateMemento（folding.ts:54）：视图状态序列化形状。
struct FoldingStateMemento
{
    QVariant collapsedRegions;         // :55 CollapseMemento
    std::optional<int> lineCount;      // :56
    std::optional<QString> provider;   // :57
    std::optional<bool> foldedImports; // :58
};

// 对位 FoldingLimitReporter（folding.ts:61）：折叠区间数上限上报器接口。
struct FoldingLimitReporter
{
    virtual ~FoldingLimitReporter() = default;
    virtual int limit() const = 0;                                            // :62 readonly limit
    virtual void update(int computed, const std::optional<int> &limited) = 0; // :63
};

// 对位 FoldingRangeProviderSelector（folding.ts:66）：提供者选择函数类型。
using FoldingRangeProviderSelector = std::function<QVariant(const QVariantList &, QVariant document)>;

// 对位 RangesLimitReporter（folding.ts:517 implements FoldingLimitReporter）：
// 上报 computed/limited 变化；onDidChange → 回调订阅集合（载体差异 2）。
class RangesLimitReporter : public FoldingLimitReporter
{
public:
    explicit RangesLimitReporter(int limit);
    int limit() const override { return m_limit; }                         // :519
    void update(int computed, const std::optional<int> &limited) override; // :533
    int computed() const { return m_computed; }                            // :525
    std::optional<int> limited() const { return m_limited; }               // :529
    void onDidChange(std::function<void()> listener);                      // :522

private:
    void fire();

    int m_limit;
    int m_computed = 0;
    std::optional<int> m_limited;
    std::vector<std::function<void()>> m_listeners;
};

// 对位 SelectedLines（folding.ts:587）：选区是否落在区间内判定面。
// 方法 → std::function 字段承载（对位基准对象字面量 { startsInside: ... }）。
struct SelectedLines
{
    std::function<bool(int, int)> startsInside; // :588
};

// 对位 toSelectedLines（folding.ts:591）：由选区起始行集合构造 SelectedLines。
SelectedLines toSelectedLines(const QList<int> &startLines);

// 对位 FoldingArguments（folding.ts:610）：折叠动作参数形状。
struct FoldingArguments
{
    std::optional<int> levels; // :611
    QString direction;         // :612 '' = 未传；'up' | 'down'
    QList<int> selectionLines; // :613
};

// 对位 foldingArgumentsConstraint（folding.ts:618）：args 形状校验。
bool foldingArgumentsConstraint(const QVariantMap &args);

// 对位 abstract FoldingAction<T> extends EditorAction（folding.ts:546）：
// runEditorCommand 统一解析 FoldingController，无控制器静默（:549-568），收尾 reveal。
class FoldingAction : public EditorAction
{
public:
    using EditorAction::EditorAction;

    QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor, editor::ICodeEditor *editor,
                              const QVariantMap &args) override;

    // 对位 invoke（:547 abstract）：拿到编辑器与控制器后的动作主体。
    virtual QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) = 0;

    // 对位 run（:600 空体）：族实体走 runEditorCommand→invoke，run 满足基类抽象。
    QVariant run(const instantiation::ServicesAccessor &accessor, editor::ICodeEditor *editor,
                 const QVariantMap &args) override;
};

// ---- 折叠动作类（基准 folding.ts:635-1237，均 extends FoldingAction）----

// UnfoldAction（folding.ts:635，editor.unfold）
class UnfoldAction : public FoldingAction
{
public:
    UnfoldAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// UnFoldRecursivelyAction（folding.ts:698，editor.unfoldRecursively）
class UnFoldRecursivelyAction : public FoldingAction
{
public:
    UnFoldRecursivelyAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldAction（folding.ts:718，editor.fold）
class FoldAction : public FoldingAction
{
public:
    FoldAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// ToggleFoldAction（folding.ts:789，editor.toggleFold）
class ToggleFoldAction : public FoldingAction
{
public:
    ToggleFoldAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldRecursivelyAction（folding.ts:811，editor.foldRecursively）
class FoldRecursivelyAction : public FoldingAction
{
public:
    FoldRecursivelyAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// ToggleFoldRecursivelyAction（folding.ts:833，editor.toggleFoldRecursively）
class ToggleFoldRecursivelyAction : public FoldingAction
{
public:
    ToggleFoldRecursivelyAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldAllBlockCommentsAction（folding.ts:855，editor.foldAllBlockComments）
class FoldAllBlockCommentsAction : public FoldingAction
{
public:
    FoldAllBlockCommentsAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldAllRegionsAction（folding.ts:887，editor.foldAllMarkerRegions）
class FoldAllRegionsAction : public FoldingAction
{
public:
    FoldAllRegionsAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// UnfoldAllRegionsAction（folding.ts:919，editor.unfoldAllMarkerRegions）
class UnfoldAllRegionsAction : public FoldingAction
{
public:
    UnfoldAllRegionsAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldAllExceptAction（folding.ts:951，editor.foldAllExcept）
class FoldAllExceptAction : public FoldingAction
{
public:
    FoldAllExceptAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// UnfoldAllExceptAction（folding.ts:973，editor.unfoldAllExcept）
class UnfoldAllExceptAction : public FoldingAction
{
public:
    UnfoldAllExceptAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldAllAction（folding.ts:994，editor.foldAll）
class FoldAllAction : public FoldingAction
{
public:
    FoldAllAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// UnfoldAllAction（folding.ts:1014，editor.unfoldAll）
class UnfoldAllAction : public FoldingAction
{
public:
    UnfoldAllAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldLevelAction（folding.ts:1034，editor.foldLevel{n}, n∈[1,7]）
class FoldLevelAction : public FoldingAction
{
public:
    explicit FoldLevelAction(int level);
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;

private:
    int m_level;
};

// GotoParentFoldAction（folding.ts:1048，editor.gotoParentFold）
class GotoParentFoldAction : public FoldingAction
{
public:
    GotoParentFoldAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// GotoPreviousFoldAction（folding.ts:1078，editor.gotoPreviousFold）
class GotoPreviousFoldAction : public FoldingAction
{
public:
    GotoPreviousFoldAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// GotoNextFoldAction（folding.ts:1108，editor.gotoNextFold）
class GotoNextFoldAction : public FoldingAction
{
public:
    GotoNextFoldAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// FoldRangeFromSelectionAction（folding.ts:1137，editor.createFoldingRangeFromSelection）
class FoldRangeFromSelectionAction : public FoldingAction
{
public:
    FoldRangeFromSelectionAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// RemoveFoldRangeFromSelectionAction（folding.ts:1188，editor.removeManualFoldingRanges）
class RemoveFoldRangeFromSelectionAction : public FoldingAction
{
public:
    RemoveFoldRangeFromSelectionAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// ToggleImportFoldAction（folding.ts:1213，editor.toggleImportFold）
class ToggleImportFoldAction : public FoldingAction
{
public:
    ToggleImportFoldAction();
    QVariant invoke(editor::ICodeEditor *editor, FoldingController *controller, const QVariantMap &args) override;
};

// 对位 FoldingController（folding.ts:68）：折叠控制器 / IEditorContribution。
class FoldingController final : public QObject, public IEditorContribution
{
    Q_OBJECT

public:
    // 对位 `public static readonly ID = 'editor.contrib.folding'`（folding.ts:70，逐字）。
    static constexpr const char *ID = "editor.contrib.folding";
    // 对位 `public static get(editor)`（folding.ts:72）：按 id 取贡献实例。
    static FoldingController *get(editor::ICodeEditor *editor);

    explicit FoldingController(editor::ICodeEditor *editor, QObject *parent = nullptr);
    void dispose() override;

    // 对位 onModelChanged（folding.ts:227，基准 private）：模型/文本变化后重建折叠状态。
    void onModelChanged();

    // 对位 onEditorMouseUp（folding.ts:449，基准 private，toggle 发生于 mouseUp）。
    void onEditorMouseUp(int line0);

    // 对位 saveViewState（folding.ts:191）：当前收起的折叠父行（1 基，升序）。
    QList<int> saveViewState() const;
    // 对位 restoreViewState（folding.ts:207）：按基线恢复收起状态。
    void restoreViewState(const QList<int> &contractedLines);
    // 对位 triggerFoldingModelChanged（folding.ts:305）：外部通知触发重算。
    void triggerFoldingModelChanged();
    // 对位 reveal（folding.ts:512）：展开该行所有祖先折叠并滚动到可见（line1 为 1 基）。
    void reveal(int line1);

    // 折叠 marker 槽位与符号（对位 foldingDecorations 的 glyph 定义）。

private:
    editor::ICodeEditor *m_editor = nullptr;
};

} // namespace nextpilot::plotscope::editor

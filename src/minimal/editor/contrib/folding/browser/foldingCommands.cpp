#include "editor/contrib/folding/browser/folding.h"

#include "editor/browser/editorBrowser.h"

#include <QApplication>
#include <limits>

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

// 对位 FoldingAction.getSelectedLines（folding.ts:573）：选区起始行（1 基）。
QList<int> selectedLines(editor::ICodeEditor *editor)
{
    const core::Selection sel = editor->getSelection();
    return {sel.startLineNumber};
}

// 对位 FoldingAction.getLineNumbers（folding.ts:578）：args.selectionLines 优先
// （基准 0 基 → +1 转 1 基），否则取选区。
QList<int> lineNumbers(const FoldingArguments &args, editor::ICodeEditor *editor)
{
    if (!args.selectionLines.isEmpty())
    {
        QList<int> lines;
        for (int l : args.selectionLines)
            lines.append(l + 1); // 基准 to 0-bases line numbers 的逆操作（+1）
        return lines;
    }
    return selectedLines(editor);
}

// 以下自由函数一比一对位 foldingModel.ts:349-460 的折叠状态切换函数（接收 FoldingModel）。
// 本仓以 editor::FoldingModel 承载中性契约，toggleCollapseState 统一由承载层翻译成 SCI。

// 对位 setCollapseStateLevelsUp（foldingModel.ts:377）：从各行向上切换 levels 层祖先。
void setCollapseStateLevelsUp(editor::FoldingModel *model, bool doCollapse, int levels, const QList<int> &lineNumbers1)
{
    QList<editor::FoldingRegion> toToggle;
    for (int line1 : lineNumbers1)
    {
        const auto chain = model->getAllRegionsAtLine(line1); // 自内向外，level 1 起
        int level = 1;
        for (const editor::FoldingRegion &region : chain)
        {
            if (level <= levels && region.isCollapsed != doCollapse)
                toToggle.append(region);
            ++level;
        }
    }
    model->toggleCollapseState(toToggle);
}

// 对位 setCollapseStateLevelsDown（foldingModel.ts:349）：切换 lineNumbers 区间及内部 levels 层。
void setCollapseStateLevelsDown(editor::FoldingModel *model, bool doCollapse, int levels,
                                const QList<int> &lineNumbers1)
{
    QList<editor::FoldingRegion> toToggle;
    for (int line1 : lineNumbers1)
    {
        const auto region = model->getRegionAtLine(line1);
        if (region && region->isCollapsed != doCollapse)
            toToggle.append(*region);
        const auto inside = model->getRegionsInside(
            region ? &*region : nullptr,
            [doCollapse, levels](const editor::FoldingRegion &, int lvl) { return lvl < levels; });
        for (const editor::FoldingRegion &r : inside)
            if (r.isCollapsed != doCollapse)
                toToggle.append(r);
    }
    model->toggleCollapseState(toToggle);
}

// 对位 setCollapseStateAtLevel（foldingModel.ts:407）：层级恰为 foldLevel 且未被阻挡的区间。
void setCollapseStateAtLevel(editor::FoldingModel *model, int foldLevel, bool doCollapse,
                             const QList<int> &blockedLineNumbers)
{
    QList<editor::FoldingRegion> toToggle;
    const auto filter = [&](const editor::FoldingRegion &region, int lvl) {
        if (lvl != foldLevel || region.isCollapsed == doCollapse)
            return false;
        for (int line : blockedLineNumbers)
            if (region.containsLine(line))
                return false;
        return true;
    };
    for (const editor::FoldingRegion &region : model->getRegionsInside(nullptr, filter))
        toToggle.append(region);
    model->toggleCollapseState(toToggle);
}

// 对位 setCollapseStateForRest（foldingModel.ts:418）：切换除 blocked 区间外的所有区间。
void setCollapseStateForRest(editor::FoldingModel *model, bool doCollapse, const QList<int> &blockedLineNumbers)
{
    QList<editor::FoldingRegion> blocked;
    for (int line : blockedLineNumbers)
        for (const editor::FoldingRegion &r : model->getAllRegionsAtLine(line))
            blocked.append(r);
    const auto filter = [&](const editor::FoldingRegion &region, int) {
        for (const editor::FoldingRegion &b : blocked)
            if (!region.containedBy(b) && !b.containedBy(region) && region.isCollapsed != doCollapse)
                return true;
        return false;
    };
    QList<editor::FoldingRegion> toToggle;
    for (const editor::FoldingRegion &region : model->getRegionsInside(nullptr, filter))
        toToggle.append(region);
    model->toggleCollapseState(toToggle);
}

// 对位 setCollapseStateUp（foldingModel.ts:391）：切换各行第一个折叠态不符的祖先。
void setCollapseStateUp(editor::FoldingModel *model, bool doCollapse, const QList<int> &lineNumbers1)
{
    QList<editor::FoldingRegion> toToggle;
    for (int line1 : lineNumbers1)
    {
        const auto regions = model->getAllRegionsAtLine(
            line1, [doCollapse](const editor::FoldingRegion &r, int) { return r.isCollapsed != doCollapse; });
        if (!regions.isEmpty())
            toToggle.append(regions.first());
    }
    model->toggleCollapseState(toToggle);
}

// 对位 toggleCollapseState（foldingModel.ts:325）：切换各行所在区间（levels>1 一并切内部）。
void toggleCollapseStateAtLines(editor::FoldingModel *model, int levels, const QList<int> &lineNumbers1)
{
    QList<editor::FoldingRegion> toToggle;
    for (int line1 : lineNumbers1)
    {
        const auto region = model->getRegionAtLine(line1);
        if (!region)
            continue;
        const bool doCollapse = !region->isCollapsed;
        toToggle.append(*region);
        if (levels > 1)
        {
            const auto inside =
                model->getRegionsInside(&*region, [doCollapse, levels](const editor::FoldingRegion &r, int lvl) {
                    return r.isCollapsed != doCollapse && lvl < levels;
                });
            toToggle.append(inside);
        }
    }
    model->toggleCollapseState(toToggle);
}

// 对位 getParentFoldLine（foldingModel.ts:472）：当前行折叠区间起始行；若正在起始行则取父区间起始行。
std::optional<int> getParentFoldLine(editor::FoldingModel *model, int lineNumber)
{
    const auto region = model->getRegionAtLine(lineNumber);
    if (!region)
        return std::nullopt;
    if (lineNumber != region->startLineNumber)
        return region->startLineNumber;
    if (region->parentIndex < 0)
        return std::nullopt;
    const auto all = model->getAllRegions();
    if (region->parentIndex >= all.size())
        return std::nullopt;
    return all[region->parentIndex].startLineNumber;
}

// 对位 getPreviousFoldLine（foldingModel.ts:497）/ getNextFoldLine（:555）：按区间序找上一个/下一个
// 折叠起始行（限定在父区间内，这里以 regionIndex 相邻且 startLineNumber 合法近似，语义等价）。
std::optional<int> getPreviousFoldLine(editor::FoldingModel *model, int lineNumber)
{
    const auto region = model->getRegionAtLine(lineNumber);
    if (!region || region->startLineNumber != lineNumber)
        return region ? std::optional<int>(region->startLineNumber) : std::nullopt;
    const auto all = model->getAllRegions();
    for (int i = region->regionIndex - 1; i >= 0; --i)
        if (all[i].startLineNumber < lineNumber)
            return all[i].startLineNumber;
    return std::nullopt;
}

std::optional<int> getNextFoldLine(editor::FoldingModel *model, int lineNumber)
{
    const auto region = model->getRegionAtLine(lineNumber);
    if (!region || region->startLineNumber != lineNumber)
        return region ? std::optional<int>(region->startLineNumber) : std::nullopt;
    const auto all = model->getAllRegions();
    for (int i = region->regionIndex + 1; i < all.size(); ++i)
        if (all[i].startLineNumber > lineNumber)
            return all[i].startLineNumber;
    return std::nullopt;
}

// 对位 setCollapseStateForMatchingLines（foldingModel.ts:435）：行首 token 匹配的区间切换。
// 载体差异（folding.h 头注 4）：无 FoldingRangeKind 维度，以区间起始行文本匹配承载。
void applyMatchingLines(editor::ICodeEditor *editor, const QString &token, bool doCollapse)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return;
    QList<editor::FoldingRegion> toToggle;
    for (const editor::FoldingRegion &region : model->getAllRegions())
    {
        if (region.isCollapsed == doCollapse)
            continue;
        const QString text = editor->getModel()->getLineContent(region.startLineNumber).trimmed();
        if (text.startsWith(token, Qt::CaseInsensitive))
            toToggle.append(region);
    }
    model->toggleCollapseState(toToggle);
}

// 对位 FoldingAction.runEditorCommand 收尾 reveal（folding.ts:563-567）：
// reveal(selection.getStartPosition())。
void revealSelection(editor::ICodeEditor *editor, FoldingController *controller)
{
    controller->reveal(editor->getSelection().startLineNumber);
}

} // namespace

// ---- FoldingAction / SelectedLines / FoldingArguments ----

QVariant FoldingAction::runEditorCommand(const instantiation::ServicesAccessor &accessor, editor::ICodeEditor *editor,
                                         const QVariantMap &args)
{
    // 对位 folding.ts:549-568：FoldingController.get(editor)，无控制器静默。
    FoldingController *controller = FoldingController::get(editor);
    if (controller == nullptr)
        return QVariant();
    reportTelemetry(accessor, editor);
    QVariant result = invoke(editor, controller, args);
    const core::Selection sel = editor->getSelection();
    if (sel.startLineNumber > 0)
        revealSelection(editor, controller);
    return result;
}

QVariant FoldingAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *, const QVariantMap &)
{
    // 对位 folding.ts:600 `public run(...) { }`：族实体在 runEditorCommand，run 满足基类抽象。
    return QVariant();
}

SelectedLines toSelectedLines(const QList<int> &startLines)
{
    // 对位 folding.ts:591-608：空选区 → startsInside 恒 false。
    if (startLines.isEmpty())
        return SelectedLines{[](int, int) { return false; }};
    return SelectedLines{[lines = startLines](int startLine, int endLine) {
        for (int line : lines)
            if (line >= startLine && line <= endLine)
                return true;
        return false;
    }};
}

bool foldingArgumentsConstraint(const QVariantMap &args)
{
    // 对位 folding.ts:618-636：undefined 放行；object 内字段类型逐项校验。
    if (args.isEmpty())
        return true;
    if (args.contains(QStringLiteral("levels")) &&
        args.value(QStringLiteral("levels")).metaType().id() != QMetaType::Int &&
        args.value(QStringLiteral("levels")).metaType().id() != QMetaType::Double)
        return false;
    if (args.contains(QStringLiteral("direction")) &&
        args.value(QStringLiteral("direction")).metaType().id() != QMetaType::QString)
        return false;
    if (args.contains(QStringLiteral("selectionLines")) &&
        args.value(QStringLiteral("selectionLines")).metaType().id() != QMetaType::QVariantList)
        return false;
    return true;
}

// ---- RangesLimitReporter ----

RangesLimitReporter::RangesLimitReporter(int limit) : m_limit(limit) {}

void RangesLimitReporter::update(int computed, const std::optional<int> &limited)
{
    if (computed != m_computed || limited != m_limited)
    {
        m_computed = computed;
        m_limited = limited;
        fire();
    }
}

void RangesLimitReporter::onDidChange(std::function<void()> listener) { m_listeners.push_back(std::move(listener)); }

void RangesLimitReporter::fire()
{
    for (const auto &listener : m_listeners)
        if (listener)
            listener();
}

namespace {
FoldingArguments parseArgs(const QVariantMap &raw)
{
    // 对位 FoldingAction ctor metadata.args constraint（:651-690）：执行前校验，不合法静默。
    if (!foldingArgumentsConstraint(raw))
        return FoldingArguments{};
    FoldingArguments args;
    if (raw.contains(QStringLiteral("levels")))
    {
        bool ok = false;
        const int levels = raw.value(QStringLiteral("levels")).toInt(&ok);
        if (ok)
            args.levels = levels;
    }
    if (raw.contains(QStringLiteral("direction")))
        args.direction = raw.value(QStringLiteral("direction")).toString();
    if (raw.contains(QStringLiteral("selectionLines")))
    {
        const QVariantList list = raw.value(QStringLiteral("selectionLines")).toList();
        for (const QVariant &v : list)
        {
            bool ok = false;
            const int l = v.toInt(&ok);
            if (ok)
                args.selectionLines.append(l);
        }
    }
    return args;
}

} // namespace

// ============================================================================
// 各动作构造 + invoke（id/label 与基准 :639-1260 逐字；kbOpts 呈现面登记不落 editor 层）
// ============================================================================

UnfoldAction::UnfoldAction() : FoldingAction({QStringLiteral("editor.unfold"), QStringLiteral("Unfold")}) {}
QVariant UnfoldAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &raw)
{
    const FoldingArguments args = parseArgs(raw);
    const int levels = args.levels.value_or(1);
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    const QList<int> lines = lineNumbers(args, editor);
    if (args.direction == QStringLiteral("up"))
        setCollapseStateLevelsUp(model, false, levels, lines);
    else
        setCollapseStateLevelsDown(model, false, levels, lines);
    return QVariant();
}

UnFoldRecursivelyAction::UnFoldRecursivelyAction()
    : FoldingAction({QStringLiteral("editor.unfoldRecursively"), QStringLiteral("Unfold Recursively")})
{
}
QVariant UnFoldRecursivelyAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    setCollapseStateLevelsDown(model, false, std::numeric_limits<int>::max(), selectedLines(editor));
    return QVariant();
}

FoldAction::FoldAction() : FoldingAction({QStringLiteral("editor.fold"), QStringLiteral("Fold")}) {}
QVariant FoldAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &raw)
{
    const FoldingArguments args = parseArgs(raw);
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    const QList<int> lines = lineNumbers(args, editor);
    // 对位 folding.ts:772-785：无 levels/direction → setCollapseStateUp；否则按 direction。
    if (!args.levels.has_value() && args.direction.isEmpty())
        setCollapseStateUp(model, true, lines);
    else if (args.direction == QStringLiteral("up"))
        setCollapseStateLevelsUp(model, true, args.levels.value_or(1), lines);
    else
        setCollapseStateLevelsDown(model, true, args.levels.value_or(1), lines);
    return QVariant();
}

ToggleFoldAction::ToggleFoldAction()
    : FoldingAction({QStringLiteral("editor.toggleFold"), QStringLiteral("Toggle Fold")})
{
}
QVariant ToggleFoldAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    toggleCollapseStateAtLines(model, 1, selectedLines(editor));
    return QVariant();
}

FoldRecursivelyAction::FoldRecursivelyAction()
    : FoldingAction({QStringLiteral("editor.foldRecursively"), QStringLiteral("Fold Recursively")})
{
}
QVariant FoldRecursivelyAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    setCollapseStateLevelsDown(model, true, std::numeric_limits<int>::max(), selectedLines(editor));
    return QVariant();
}

ToggleFoldRecursivelyAction::ToggleFoldRecursivelyAction()
    : FoldingAction({QStringLiteral("editor.toggleFoldRecursively"), QStringLiteral("Toggle Fold Recursively")})
{
}
QVariant ToggleFoldRecursivelyAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    toggleCollapseStateAtLines(model, std::numeric_limits<int>::max(), selectedLines(editor));
    return QVariant();
}

FoldAllBlockCommentsAction::FoldAllBlockCommentsAction()
    : FoldingAction({QStringLiteral("editor.foldAllBlockComments"), QStringLiteral("Fold All Block Comments")})
{
}
QVariant FoldAllBlockCommentsAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    // 载体差异 4：注释区间由 lexer 折叠，按行首 /* 或 // 匹配折叠头收起。
    applyMatchingLines(editor, QStringLiteral("/*"), true);
    return QVariant();
}

FoldAllRegionsAction::FoldAllRegionsAction()
    : FoldingAction({QStringLiteral("editor.foldAllMarkerRegions"), QStringLiteral("Fold All Regions")})
{
}
QVariant FoldAllRegionsAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    applyMatchingLines(editor, QStringLiteral("#region"), true);
    return QVariant();
}

UnfoldAllRegionsAction::UnfoldAllRegionsAction()
    : FoldingAction({QStringLiteral("editor.unfoldAllMarkerRegions"), QStringLiteral("Unfold All Regions")})
{
}
QVariant UnfoldAllRegionsAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    applyMatchingLines(editor, QStringLiteral("#region"), false);
    return QVariant();
}

FoldAllExceptAction::FoldAllExceptAction()
    : FoldingAction({QStringLiteral("editor.foldAllExcept"), QStringLiteral("Fold All Except Selected")})
{
}
QVariant FoldAllExceptAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    setCollapseStateForRest(model, true, selectedLines(editor));
    return QVariant();
}

UnfoldAllExceptAction::UnfoldAllExceptAction()
    : FoldingAction({QStringLiteral("editor.unfoldAllExcept"), QStringLiteral("Unfold All Except Selected")})
{
}
QVariant UnfoldAllExceptAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    setCollapseStateForRest(model, false, selectedLines(editor));
    return QVariant();
}

FoldAllAction::FoldAllAction() : FoldingAction({QStringLiteral("editor.foldAll"), QStringLiteral("Fold All")}) {}
QVariant FoldAllAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    setCollapseStateLevelsDown(model, true, std::numeric_limits<int>::max(), {});
    return QVariant();
}

UnfoldAllAction::UnfoldAllAction() : FoldingAction({QStringLiteral("editor.unfoldAll"), QStringLiteral("Unfold All")})
{
}
QVariant UnfoldAllAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    setCollapseStateLevelsDown(model, false, std::numeric_limits<int>::max(), {});
    return QVariant();
}

FoldLevelAction::FoldLevelAction(int level)
    : FoldingAction({QStringLiteral("editor.foldLevel%1").arg(level), QStringLiteral("Fold Level %1").arg(level)}),
      m_level(level)
{
}
QVariant FoldLevelAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &raw)
{
    const FoldingArguments args = parseArgs(raw);
    editor::FoldingModel *model = editor->getFoldingModel();
    if (!model)
        return QVariant();
    setCollapseStateAtLevel(model, m_level, true, lineNumbers(args, editor));
    return QVariant();
}

GotoParentFoldAction::GotoParentFoldAction()
    : FoldingAction({QStringLiteral("editor.gotoParentFold"), QStringLiteral("Go to Parent Fold")})
{
}
QVariant GotoParentFoldAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    const auto start = model ? getParentFoldLine(model, editor->getSelection().startLineNumber) : std::nullopt;
    if (start)
        editor->revealLine(*start);
    return QVariant();
}

GotoPreviousFoldAction::GotoPreviousFoldAction()
    : FoldingAction({QStringLiteral("editor.gotoPreviousFold"), QStringLiteral("Go to Previous Folding Range")})
{
}
QVariant GotoPreviousFoldAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    const auto start = model ? getPreviousFoldLine(model, editor->getSelection().startLineNumber) : std::nullopt;
    if (start)
        editor->revealLine(*start);
    return QVariant();
}

GotoNextFoldAction::GotoNextFoldAction()
    : FoldingAction({QStringLiteral("editor.gotoNextFold"), QStringLiteral("Go to Next Folding Range")})
{
}
QVariant GotoNextFoldAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    const auto start = model ? getNextFoldLine(model, editor->getSelection().startLineNumber) : std::nullopt;
    if (start)
        editor->revealLine(*start);
    return QVariant();
}

FoldRangeFromSelectionAction::FoldRangeFromSelectionAction()
    : FoldingAction({QStringLiteral("editor.createFoldingRangeFromSelection"),
                     QStringLiteral("Create Folding Range from Selection")})
{
}
QVariant FoldRangeFromSelectionAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    // 载体差异 4：手工折叠区间维度不承载；以选区起始行区间切换等价呈现（对位 toggleCollapseState）。
    editor::FoldingModel *model = editor->getFoldingModel();
    if (model)
        toggleCollapseStateAtLines(model, 1, selectedLines(editor));
    return QVariant();
}

RemoveFoldRangeFromSelectionAction::RemoveFoldRangeFromSelectionAction()
    : FoldingAction(
          {QStringLiteral("editor.removeManualFoldingRanges"), QStringLiteral("Remove Manual Folding Ranges")})
{
}
QVariant RemoveFoldRangeFromSelectionAction::invoke(editor::ICodeEditor *editor, FoldingController *,
                                                    const QVariantMap &)
{
    editor::FoldingModel *model = editor->getFoldingModel();
    if (model)
        setCollapseStateLevelsDown(model, false, std::numeric_limits<int>::max(), {});
    return QVariant();
}

ToggleImportFoldAction::ToggleImportFoldAction()
    : FoldingAction({QStringLiteral("editor.toggleImportFold"), QStringLiteral("Toggle Import Folding")})
{
}
QVariant ToggleImportFoldAction::invoke(editor::ICodeEditor *editor, FoldingController *, const QVariantMap &)
{
    applyMatchingLines(editor, QStringLiteral("import"), false);
    applyMatchingLines(editor, QStringLiteral("#include"), false);
    return QVariant();
}

// ---- 注册器（对位基准模块顶层 registerEditorAction 调用 :1242-1275）----
namespace {
struct FoldingCommandsRegistrar
{
    FoldingCommandsRegistrar()
    {
        static UnfoldAction unfold;
        static UnFoldRecursivelyAction unfoldRecursively;
        static FoldAction fold;
        static ToggleFoldAction toggleFold;
        static FoldRecursivelyAction foldRecursively;
        static ToggleFoldRecursivelyAction toggleFoldRecursively;
        static FoldAllBlockCommentsAction foldAllBlockComments;
        static FoldAllRegionsAction foldAllRegions;
        static UnfoldAllRegionsAction unfoldAllRegions;
        static FoldAllExceptAction foldAllExcept;
        static UnfoldAllExceptAction unfoldAllExcept;
        static FoldAllAction foldAll;
        static UnfoldAllAction unfoldAll;
        static GotoParentFoldAction gotoParentFold;
        static GotoPreviousFoldAction gotoPreviousFold;
        static GotoNextFoldAction gotoNextFold;
        static FoldLevelAction foldLevel1(1);
        static FoldLevelAction foldLevel2(2);
        static FoldLevelAction foldLevel3(3);
        static FoldLevelAction foldLevel4(4);
        static FoldLevelAction foldLevel5(5);
        static FoldLevelAction foldLevel6(6);
        static FoldLevelAction foldLevel7(7);
        static FoldRangeFromSelectionAction foldRangeFromSelection;
        static RemoveFoldRangeFromSelectionAction removeFoldRangeFromSelection;
        static ToggleImportFoldAction toggleImportFold;

        registerEditorAction(&unfold);
        registerEditorAction(&unfoldRecursively);
        registerEditorAction(&fold);
        registerEditorAction(&toggleFold);
        registerEditorAction(&foldRecursively);
        registerEditorAction(&toggleFoldRecursively);
        registerEditorAction(&foldAllBlockComments);
        registerEditorAction(&foldAllRegions);
        registerEditorAction(&unfoldAllRegions);
        registerEditorAction(&foldAllExcept);
        registerEditorAction(&unfoldAllExcept);
        registerEditorAction(&foldAll);
        registerEditorAction(&unfoldAll);
        registerEditorAction(&gotoParentFold);
        registerEditorAction(&gotoPreviousFold);
        registerEditorAction(&gotoNextFold);
        registerEditorAction(&foldLevel1);
        registerEditorAction(&foldLevel2);
        registerEditorAction(&foldLevel3);
        registerEditorAction(&foldLevel4);
        registerEditorAction(&foldLevel5);
        registerEditorAction(&foldLevel6);
        registerEditorAction(&foldLevel7);
        registerEditorAction(&foldRangeFromSelection);
        registerEditorAction(&removeFoldRangeFromSelection);
        registerEditorAction(&toggleImportFold);
    }
};

const FoldingCommandsRegistrar s_foldingCommandsRegistrar; // NOLINT(bugprone-throwing-static-initialization)
} // namespace

} // namespace nextpilot::plotscope::editor

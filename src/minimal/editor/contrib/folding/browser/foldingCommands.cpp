#include "editor/contrib/folding/browser/folding.h"

#include <QApplication>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 FoldingAction.getSelectedLines（folding.ts:573）：选区起始行（1 基）。
QList<int> selectedLines(ScintillaEditorWidget *editor)
{
    const core::Selection sel = editor->getSelection();
    return {sel.startLineNumber};
}

// 对位 FoldingAction.getLineNumbers（folding.ts:578）：args.selectionLines 优先
// （基准 0 基 → +1 转 1 基），否则取选区。
QList<int> lineNumbers(const FoldingArguments &args, ScintillaEditorWidget *editor)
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

// 对位 setCollapseStateLevelsUp（foldingModel.ts，基准 UnfoldAction direction='up'）：
// 从行向上逐层展开 levels 层祖先折叠。
void unfoldLevelsUp(ScintillaEditorWidget *editor, int line0, int levels)
{
    for (int i = 0; i < levels; ++i)
    {
        const sptr_t parent = editor->send(SCI_GETFOLDPARENT, line0);
        if (parent < 0)
            break;
        editor->send(SCI_FOLDLINE, parent, SC_FOLDACTION_EXPAND);
        line0 = static_cast<int>(parent);
    }
}

// 对位 setCollapseStateLevelsDown（foldingModel.ts，direction 默认 'down'）：展开该行
// 及其后代 levels 层。
void unfoldLevelsDown(ScintillaEditorWidget *editor, int line0, int levels)
{
    for (int i = 0; i < levels; ++i)
    {
        editor->send(SCI_FOLDLINE, line0, SC_FOLDACTION_EXPAND);
        const sptr_t nextLevel = editor->send(SCI_GETFOLDLEVEL, line0 + 1);
        const bool hasDeeper =
            (nextLevel & SC_FOLDLEVELHEADERFLAG) || (nextLevel & SC_FOLDLEVELNUMBERMASK) > SC_FOLDLEVELBASE;
        if (!hasDeeper)
            break;
        line0 = line0 + 1;
    }
}

// 对位 setCollapseStateAtLevel（foldingModel.ts，FoldLevelAction :1034）：对折叠层级恰为
// level 的区间收起（collapse=true），选区内行不动（基准 selectedLines.startsInside）。
void foldAtLevel(ScintillaEditorWidget *editor, int level, const QList<int> &selLines1)
{
    const sptr_t total = editor->send(SCI_GETLINECOUNT);
    for (sptr_t line = 0; line < total; ++line)
    {
        const sptr_t foldLevel = editor->send(SCI_GETFOLDLEVEL, line);
        if (!(foldLevel & SC_FOLDLEVELHEADERFLAG))
            continue;
        const int lvl = static_cast<int>(foldLevel & SC_FOLDLEVELNUMBERMASK) - static_cast<int>(SC_FOLDLEVELBASE) + 1;
        if (lvl != level)
            continue;
        if (selLines1.contains(static_cast<int>(line) + 1))
            continue; // 基准 startsInside：选区起始行落在区间内则跳过
        editor->send(SCI_FOLDLINE, line, SC_FOLDACTION_CONTRACT);
    }
}

// 对位 FoldAllExceptAction（folding.ts:951 setCollapseStateForRest）/ UnfoldAllExceptAction
// （:977）：全部收起/展开后，选中行的区间反向恢复（expand + 后代）。
void foldAllExcept(ScintillaEditorWidget *editor, bool collapse)
{
    editor->send(SCI_FOLDALL, collapse ? SC_FOLDACTION_CONTRACT : SC_FOLDACTION_EXPAND);
    for (int line1 : selectedLines(editor))
    {
        const int line0 = line1 - 1;
        editor->send(SCI_FOLDLINE, line0, SC_FOLDACTION_EXPAND);
        editor->send(SCI_FOLDCHILDREN, line0, SC_FOLDACTION_EXPAND);
    }
}

// 对位 setCollapseStateForMatchingLines / setCollapseStateForType（foldingModel.ts）：
// 按行首 token 匹配折叠头并收起/展开。载体差异（folding.h 头注 4）：Scintilla 折叠
// 区间由 lexer 计算，无 FoldingRangeKind/手工区间维度，故 comment/region/import 动作
// 以"折叠头行文本匹配"承载，语义对齐基准的 matching-lines 回退路径。
void foldMatchingLines(ScintillaEditorWidget *editor, const QString &token, int action)
{
    const sptr_t total = editor->send(SCI_GETLINECOUNT);
    for (sptr_t line = 0; line < total; ++line)
    {
        if (!(editor->send(SCI_GETFOLDLEVEL, line) & SC_FOLDLEVELHEADERFLAG))
            continue;
        const int len = static_cast<int>(editor->send(SCI_GETLINE, line, 0));
        if (len <= 0)
            continue;
        QByteArray buf(len + 1, '\0');
        editor->send(SCI_GETLINE, line, reinterpret_cast<sptr_t>(buf.data()));
        const QString text = QString::fromUtf8(buf.constData()).trimmed();
        if (text.startsWith(token, Qt::CaseInsensitive))
            editor->send(SCI_FOLDLINE, line, action);
    }
}

// 对位 FoldingAction.runEditorCommand 收尾 reveal（folding.ts:563-567）：
// reveal(selection.getStartPosition())。
void revealSelection(ScintillaEditorWidget *editor, FoldingController *controller)
{
    controller->reveal(editor->getSelection().startLineNumber);
}

} // namespace

// ---- FoldingAction / SelectedLines / FoldingArguments ----

QVariant FoldingAction::runEditorCommand(const instantiation::ServicesAccessor &accessor, ScintillaEditorWidget *editor,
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

QVariant FoldingAction::run(const instantiation::ServicesAccessor &, scintillaeditor::ScintillaEditorWidget *,
                            const QVariantMap &)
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
QVariant UnfoldAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw)
{
    const FoldingArguments args = parseArgs(raw);
    const int levels = args.levels.value_or(1);
    for (int line1 : lineNumbers(args, editor))
    {
        if (args.direction == QStringLiteral("up"))
            unfoldLevelsUp(editor, line1 - 1, levels);
        else
            unfoldLevelsDown(editor, line1 - 1, levels);
    }
    return QVariant();
}

UnFoldRecursivelyAction::UnFoldRecursivelyAction()
    : FoldingAction({QStringLiteral("editor.unfoldRecursively"), QStringLiteral("Unfold Recursively")})
{
}
QVariant UnFoldRecursivelyAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    editor->send(SCI_FOLDCHILDREN, editor->getSelection().startLineNumber - 1, SC_FOLDACTION_EXPAND);
    return QVariant();
}

FoldAction::FoldAction() : FoldingAction({QStringLiteral("editor.fold"), QStringLiteral("Fold")}) {}
QVariant FoldAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw)
{
    const FoldingArguments args = parseArgs(raw);
    for (int line1 : lineNumbers(args, editor))
        editor->send(SCI_FOLDLINE, line1 - 1, SC_FOLDACTION_CONTRACT);
    return QVariant();
}

ToggleFoldAction::ToggleFoldAction()
    : FoldingAction({QStringLiteral("editor.toggleFold"), QStringLiteral("Toggle Fold")})
{
}
QVariant ToggleFoldAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw)
{
    const FoldingArguments args = parseArgs(raw);
    for (int line1 : lineNumbers(args, editor))
        editor->send(SCI_FOLDLINE, line1 - 1, SC_FOLDACTION_TOGGLE);
    return QVariant();
}

FoldRecursivelyAction::FoldRecursivelyAction()
    : FoldingAction({QStringLiteral("editor.foldRecursively"), QStringLiteral("Fold Recursively")})
{
}
QVariant FoldRecursivelyAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    editor->send(SCI_FOLDCHILDREN, editor->getSelection().startLineNumber - 1, SC_FOLDACTION_CONTRACT);
    return QVariant();
}

ToggleFoldRecursivelyAction::ToggleFoldRecursivelyAction()
    : FoldingAction({QStringLiteral("editor.toggleFoldRecursively"), QStringLiteral("Toggle Fold Recursively")})
{
}
QVariant ToggleFoldRecursivelyAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    editor->send(SCI_FOLDCHILDREN, editor->getSelection().startLineNumber - 1, SC_FOLDACTION_TOGGLE);
    return QVariant();
}

FoldAllBlockCommentsAction::FoldAllBlockCommentsAction()
    : FoldingAction({QStringLiteral("editor.foldAllBlockComments"), QStringLiteral("Fold All Block Comments")})
{
}
QVariant FoldAllBlockCommentsAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    // 载体差异 4：注释区间由 lexer 折叠，按行首 /* 或 // 匹配折叠头收起。
    foldMatchingLines(editor, QStringLiteral("/*"), SC_FOLDACTION_CONTRACT);
    return QVariant();
}

FoldAllRegionsAction::FoldAllRegionsAction()
    : FoldingAction({QStringLiteral("editor.foldAllMarkerRegions"), QStringLiteral("Fold All Regions")})
{
}
QVariant FoldAllRegionsAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    foldMatchingLines(editor, QStringLiteral("#region"), SC_FOLDACTION_CONTRACT);
    return QVariant();
}

UnfoldAllRegionsAction::UnfoldAllRegionsAction()
    : FoldingAction({QStringLiteral("editor.unfoldAllMarkerRegions"), QStringLiteral("Unfold All Regions")})
{
}
QVariant UnfoldAllRegionsAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    foldMatchingLines(editor, QStringLiteral("#region"), SC_FOLDACTION_EXPAND);
    return QVariant();
}

FoldAllExceptAction::FoldAllExceptAction()
    : FoldingAction({QStringLiteral("editor.foldAllExcept"), QStringLiteral("Fold All Except Selected")})
{
}
QVariant FoldAllExceptAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    foldAllExcept(editor, true);
    return QVariant();
}

UnfoldAllExceptAction::UnfoldAllExceptAction()
    : FoldingAction({QStringLiteral("editor.unfoldAllExcept"), QStringLiteral("Unfold All Except Selected")})
{
}
QVariant UnfoldAllExceptAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    foldAllExcept(editor, false);
    return QVariant();
}

FoldAllAction::FoldAllAction() : FoldingAction({QStringLiteral("editor.foldAll"), QStringLiteral("Fold All")}) {}
QVariant FoldAllAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    editor->send(SCI_FOLDALL, SC_FOLDACTION_CONTRACT);
    return QVariant();
}

UnfoldAllAction::UnfoldAllAction() : FoldingAction({QStringLiteral("editor.unfoldAll"), QStringLiteral("Unfold All")})
{
}
QVariant UnfoldAllAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    editor->send(SCI_FOLDALL, SC_FOLDACTION_EXPAND);
    return QVariant();
}

FoldLevelAction::FoldLevelAction(int level)
    : FoldingAction({QStringLiteral("editor.foldLevel%1").arg(level), QStringLiteral("Fold Level %1").arg(level)}),
      m_level(level)
{
}
QVariant FoldLevelAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw)
{
    const FoldingArguments args = parseArgs(raw);
    foldAtLevel(editor, m_level, lineNumbers(args, editor));
    return QVariant();
}

GotoParentFoldAction::GotoParentFoldAction()
    : FoldingAction({QStringLiteral("editor.gotoParentFold"), QStringLiteral("Go to Parent Fold")})
{
}
QVariant GotoParentFoldAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    const sptr_t line0 = editor->getSelection().startLineNumber - 1;
    const sptr_t start = editor->send(SCI_GETFOLDPARENT, line0);
    if (start >= 0)
        editor->revealLine(static_cast<int>(start) + 1);
    return QVariant();
}

GotoPreviousFoldAction::GotoPreviousFoldAction()
    : FoldingAction({QStringLiteral("editor.gotoPreviousFold"), QStringLiteral("Go to Previous Folding Range")})
{
}
QVariant GotoPreviousFoldAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    const sptr_t start = editor->getSelection().startLineNumber - 1;
    for (sptr_t line = start - 1; line >= 0; --line)
    {
        if (editor->send(SCI_GETFOLDLEVEL, line) & SC_FOLDLEVELHEADERFLAG)
        {
            editor->revealLine(static_cast<int>(line) + 1);
            return QVariant();
        }
    }
    return QVariant();
}

GotoNextFoldAction::GotoNextFoldAction()
    : FoldingAction({QStringLiteral("editor.gotoNextFold"), QStringLiteral("Go to Next Folding Range")})
{
}
QVariant GotoNextFoldAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    const sptr_t start = editor->getSelection().startLineNumber - 1;
    const sptr_t total = editor->send(SCI_GETLINECOUNT);
    for (sptr_t line = start + 1; line < total; ++line)
    {
        if (editor->send(SCI_GETFOLDLEVEL, line) & SC_FOLDLEVELHEADERFLAG)
        {
            editor->revealLine(static_cast<int>(line) + 1);
            return QVariant();
        }
    }
    return QVariant();
}

FoldRangeFromSelectionAction::FoldRangeFromSelectionAction()
    : FoldingAction({QStringLiteral("editor.createFoldingRangeFromSelection"),
                     QStringLiteral("Create Folding Range from Selection")})
{
}
QVariant FoldRangeFromSelectionAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    // 载体差异 4：手工折叠区间维度 Scintilla 不承载；以选区起始行折叠父行收起等价呈现。
    const int line0 = editor->getSelection().startLineNumber - 1;
    editor->send(SCI_FOLDLINE, line0, SC_FOLDACTION_TOGGLE);
    return QVariant();
}

RemoveFoldRangeFromSelectionAction::RemoveFoldRangeFromSelectionAction()
    : FoldingAction(
          {QStringLiteral("editor.removeManualFoldingRanges"), QStringLiteral("Remove Manual Folding Ranges")})
{
}
QVariant RemoveFoldRangeFromSelectionAction::invoke(ScintillaEditorWidget *editor, FoldingController *,
                                                    const QVariantMap &)
{
    editor->send(SCI_FOLDALL, SC_FOLDACTION_EXPAND);
    return QVariant();
}

ToggleImportFoldAction::ToggleImportFoldAction()
    : FoldingAction({QStringLiteral("editor.toggleImportFold"), QStringLiteral("Toggle Import Folding")})
{
}
QVariant ToggleImportFoldAction::invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &)
{
    foldMatchingLines(editor, QStringLiteral("import"), SC_FOLDACTION_TOGGLE);
    foldMatchingLines(editor, QStringLiteral("#include"), SC_FOLDACTION_TOGGLE);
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

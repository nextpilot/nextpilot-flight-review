#include "editor/contrib/folding/browser/foldingCommands.h"

#include <QApplication>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/folding/browser/folding.h"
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
        // 基准 setCollapseStateLevelsDown：有可深入的下一层才继续（foldLevel 复用同判定）。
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

// 对位 FoldingAction.runEditorCommand 收尾 reveal（folding.ts:563-567）：
// reveal(selection.getStartPosition())。
void revealSelection(ScintillaEditorWidget *editor, FoldingController *controller)
{
    controller->reveal(editor->getSelection().startLineNumber);
}

} // namespace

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
    // 对位 folding.ts:600 `public run(...) { }`：FoldingAction 族实体在 runEditorCommand，
    // run 仅满足基类抽象（基准同款空体）。
    return QVariant();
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
// 各动作（id/label 与基准 :639-1260 逐字；kbOpts 呈现面登记不落 editor 层）
// ============================================================================

namespace {

// UnfoldAction（folding.ts:636）
class UnfoldAction final : public FoldingAction
{
public:
    UnfoldAction() : FoldingAction({QStringLiteral("editor.unfold"), QStringLiteral("Unfold")}) {}
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw) override
    {
        // 对位 :699-705：levels 默认 1；direction 'up' 走 levelsUp，否则 levelsDown。
        const FoldingArguments args = parseArgs(raw);
        const int levels = args.levels > 0 ? args.levels : 1;
        for (int line1 : lineNumbers(args, editor))
        {
            if (args.direction == QStringLiteral("up"))
                unfoldLevelsUp(editor, line1 - 1, levels);
            else
                unfoldLevelsDown(editor, line1 - 1, levels);
        }
        return QVariant();
    }
};

// UnFoldRecursivelyAction（folding.ts:701）
class UnFoldRecursivelyAction final : public FoldingAction
{
public:
    UnFoldRecursivelyAction()
        : FoldingAction({QStringLiteral("editor.unfoldRecursively"), QStringLiteral("Unfold Recursively")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        editor->send(SCI_FOLDCHILDREN, editor->getSelection().startLineNumber - 1, SC_FOLDACTION_EXPAND);
        return QVariant();
    }
};

// FoldAction（folding.ts:718）
class FoldAction final : public FoldingAction
{
public:
    FoldAction() : FoldingAction({QStringLiteral("editor.fold"), QStringLiteral("Fold")}) {}
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw) override
    {
        const FoldingArguments args = parseArgs(raw);
        for (int line1 : lineNumbers(args, editor))
            editor->send(SCI_FOLDLINE, line1 - 1, SC_FOLDACTION_CONTRACT);
        return QVariant();
    }
};

// ToggleFoldAction（folding.ts:786）
class ToggleFoldAction final : public FoldingAction
{
public:
    ToggleFoldAction() : FoldingAction({QStringLiteral("editor.toggleFold"), QStringLiteral("Toggle Fold")}) {}
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw) override
    {
        const FoldingArguments args = parseArgs(raw);
        for (int line1 : lineNumbers(args, editor))
            editor->send(SCI_FOLDLINE, line1 - 1, SC_FOLDACTION_TOGGLE);
        return QVariant();
    }
};

// FoldRecursivelyAction（folding.ts:808）
class FoldRecursivelyAction final : public FoldingAction
{
public:
    FoldRecursivelyAction()
        : FoldingAction({QStringLiteral("editor.foldRecursively"), QStringLiteral("Fold Recursively")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        editor->send(SCI_FOLDCHILDREN, editor->getSelection().startLineNumber - 1, SC_FOLDACTION_CONTRACT);
        return QVariant();
    }
};

// ToggleFoldRecursivelyAction（folding.ts:830）
class ToggleFoldRecursivelyAction final : public FoldingAction
{
public:
    ToggleFoldRecursivelyAction()
        : FoldingAction({QStringLiteral("editor.toggleFoldRecursively"), QStringLiteral("Toggle Fold Recursively")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        editor->send(SCI_FOLDCHILDREN, editor->getSelection().startLineNumber - 1, SC_FOLDACTION_TOGGLE);
        return QVariant();
    }
};

// FoldAllAction（folding.ts:994）
class FoldAllAction final : public FoldingAction
{
public:
    FoldAllAction() : FoldingAction({QStringLiteral("editor.foldAll"), QStringLiteral("Fold All")}) {}
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        editor->send(SCI_FOLDALL, SC_FOLDACTION_CONTRACT);
        return QVariant();
    }
};

// UnfoldAllAction（folding.ts:1013）
class UnfoldAllAction final : public FoldingAction
{
public:
    UnfoldAllAction() : FoldingAction({QStringLiteral("editor.unfoldAll"), QStringLiteral("Unfold All")}) {}
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        editor->send(SCI_FOLDALL, SC_FOLDACTION_EXPAND);
        return QVariant();
    }
};

// FoldAllExceptAction（folding.ts:951）
class FoldAllExceptAction final : public FoldingAction
{
public:
    FoldAllExceptAction()
        : FoldingAction({QStringLiteral("editor.foldAllExcept"), QStringLiteral("Fold All Except Selected")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        foldAllExcept(editor, true);
        return QVariant();
    }
};

// UnfoldAllExceptAction（folding.ts:977）
class UnfoldAllExceptAction final : public FoldingAction
{
public:
    UnfoldAllExceptAction()
        : FoldingAction({QStringLiteral("editor.unfoldAllExcept"), QStringLiteral("Unfold All Except Selected")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        foldAllExcept(editor, false);
        return QVariant();
    }
};

// GotoParentFoldAction（folding.ts:1048）
class GotoParentFoldAction final : public FoldingAction
{
public:
    GotoParentFoldAction()
        : FoldingAction({QStringLiteral("editor.gotoParentFold"), QStringLiteral("Go to Parent Fold")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        // 对位 :1070-1076：取当前行折叠区间起始行，再上溯 parent，无 parent 静默。
        const sptr_t line0 = editor->getSelection().startLineNumber - 1;
        const sptr_t start = editor->send(SCI_GETFOLDPARENT, line0);
        if (start >= 0)
            editor->revealLine(static_cast<int>(start) + 1);
        return QVariant();
    }
};

// GotoPreviousFoldAction（folding.ts:1078）
class GotoPreviousFoldAction final : public FoldingAction
{
public:
    GotoPreviousFoldAction()
        : FoldingAction({QStringLiteral("editor.gotoPreviousFold"), QStringLiteral("Go to Previous Folding Range")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        // 对位 :1094-1105：向上找最近的折叠头（SC_FOLDLEVELHEADERFLAG），命中即定位。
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
};

// GotoNextFoldAction（folding.ts:1109）
class GotoNextFoldAction final : public FoldingAction
{
public:
    GotoNextFoldAction()
        : FoldingAction({QStringLiteral("editor.gotoNextFold"), QStringLiteral("Go to Next Folding Range")})
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &) override
    {
        // 对位 :1125-1133：向下找最近的折叠头。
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
};

// FoldLevelAction（folding.ts:1034）：id = editor.foldLevel{n}，n ∈ [1,7]（基准 :1263-1275）。
class FoldLevelAction final : public FoldingAction
{
public:
    explicit FoldLevelAction(int level)
        : FoldingAction({QStringLiteral("editor.foldLevel%1").arg(level), QStringLiteral("Fold Level %1").arg(level)}),
          m_level(level)
    {
    }
    QVariant invoke(ScintillaEditorWidget *editor, FoldingController *, const QVariantMap &raw) override
    {
        // 对位 :1042-1046：setCollapseStateAtLevel(model, level, true, selectedLines)。
        const FoldingArguments args = parseArgs(raw);
        foldAtLevel(editor, m_level, lineNumbers(args, editor));
        return QVariant();
    }

private:
    int m_level;
};

// ---- 注册器（对位基准模块顶层 registerEditorAction 调用 :1242-1275）----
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
        static FoldAllAction foldAll;
        static UnfoldAllAction unfoldAll;
        static FoldAllExceptAction foldAllExcept;
        static UnfoldAllExceptAction unfoldAllExcept;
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

        registerEditorAction(&unfold);
        registerEditorAction(&unfoldRecursively);
        registerEditorAction(&fold);
        registerEditorAction(&toggleFold);
        registerEditorAction(&foldRecursively);
        registerEditorAction(&toggleFoldRecursively);
        registerEditorAction(&foldAll);
        registerEditorAction(&unfoldAll);
        registerEditorAction(&foldAllExcept);
        registerEditorAction(&unfoldAllExcept);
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
    }
};

const FoldingCommandsRegistrar s_foldingCommandsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

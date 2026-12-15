#include "folding.h"

#include "ScintillaEditorWidget.h"

#include "editor/browser/editorExtensions.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {

// 折叠标记共 7 个槽位（展开/收起/子层/尾部/中间尾/中部/末尾）。
// 用 Scintilla 标准符号，颜色由编辑器 applyTheme 随主题设置。
constexpr int kFoldMarkers[] = {SC_MARKNUM_FOLDER,     SC_MARKNUM_FOLDEROPEN,    SC_MARKNUM_FOLDERSUB,
                                SC_MARKNUM_FOLDERTAIL, SC_MARKNUM_FOLDERMIDTAIL, SC_MARKNUM_FOLDEROPENMID,
                                SC_MARKNUM_FOLDEREND};
constexpr int kFoldSymbols[] = {SC_MARK_BOXPLUS, SC_MARK_BOXMINUS,          SC_MARK_VLINE,           SC_MARK_LCORNER,
                                SC_MARK_TCORNER, SC_MARK_BOXMINUSCONNECTED, SC_MARK_BOXPLUSCONNECTED};
static_assert(sizeof(kFoldMarkers) / sizeof(kFoldMarkers[0]) == sizeof(kFoldSymbols) / sizeof(kFoldSymbols[0]),
              "fold marker/symbol count mismatch");

} // namespace

FoldingController *FoldingController::get(scintillaeditor::ScintillaEditorWidget *editor)
{
    // 对位 static get(editor)（folding.ts:72）：editor.getContribution<ID> 的类型化包装。
    return static_cast<FoldingController *>(editor->getContribution(ID));
}

FoldingController::FoldingController(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
}

void FoldingController::dispose()
{
    // 对位 IEditorContribution.dispose（editorCommon.ts:587）。折叠状态归 Scintilla 内核，
    // 无订阅/装饰需撤销；置空宿主引用即真实清理。
    m_editor = nullptr;
}

void FoldingController::onModelChanged()
{
    // ILexer5 机制：SCI_SETILEXER 装入 Lexilla lexer 后，Scintilla 自动调用其 Fold()
    // 计算层级（LexerLua::Fold 已实现）。老式 `fold` 属性只对基于 LexerBase 的 lexer
    // 生效，对继承 DefaultLexer 的 LexerLua 无效，故不下发该属性。
    for (int i = 0; i < foldMarkerCount(); ++i)
        m_editor->send(SCI_MARKERDEFINE, static_cast<uptr_t>(kFoldMarkers[i]), static_cast<sptr_t>(kFoldSymbols[i]));
    m_editor->send(SCI_SETFOLDFLAGS, SC_FOLDFLAG_LINEBEFORE_EXPANDED | SC_FOLDFLAG_LINEAFTER_EXPANDED, 0);
    // 强制一次全文着色，触发 lexer 计算折叠层级（否则首屏前 marker 为空）。
    m_editor->send(SCI_COLOURISE, 0, static_cast<sptr_t>(-1));
}

void FoldingController::onEditorMouseUp(int line0)
{
    // 对位 VSCode onEditorMouseUp（folding.ts:382）：点击折叠栏切换该行折叠。
    // 用 SCI_FOLDLINE 而非 TOGGLEFOLD，因为 marker 在父行，点击任意折叠标记都按所在行开合。
    m_editor->send(SCI_FOLDLINE, static_cast<unsigned int>(line0), SC_FOLDACTION_TOGGLE);
}

QList<int> FoldingController::saveViewState() const
{
    // 对位 saveViewState（folding.ts:124，返回 FoldingStateMemento）：本仓以收起父行列表
    // 承载（1 基升序）。SCI_CONTRACTEDFOLDNEXT 从 pos 顺序遍历下一个已收起折叠；
    // 返回 -1 表示遍历结束。
    QList<int> contracted;
    sptr_t searchPos = 0;
    for (;;)
    {
        const sptr_t line = m_editor->send(SCI_CONTRACTEDFOLDNEXT, static_cast<uptr_t>(searchPos));
        if (line < 0)
            break;
        contracted.append(static_cast<int>(line) + 1); // Scintilla 0 基 → 1 基
        searchPos = line + 1;
    }
    return contracted;
}

void FoldingController::restoreViewState(const QList<int> &contractedLines)
{
    // 对位 restoreViewState（folding.ts:140）：恢复收起状态。逐行 SCI_FOLDLINE CONTRACT；
    // 越界/非折叠父行由 Scintilla 忽略（幂等）。
    for (int line1 : contractedLines)
    {
        if (line1 < 1)
            continue;
        m_editor->send(SCI_FOLDLINE, static_cast<unsigned int>(line1 - 1), SC_FOLDACTION_CONTRACT);
    }
}

void FoldingController::triggerFoldingModelChanged()
{
    // 对位 triggerFoldingModelChanged（folding.ts:238）：外部触发重算。
    onModelChanged();
}

void FoldingController::reveal(int line1)
{
    // 对位 reveal（folding.ts:445）：展开该行所有祖先折叠（基准 reveal 经 hiddenRangeModel
    // 逐层 expand），再滚动到该行。SCI_GETFOLDPARENT 返回该行的最近折叠父行（无则 -1），
    // 迭代向上展开到根。
    if (line1 < 1 || !m_editor)
        return;
    uptr_t line = static_cast<uptr_t>(line1 - 1);
    for (;;)
    {
        const sptr_t parent = m_editor->send(SCI_GETFOLDPARENT, line);
        if (parent < 0)
            break;
        m_editor->send(SCI_FOLDLINE, static_cast<uptr_t>(parent), SC_FOLDACTION_EXPAND);
        line = static_cast<uptr_t>(parent);
    }
    m_editor->send(SCI_GOTOLINE, static_cast<uptr_t>(line1 - 1));
}

const int *FoldingController::foldMarkers() { return kFoldMarkers; }

const int *FoldingController::foldSymbols() { return kFoldSymbols; }

int FoldingController::foldMarkerCount() { return static_cast<int>(sizeof(kFoldMarkers) / sizeof(kFoldMarkers[0])); }

// 对位注册（folding.ts:1241）：registerEditorContribution(FoldingController.ID,
// FoldingController, EditorContributionInstantiation.Eager) —— eager because it uses
// saveViewState/restoreViewState。C++ 静态初始化器承载（语言差异见 editorExtensions.h）。
namespace {
// NOLINTNEXTLINE(bugprone-throwing-static-initialization)：TS 侧为模块顶层注册
// （import 副作用），C++ 侧以静态初始化器承载（载体差异，见 editorExtensions.h）；
// 工厂 lambda 中的 new 不在静态初始化期执行，分配失败由实例化时正常传播。
const bool kFoldingRegistered = [] {
    registerEditorContribution(
        FoldingController::ID,
        [](scintillaeditor::ScintillaEditorWidget *editor) { return new FoldingController(editor, editor); },
        EditorContributionInstantiation::Eager);
    return true;
}();
} // namespace

} // namespace nextpilot::plotscope::editor

#include "folding.h"

#include "ScintillaEditorWidget.h"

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

FoldingController::FoldingController(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
}

void FoldingController::configure()
{
    // ILexer5 机制：SCI_SETILEXER 装入 Lexilla lexer 后，Scintilla 自动调用其 Fold()
    // 计算层级（LexerLua::Fold 已实现）。老式 `fold` 属性只对基于 LexerBase 的 lexer
    // 生效，对继承 DefaultLexer 的 LexerLua 无效，故不下发该属性。
    for (int i = 0; i < foldMarkerCount(); ++i)
        m_editor->send(SCI_MARKERDEFINE, static_cast<uptr_t>(kFoldMarkers[i]),
                       static_cast<sptr_t>(kFoldSymbols[i]));
    m_editor->send(SCI_SETFOLDFLAGS, SC_FOLDFLAG_LINEBEFORE_EXPANDED | SC_FOLDFLAG_LINEAFTER_EXPANDED, 0);
    // 强制一次全文着色，触发 lexer 计算折叠层级（否则首屏前 marker 为空）。
    m_editor->send(SCI_COLOURISE, 0, static_cast<sptr_t>(-1));
}

void FoldingController::toggleOnMarginClick(int line0)
{
    // 对位 VSCode：点击折叠栏切换该行折叠。用 SCI_FOLDLINE 而非 TOGGLEFOLD，
    // 因为 marker 在父行，点击任意折叠标记都按所在行开合。
    m_editor->send(SCI_FOLDLINE, static_cast<unsigned int>(line0), SC_FOLDACTION_TOGGLE);
}

const int *FoldingController::foldMarkers() { return kFoldMarkers; }

const int *FoldingController::foldSymbols() { return kFoldSymbols; }

int FoldingController::foldMarkerCount()
{
    return static_cast<int>(sizeof(kFoldMarkers) / sizeof(kFoldMarkers[0]));
}

} // namespace nextpilot::plotscope::editor

#pragma once

// ScintillaEditUtil.h —— 载体差异助手（非基准文件，登记差异）：
// 基准文本编辑命令（linesOperations/comment/indentation 等）经 ICodeEditor.executeEdits
// / ITextModel 接口改写文本；本仓编辑器为 Scintilla 承载，文本原语走 SCI 消息。
// 本头把各命令单元共同需要的 SCI 读写原语收敛为一处（undo 组、目标范围、行文本），
// 供 contrib 各文本编辑单元复用。

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QPoint>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

// 文本编辑原语助手（全部按字节位置承载，Scintilla 文档坐标）。
namespace scintillaEdit {

// 相邻字符字节位置（对位 MoveOperations.leftPosition/rightPosition 的载体实现，
// cursorMoveOperations.ts:30/:96）：基准按 UTF-16 码元（含代理对）步进，本仓
// Scintilla 文档按 UTF-8 字素步进，经 SCI_POSITIONBEFORE/AFTER 取相邻字符起点（载体差异登记）。
inline int positionBefore(const scintillaeditor::ScintillaEditorWidget *editor, int pos)
{
    return static_cast<int>(editor->send(SCI_POSITIONBEFORE, static_cast<uptr_t>(pos)));
}

inline int positionAfter(const scintillaeditor::ScintillaEditorWidget *editor, int pos)
{
    return static_cast<int>(editor->send(SCI_POSITIONAFTER, static_cast<uptr_t>(pos)));
}

// ---- linesOperations 整块编辑命令（收敛自 contrib 裸 SCI，载体差异登记）----
// 对位基准 linesOperations.ts 各 *Command（CopyLinesCommand / MoveLinesCommand /
// TypeOperations.indent|outdent / DeleteAllLeft|Right / JoinLinesCommand /
// ReplaceCommandThatSelectsText）：基准经 editor.executeCommands(EditOperation) 表达；
// 本仓 Scintilla 承载提供等价内建整块命令，收敛于此。坐标/undo/置位仍走 ICodeEditor /
// ITextModel 契约（见 linesOperations.cpp），仅整块编辑原语落在本载体助手内。

// DuplicateSelectionAction 已收敛到 executeEdits（见 linesOperations.cpp）。

// MoveLinesCommand / indent / outdent / deleteAll / joinLines / duplicateSelection
// 已收敛到 executeEdits（见 linesOperations.cpp）。

// ---- wordOperations 词导航原语（收敛自 contrib 裸 SCI，载体差异登记）----
// 对位基准 wordOperations.ts：MoveWordCommand → WordOperations.moveWordLeft/Right；
// DeleteWordCommand → WordOperations.deleteWordLeft/Right；DeleteInsideWord → deleteInsideWord。
// 基准按 wordSeparators 分类器计算目标位置/删除区间；本仓 Scintilla 词消息承载等价语义。
// nav 归一化：基准 WordEnd → 词末消息（+EXTEND），其余（WordStart/StartFast/Accessibility）→ 词首消息。

// 词导航消息号（wordEnd/extend/left 三布尔，对位 WordNavigationType + inSelectionMode）。
inline int wordNavMessage(bool wordEnd, bool extend, bool left)
{
    if (wordEnd)
    {
        if (left)
            return extend ? SCI_WORDLEFTENDEXTEND : SCI_WORDLEFTEND;
        return extend ? SCI_WORDRIGHTENDEXTEND : SCI_WORDRIGHTEND;
    }
    if (left)
        return extend ? SCI_WORDLEFTEXTEND : SCI_WORDLEFT;
    return extend ? SCI_WORDRIGHTEXTEND : SCI_WORDRIGHT;
}

// 按消息号移动光标（_move() 返回 wordNavMessage 的消息号）。
inline void moveWordByMessage(scintillaeditor::ScintillaEditorWidget *editor, int message) { editor->send(message); }

// 词边界字节位（对位 getWordAtPosition 的 start/end 边界服务；whitespace=false 表示词以空白分隔）。
inline int wordStartPos(const scintillaeditor::ScintillaEditorWidget *editor, int pos, bool whitespace)
{
    return static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, pos, whitespace));
}
inline int wordEndPos(const scintillaeditor::ScintillaEditorWidget *editor, int pos, bool whitespace)
{
    return static_cast<int>(editor->send(SCI_WORDENDPOSITION, pos, whitespace));
}

// 启发式整词删除（whitespaceHeuristics，对位 WordOperations.deleteWordLeft/Right）。
inline void deleteWordLeft(scintillaeditor::ScintillaEditorWidget *editor) { editor->send(SCI_DELWORDLEFT); }
inline void deleteWordRight(scintillaeditor::ScintillaEditorWidget *editor) { editor->send(SCI_DELWORDRIGHT); }

// ---- wordPartOperations 词部分导航原语（对位 wordPartOperations.ts）----
// DeleteWordPartLeft/Right → WordPartOperations.deleteWordPartLeft/Right（本仓以
// WORDPARTLEFT/RIGHT 移动后读位承载"移动-读取-回设"两步）；
// WordPartLeftCommand/RightCommand → MoveWordCommand._move。
inline int wordPartMoveMessage(bool extend, bool left)
{
    if (left)
        return extend ? SCI_WORDPARTLEFTEXTEND : SCI_WORDPARTLEFT;
    return extend ? SCI_WORDPARTRIGHTEXTEND : SCI_WORDPARTRIGHT;
}

// 词部分光标移动并回读新字节位（对位 deleteWordPart* 的移动-读取两步）。
inline int moveWordPart(scintillaeditor::ScintillaEditorWidget *editor, int message)
{
    editor->send(message);
    return static_cast<int>(editor->send(SCI_GETCURRENTPOS));
}

// ---- cursorUndo 滚动行号原语（对位 cursorUndo.ts StackElement.firstLineVisible）----
// 基准保存 scrollTop 的 firstVisibleLine（1 基行号）；本仓契约 getScrollTop 是像素口径，
// 语义不等，故按行号口径收敛于载体助手，避免把行号误当像素。
inline int firstVisibleLine(const scintillaeditor::ScintillaEditorWidget *editor)
{
    return static_cast<int>(editor->send(SCI_GETFIRSTVISIBLELINE)) + 1; // 转 1 基
}

inline void setFirstVisibleLine(scintillaeditor::ScintillaEditorWidget *editor, int line1)
{
    editor->send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(line1 - 1)); // 1 基转 0 基
}

// ---- content widget 定位原语（parameterHints/contentHover/lightBulb）----
// 对位基准 IContentWidget 的 getDomNode 定位面：文档位置 → 屏幕像素。契约无像素定位 API，
// 按 Scintilla 视图坐标换算收敛于载体助手（清零 POINTX/POINTYFROMPOSITION）。
inline QPoint positionPoint(const scintillaeditor::ScintillaEditorWidget *editor, int pos)
{
    const int x = static_cast<int>(editor->send(SCI_POINTXFROMPOSITION, 0, static_cast<uptr_t>(pos)));
    const int y = static_cast<int>(editor->send(SCI_POINTYFROMPOSITION, 0, static_cast<uptr_t>(pos)));
    return QPoint(x, y);
}

// 视口像素 → 最近文档字节位（对位 loadContentHover 的鼠标目标定位；未命中返回 -1）。
// 载体差异登记：Scintilla 以 POSITIONFROMPOINTCLOSE 承载像素命中测试。
inline int positionFromPointClose(const scintillaeditor::ScintillaEditorWidget *editor, int x, int y)
{
    return static_cast<int>(editor->send(SCI_POSITIONFROMPOINTCLOSE, static_cast<uptr_t>(x), static_cast<sptr_t>(y)));
}

// 行高（对位 editor.getOption(EditorOption.lineHeight)）：Scintilla 由 SCI_TEXTHEIGHT 承载，
// ICodeEditor 契约无直接像素行高 getter，故收敛于载体助手。
inline int lineHeightPx(const scintillaeditor::ScintillaEditorWidget *editor)
{
    return static_cast<int>(editor->send(SCI_TEXTHEIGHT, 0));
}

// ---- suggestController 撤销/快照原语（对位 suggestModel.ts KeepAlternativeSuggestions）----
// 基准经 ITextModel.canUndo/undo 与 alternativeVersionId；本仓契约无 undo 面，Scintilla
// 承载，收敛于载体助手（清零 SCI_CANUNDO / SCI_UNDO）。整文档快照走 content()（清零
// SCI_GETTEXTLENGTH / SCI_GETTEXT）。
inline bool canUndo(const scintillaeditor::ScintillaEditorWidget *editor) { return editor->send(SCI_CANUNDO) != 0; }
inline void undoText(scintillaeditor::ScintillaEditorWidget *editor) { editor->send(SCI_UNDO); }
// 全文快照：content() 是非 const override（ITextModel 契约），这里发 const SCI_GETTEXT
// 直接读全文，语义与 content() 等价（含内嵌 \0、按 SCI_GETLENGTH 定长），使 const getter
// 不必为此 const_cast。
inline QByteArray wholeText(const scintillaeditor::ScintillaEditorWidget *editor)
{
    const sptr_t length = editor->send(SCI_GETLENGTH);
    QByteArray buffer(static_cast<int>(length) + 1, Qt::Uninitialized);
    editor->send(SCI_GETTEXT, static_cast<uptr_t>(length) + 1, reinterpret_cast<sptr_t>(buffer.data()));
    buffer.resize(static_cast<int>(length));
    return buffer;
}

// ---- links 链接悬停装饰原语（对位 links.ts LinkOccurrence 下划线装饰）----
// 基准以 IModelDeltaDecoration.inlineClassName 交由 CSS 渲染 .detected-link-active；
// 本仓 Scintilla 承载以 indicator 槽绘制下划线，收敛于载体助手（清零
// SCI_SETINDICATORCURRENT / SCI_INDICSETSTYLE / SCI_INDICSETFORE /
// SCI_INDICATORFILLRANGE / SCI_INDICATORCLEARRANGE）。槽号由调用方登记（kLinkIndicator）。
inline void linkDecorationFill(scintillaeditor::ScintillaEditorWidget *editor, int indicator, int start, int length,
                               int color)
{
    editor->send(SCI_SETINDICATORCURRENT, static_cast<uptr_t>(indicator));
    editor->send(SCI_INDICSETSTYLE, static_cast<uptr_t>(indicator), INDIC_PLAIN);
    editor->send(SCI_INDICSETFORE, static_cast<uptr_t>(indicator), static_cast<uptr_t>(color));
    editor->send(SCI_INDICATORFILLRANGE, static_cast<uptr_t>(start), static_cast<uptr_t>(length));
}

inline void linkDecorationClear(scintillaeditor::ScintillaEditorWidget *editor, int indicator, int start, int length)
{
    editor->send(SCI_SETINDICATORCURRENT, static_cast<uptr_t>(indicator));
    editor->send(SCI_INDICATORCLEARRANGE, static_cast<uptr_t>(start), static_cast<uptr_t>(length));
}

// ---- 光标原语（对位 multicursor.ts InsertCursor* 的 PARAUP/PARADOWN/WORDRIGHT/WORDLEFT）----
// 查找已收敛到 ITextModel.findMatchesLineByLine（承载层 ScintillaTextModel 翻译 SCI 搜索），
// 得位区间经 CursorMoveCommands.addCursorUp/Down 移动光标；本段仅保留光标移动命令。

// 查找标志组合（对位 FindController 的 matchCase/wholeWord/regex 选项 → SCFIND_* 位）。
// 供查找浮层（find/replace）承载使用，contrib 不直接接触 Scintilla 搜索常量。
inline int findFlags(bool matchCase, bool wholeWord, bool regex)
{
    int flags = 0;
    if (matchCase)
        flags |= SCFIND_MATCHCASE;
    if (wholeWord)
        flags |= SCFIND_WHOLEWORD;
    if (regex)
        flags |= SCFIND_REGEXP;
    return flags;
}

// 段落上/下加光标（对位 InsertCursorAbove/Below → CursorMoveCommands.addCursorUp/Down，
// 单光标降级：Scintilla PARAUP/PARADOWN 按段移动当前光标）。
inline void paraUp(scintillaeditor::ScintillaEditorWidget *editor) { editor->send(SCI_PARAUP); }
inline void paraDown(scintillaeditor::ScintillaEditorWidget *editor) { editor->send(SCI_PARADOWN); }

// 词右/左导航（对位 FocusNextCursor/FocusPreviousCursor 的单光标降级）。
inline void wordRight(scintillaeditor::ScintillaEditorWidget *editor) { editor->send(SCI_WORDRIGHT); }
inline void wordLeft(scintillaeditor::ScintillaEditorWidget *editor) { editor->send(SCI_WORDLEFT); }

// ---- folding 折叠视图原语（对位 folding.ts foldingCommands / foldingModel）----
// 基准折叠基于 FoldingModel 区间（getRegionAtLine/toggleCollapsed/setCollapseState），
// 本仓 Scintilla 折叠区间由 lexer 计算，以 GETFOLDLEVEL/FOLDLINE/FOLDALL/FOLDCHILDREN
// 承载等价视图语义，收敛于载体助手（清零 GETFOLDPARENT/GETFOLDLEVEL/FOLDLINE/FOLDALL/
// FOLDCHILDREN）。action 以语义枚举承载（对位基准 collapse/expand/toggle），SC_FOLDACTION_*
// 映射封在助手内；foldLevelNumber 为相对层级（基准 level，1 基）。

enum class FoldAction
{
    Expand,
    Contract,
    Toggle,
};

inline int foldActionMessage(FoldAction action)
{
    return action == FoldAction::Expand     ? SC_FOLDACTION_EXPAND
           : action == FoldAction::Contract ? SC_FOLDACTION_CONTRACT
                                            : SC_FOLDACTION_TOGGLE;
}

// 折叠父行（0 基）；无父返回 -1（对位 getRegionAtLine 的 parent 查询）。
inline int foldParent(scintillaeditor::ScintillaEditorWidget *editor, int line0)
{
    return static_cast<int>(editor->send(SCI_GETFOLDPARENT, static_cast<uptr_t>(line0)));
}

// 折叠层级原始标志（Scintilla 位模式，判定用 isFoldHeader / foldLevelNumber）。
inline int foldLevel(scintillaeditor::ScintillaEditorWidget *editor, int line0)
{
    return static_cast<int>(editor->send(SCI_GETFOLDLEVEL, static_cast<uptr_t>(line0)));
}

// 行折叠态（0 基）：对位 FoldingRegion.isCollapsed。SCI_GETFOLDEXPANDED 为 1 表示展开。
inline bool foldExpanded(scintillaeditor::ScintillaEditorWidget *editor, int line0)
{
    return editor->send(SCI_GETFOLDEXPANDED, static_cast<uptr_t>(line0)) != 0;
}

inline bool isFoldHeader(int level) { return (level & SC_FOLDLEVELHEADERFLAG) != 0; }
inline int foldLevelNumber(int level)
{
    return (level & SC_FOLDLEVELNUMBERMASK) - static_cast<int>(SC_FOLDLEVELBASE) + 1;
}
inline bool hasDeeperFold(int nextLevel)
{
    return isFoldHeader(nextLevel) || (nextLevel & SC_FOLDLEVELNUMBERMASK) > SC_FOLDLEVELBASE;
}

inline void foldLine(scintillaeditor::ScintillaEditorWidget *editor, int line0, FoldAction action)
{
    editor->send(SCI_FOLDLINE, static_cast<uptr_t>(line0), static_cast<uptr_t>(foldActionMessage(action)));
}
inline void foldChildren(scintillaeditor::ScintillaEditorWidget *editor, int line0, FoldAction action)
{
    editor->send(SCI_FOLDCHILDREN, static_cast<uptr_t>(line0), static_cast<uptr_t>(foldActionMessage(action)));
}
inline void foldAll(scintillaeditor::ScintillaEditorWidget *editor, FoldAction action)
{
    editor->send(SCI_FOLDALL, static_cast<uptr_t>(foldActionMessage(action)));
}

// 折叠标记槽位/图元表（对位 folding.ts 的 FOLD_MARKERS / fold markers 配置）：
// 7 个标准槽位（展开/收起/子层/尾部/中间尾/中部/末尾）与对应 Scintilla 符号。
// 表留在载体侧，contrib 不再直接看到 SC_MARKNUM_*/SC_MARK_* 常量。
inline const int *foldMarkerIds()
{
    static const int ids[] = {SC_MARKNUM_FOLDER,     SC_MARKNUM_FOLDEROPEN,    SC_MARKNUM_FOLDERSUB,
                              SC_MARKNUM_FOLDERTAIL, SC_MARKNUM_FOLDERMIDTAIL, SC_MARKNUM_FOLDEROPENMID,
                              SC_MARKNUM_FOLDEREND};
    return ids;
}
inline const int *foldMarkerSymbols()
{
    static const int symbols[] = {SC_MARK_BOXPLUS, SC_MARK_BOXMINUS,          SC_MARK_VLINE,           SC_MARK_LCORNER,
                                  SC_MARK_TCORNER, SC_MARK_BOXMINUSCONNECTED, SC_MARK_BOXPLUSCONNECTED};
    return symbols;
}
inline int foldMarkerCount() { return 7; }

// 折叠标记定义 / 折叠线显示 / 全文着色触发 lexer 折叠层级 / 下一收起折叠行（folding.cpp 载体原语）。
inline void defineFoldMarker(scintillaeditor::ScintillaEditorWidget *editor, int marker, int symbol)
{
    editor->send(SCI_MARKERDEFINE, static_cast<uptr_t>(marker), static_cast<sptr_t>(symbol));
}
inline void setFoldLineFlags(scintillaeditor::ScintillaEditorWidget *editor)
{
    editor->send(SCI_SETFOLDFLAGS, SC_FOLDFLAG_LINEBEFORE_EXPANDED | SC_FOLDFLAG_LINEAFTER_EXPANDED, 0);
}
inline void colouriseAll(scintillaeditor::ScintillaEditorWidget *editor)
{
    editor->send(SCI_COLOURISE, 0, static_cast<sptr_t>(-1));
}
inline int contractedFoldNext(scintillaeditor::ScintillaEditorWidget *editor, int fromLine0)
{
    return static_cast<int>(editor->send(SCI_CONTRACTEDFOLDNEXT, static_cast<uptr_t>(fromLine0)));
}

// ---- zoneWidget 让位/可见性视图原语（对位 zoneWidget.ts ZoneWidget）----
// 基准以 view zone（IContentWidget）占位、revealRange/revealLineNearTop 控制视口；
// 本仓 Scintilla 以 annotation 行注入让位、ENSUREVISIBLE* 控制可见性，收敛于载体助手
// （清零 ANNOTATIONSETTEXT / ANNOTATIONSETSTYLEOFFSET / GETLINEVISIBLE /
// ENSUREVISIBLEENFORCEPOLICY / ENSUREVISIBLE / SETFIRSTVISIBLELINE）。坐标→字节位走
// 契约 getOffsetAt；坐标→像素复用 positionPoint；行高复用 lineHeightPx。

// annotation 让位文本（line0 为 0 基行；text=nullptr 表示彻底清除该行 annotation）。
inline void setAnnotationText(scintillaeditor::ScintillaEditorWidget *editor, int line0, const QByteArray &text)
{
    editor->send(SCI_ANNOTATIONSETTEXT, static_cast<uptr_t>(line0), reinterpret_cast<sptr_t>(text.constData()));
}
inline void clearAnnotationText(scintillaeditor::ScintillaEditorWidget *editor, int line0)
{
    editor->send(SCI_ANNOTATIONSETTEXT, static_cast<uptr_t>(line0), static_cast<sptr_t>(0));
}
inline void setAnnotationStyleOffset(scintillaeditor::ScintillaEditorWidget *editor, int line0, int style)
{
    editor->send(SCI_ANNOTATIONSETSTYLEOFFSET, static_cast<uptr_t>(line0), static_cast<uptr_t>(style));
}
inline void clearAllAnnotations(scintillaeditor::ScintillaEditorWidget *editor)
{
    editor->send(SCI_ANNOTATIONCLEARALL, 0, 0);
}
inline void setAnnotationsVisible(scintillaeditor::ScintillaEditorWidget *editor, bool visible)
{
    editor->send(SCI_ANNOTATIONSETVISIBLE, static_cast<uptr_t>(visible ? ANNOTATION_STANDARD : ANNOTATION_HIDDEN), 0);
}
inline bool isLineVisible(const scintillaeditor::ScintillaEditorWidget *editor, int line0)
{
    return editor->send(SCI_GETLINEVISIBLE, static_cast<uptr_t>(line0)) != 0;
}

// 视口可见性：确保起始行按策略可见、末行可见（对位 revealRange/revealLineNearTop）。
inline void ensureVisibleEnforcePolicy(scintillaeditor::ScintillaEditorWidget *editor, int line0)
{
    editor->send(SCI_ENSUREVISIBLEENFORCEPOLICY, static_cast<uptr_t>(line0));
}
inline void ensureVisible(scintillaeditor::ScintillaEditorWidget *editor, int line0)
{
    editor->send(SCI_ENSUREVISIBLE, static_cast<uptr_t>(line0));
}

} // namespace scintillaEdit

} // namespace nextpilot::plotscope::editor

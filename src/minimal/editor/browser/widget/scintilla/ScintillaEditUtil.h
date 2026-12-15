#pragma once

// ScintillaEditUtil.h —— 载体差异助手（非基准文件，登记差异）：
// 基准文本编辑命令（linesOperations/comment/indentation 等）经 ICodeEditor.executeEdits
// / ITextModel 接口改写文本；本仓编辑器为 Scintilla 承载，文本原语走 SCI 消息。
// 本头把各命令单元共同需要的 SCI 读写原语收敛为一处（undo 组、目标范围、行文本），
// 供 contrib 各文本编辑单元复用。

#include <QByteArray>
#include <QList>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

// 文本编辑原语助手（全部按字节位置承载，Scintilla 文档坐标）。
namespace scintillaEdit {

// SCI 起止字节范围内的文本（[start, end)）。
inline QByteArray rangeText(scintillaeditor::ScintillaEditorWidget *editor, int start, int end)
{
    if (end <= start)
        return QByteArray();
    editor->send(SCI_SETTARGETRANGE, start, end);
    const sptr_t len = editor->send(SCI_GETTARGETTEXT);
    QByteArray text(static_cast<int>(len) + 1, '\0');
    editor->send(SCI_GETTARGETTEXT, 0, reinterpret_cast<sptr_t>(text.data()));
    text.truncate(static_cast<int>(len));
    return text;
}

// [start, end) 替换为 text（包 SCI_BEGINUNDOACTION 组，对位基准 executeEdits 的
// undo stop 语义）。返回替换后的插入点（text 末尾对应位置）。
inline int replaceRange(scintillaeditor::ScintillaEditorWidget *editor, int start, int end, const QByteArray &text)
{
    editor->send(SCI_BEGINUNDOACTION);
    editor->send(SCI_SETTARGETRANGE, start, end);
    // SCI_REPLACETARGET(wParam=长度)：-1 = 按 NUL 结尾取串长；传显式长度（0 = 空
    // 插入语义，误用会把整个 target 删空——实测踩坑登记）。
    editor->send(SCI_REPLACETARGET, text.size(), reinterpret_cast<sptr_t>(text.constData()));
    const int caret = start + static_cast<int>(text.size());
    editor->send(SCI_ENDUNDOACTION);
    return caret;
}

// 1 基行号的行首/行末字节位置（行末不含换行符，对位基准 LineRange 的 endExclusive 语义）。
inline int lineStartPos(scintillaeditor::ScintillaEditorWidget *editor, int line1)
{
    return static_cast<int>(editor->send(SCI_POSITIONFROMLINE, line1 - 1));
}

inline int lineEndPos(scintillaeditor::ScintillaEditorWidget *editor, int line1)
{
    return static_cast<int>(editor->send(SCI_GETLINEENDPOSITION, line1 - 1));
}

// 1 基行闭区间 [startLine1, endLine1] 的行文本集合（不含行尾 EOL）。
inline QList<QByteArray> lineTexts(scintillaeditor::ScintillaEditorWidget *editor, int startLine1, int endLine1)
{
    QList<QByteArray> out;
    for (int line = startLine1; line <= endLine1; ++line)
    {
        const int s = lineStartPos(editor, line);
        const int e = lineEndPos(editor, line);
        out.append(rangeText(editor, s, e));
    }
    return out;
}

// 行闭区间整块替换（含行间 EOL，用文档 EOL 拼接）。行数可与原来不同（增删行）。
inline void replaceLines(scintillaeditor::ScintillaEditorWidget *editor, int startLine1, int endLine1,
                         const QList<QByteArray> &newLines)
{
    const int s = lineStartPos(editor, startLine1);
    const int e = endLine1 <= startLine1 && newLines.isEmpty()
                      ? lineStartPos(editor, startLine1)
                      : (endLine1 >= startLine1 ? lineEndPos(editor, endLine1) : s);
    // 基准整行替换边界：到 endLine 行末（不含该行 EOL）；删行时需要吞掉末行 EOL，
    // 由调用方决定——这里保持"不含 EOL"语义，删行由 range 覆盖 EOL 的调用方处理。
    const QByteArray eol(editor->send(SCI_GETEOLMODE) == SC_EOL_CRLF ? "\r\n"
                         : editor->send(SCI_GETEOLMODE) == SC_EOL_CR ? "\r"
                                                                     : "\n");
    QByteArray joined;
    for (int i = 0; i < newLines.size(); ++i)
    {
        if (i > 0)
            joined += eol;
        joined += newLines.at(i);
    }
    replaceRange(editor, s, e, joined);
}

// 当前选区字节区间（[selStart, selEnd)）。
inline void selectionRange(scintillaeditor::ScintillaEditorWidget *editor, int &start, int &end)
{
    start = static_cast<int>(editor->send(SCI_GETSELECTIONSTART));
    end = static_cast<int>(editor->send(SCI_GETSELECTIONEND));
}

} // namespace scintillaEdit

} // namespace nextpilot::plotscope::editor

#include "FindController.h"

#include "AbstractTextEditor.h"

#include <QTextCursor>
#include <QTextDocument>

namespace nextpilot::plotscope::workbench::files {

namespace {
// 命中计数与批量替换的上限：不为超长文件付出无界线性代价。
constexpr int kMaxMatchCount = 5000;

QTextDocument::FindFlags findFlags(bool previous, bool caseSensitive, bool wholeWord)
{
    QTextDocument::FindFlags flags;
    if (previous)
        flags |= QTextDocument::FindBackward;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    if (wholeWord)
        flags |= QTextDocument::FindWholeWords;
    return flags;
}
} // namespace

FindController::FindController(AbstractTextEditor *editor) : m_editor(editor) {}

bool FindController::find(const QString &query, bool previous, bool caseSensitive, bool wholeWord)
{
    if (query.isEmpty() || !m_editor->document())
        return false;
    const QTextDocument::FindFlags flags = findFlags(previous, caseSensitive, wholeWord);
    const QTextCursor found = m_editor->document()->find(query, m_editor->textCursor(), flags);
    if (!found.isNull())
    {
        m_editor->setTextCursor(found);
        m_editor->centerCursor();
        return true;
    }
    // 到底/到顶后从另一端再找一次，和 VSCode 的循环查找一致。
    QTextCursor wrap(m_editor->document());
    if (previous)
        wrap.movePosition(QTextCursor::End);
    const QTextCursor wrapped = m_editor->document()->find(query, wrap, flags);
    if (wrapped.isNull())
        return false;
    m_editor->setTextCursor(wrapped);
    m_editor->centerCursor();
    return true;
}

int FindController::matchesCount(const QString &query, bool caseSensitive, bool wholeWord) const
{
    if (query.isEmpty() || !m_editor->document())
        return 0;
    const QTextDocument::FindFlags flags = findFlags(false, caseSensitive, wholeWord);
    int count = 0;
    QTextCursor cursor(m_editor->document());
    while (count < kMaxMatchCount)
    {
        const QTextCursor found = m_editor->document()->find(query, cursor, flags);
        if (found.isNull())
            break;
        ++count;
        cursor = found;
    }
    return count;
}

bool FindController::replace(const QString &query, const QString &replacement, bool caseSensitive, bool wholeWord)
{
    if (query.isEmpty() || m_editor->isReadOnly())
        return false;
    QTextCursor cursor = m_editor->textCursor();
    const QString selected = cursor.selectedText();
    const bool sameSelection = caseSensitive ? selected == query : selected.compare(query, Qt::CaseInsensitive) == 0;
    // 全词模式下，手选的一段也要落在词边界内，否则去找下一处，与 FindWholeWords 口径一致。
    const bool atWordBoundary = [&]() {
        if (!wholeWord)
            return true;
        const int start = cursor.selectionStart();
        const int end = cursor.selectionEnd();
        const auto isWordChar = [](QChar ch) { return ch.isLetterOrNumber() || ch == QLatin1Char('_'); };
        const QChar before = start > 0 ? m_editor->document()->characterAt(start - 1) : QChar();
        const QChar after = m_editor->document()->characterAt(end);
        return !isWordChar(before) && !isWordChar(after);
    }();
    if (!cursor.hasSelection() || !sameSelection || !atWordBoundary)
    {
        if (!find(query, false, caseSensitive, wholeWord))
            return false;
        cursor = m_editor->textCursor();
        if (!cursor.hasSelection())
            return false;
    }
    cursor.insertText(replacement);
    return true;
}

int FindController::replaceAll(const QString &query, const QString &replacement, bool caseSensitive, bool wholeWord)
{
    if (query.isEmpty() || m_editor->isReadOnly() || !m_editor->document())
        return 0;
    const QTextDocument::FindFlags flags = findFlags(false, caseSensitive, wholeWord);
    int replaced = 0;
    QTextCursor cursor(m_editor->document());
    cursor.beginEditBlock();
    while (replaced < kMaxMatchCount)
    {
        const QTextCursor found = m_editor->document()->find(query, cursor, flags);
        if (found.isNull())
            break;
        cursor = found;
        cursor.insertText(replacement);
        ++replaced;
    }
    cursor.endEditBlock();
    return replaced;
}

} // namespace nextpilot::plotscope::workbench::files

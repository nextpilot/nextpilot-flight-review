#include "editor/contrib/quickAccess/browser/gotoLineQuickAccess.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

void AbstractGotoLineQuickAccessProvider::toRange(int lineNumber, int column, core::Range &out)
{
    // 对位 gotoLineQuickAccess.ts :170-176 toRange：单点 range（默认 1,1）。
    out.startLineNumber = lineNumber < 1 ? 1 : lineNumber;
    out.startColumn = column < 1 ? 1 : column;
    out.endLineNumber = out.startLineNumber;
    out.endColumn = out.startColumn;
}

AbstractGotoLineQuickAccessProvider::ParsedPosition
AbstractGotoLineQuickAccessProvider::parsePosition(scintillaeditor::ScintillaEditorWidget *editor,
                                                   const QString &value) const
{
    // 对位 :118-170 parsePosition（逐字语义）。无模型 → 提示语路径。
    ParsedPosition out;
    if (!editor || !editor->hasModel())
    {
        out.label = QStringLiteral("Open a text editor first to go to a line or an offset.");
        return out;
    }

    // Support ::<offset> notation（基准 :126-158）。
    if (value.startsWith(QStringLiteral(":")))
    {
        out.inOffsetMode = true;
        bool ok = false;
        long offset = value.mid(1).toLong(&ok);
        const long maxOffset = static_cast<long>(editor->send(SCI_GETTEXTLENGTH));
        if (!ok)
        {
            // No valid offset specified → 提示语（1/0 基两版文案，基准 :135-141）。
            out.label = m_useZeroBasedOffset
                            ? QStringLiteral("Type a character position to go to (from 0 to %1).").arg(maxOffset - 1)
                            : QStringLiteral("Type a character position to go to (from 1 to %1).").arg(maxOffset);
            return out;
        }
        const bool reverse = offset < 0;
        if (!m_useZeroBasedOffset)
            offset -= (offset < 0 ? -1 : 1); // 1 基 → 0 基（基准 Math.sign 语义）
        if (reverse)
            offset = maxOffset + offset; // 负偏移反向计数（基准 :145-150）
        offset = qBound<long>(0, offset, maxOffset);
        // offset → 行列：Scintilla 位置即字节偏移（恒等承载，基准 model.getPositionAt 语义）。
        const long pos = offset;
        out.lineNumber = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, pos)) + 1;
        out.column = static_cast<int>(editor->send(SCI_GETCOLUMN, pos)) + 1;
        out.label = QStringLiteral("Go to offset %1.").arg(offset);
        return out;
    }

    // 'l' / 'l:c' 行列语法（基准 :162-170）。
    const QStringList parts = value.split(QLatin1Char(':'));
    bool okLine = false;
    long line = parts.isEmpty() ? 0 : parts.first().toLong(&okLine);
    if (!okLine || line < 1)
    {
        out.label = QStringLiteral("Type a line number between 1 and %1 to navigate to.")
                        .arg(static_cast<int>(editor->send(SCI_GETLINECOUNT)));
        return out;
    }
    const long maxLine = static_cast<long>(editor->send(SCI_GETLINECOUNT));
    if (line > maxLine)
    {
        out.label =
            QStringLiteral("To go beyond line %1, type a line number between 1 and %1.").arg(static_cast<int>(maxLine));
        line = maxLine;
    }
    out.lineNumber = static_cast<int>(line);
    long column = 1;
    if (parts.size() > 1)
    {
        bool okCol = false;
        column = parts.at(1).toLong(&okCol);
        if (okCol && column >= 1)
            out.column = static_cast<int>(column);
        else
            out.column = 1;
    }
    else
    {
        out.column = 1;
    }
    return out;
}

bool AbstractGotoLineQuickAccessProvider::provideWithTextEditor(const QuickAccessTextEditorContext &context,
                                                                const QString &query, QString &)
{
    // 对位 :96-160 provideWithTextEditor：去前缀 → parsePosition → 命中则 reveal + 装饰。
    const QString input = query.trimmed();
    if (!input.startsWith(QLatin1String(GO_TO_LINE_PREFIX)))
        return true; // 无前缀（外层按 prefix 分派，防御面）
    const ParsedPosition parsed = parsePosition(context.editor, input.mid(1));
    if (parsed.lineNumber < 1)
        return true; // 无效：基准清装饰路径（无动作）
    core::Range range;
    toRange(parsed.lineNumber, parsed.column, range);
    goToLocation(context.editor, range, false);
    addDecorations(context.editor, parsed.lineNumber, parsed.column);
    return true;
}

} // namespace nextpilot::plotscope::editor

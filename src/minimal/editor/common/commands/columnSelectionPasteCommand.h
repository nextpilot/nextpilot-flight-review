#pragma once

// 对位 VSCode src/vs/editor/common/commands/columnSelectionPasteCommand.ts：
// ColumnSelectionPasteCommand implements ICommand（列选择块粘贴）。
// 类名、构造参数、字段、方法名逐字对齐基准。
// C++ 承载差异：computeCursorState 返回 ICursorState（本仓 ICommand 契约，基准返回 Selection）。

#include "editor/common/core/cursorColumns.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"
#include "editor/common/commands/replaceCommand.h"

#include <QStringList>

namespace nextpilot::plotscope::editor::commands {

// 对位 columnSelectionPasteCommand.ts :14 ColumnSelectionPasteCommand implements ICommand。
class ColumnSelectionPasteCommand : public ICommand
{
public:
    ColumnSelectionPasteCommand(const core::Selection &selection, const QStringList &text, int tabSize, bool overtype)
        : m_selection(selection), m_text(text), m_tabSize(tabSize), m_overtype(overtype)
    {
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        const int visibleColumn = core::CursorColumns::visibleColumnFromColumn(
            model->getLineContent(m_selection.startLineNumber), m_selection.startColumn, m_tabSize);
        const QStringList text = padTextToBlockWidth(visibleColumn);
        const int lineCount = model->getLineCount();

        for (int i = 0; i < text.size(); i++)
        {
            const int lineNumber = m_selection.endLineNumber + i;
            if (lineNumber > lineCount)
            {
                const int endColumn = model->getLineMaxColumn(lineCount);
                const QString padding(visibleColumn, u' ');
                QString appendedText =
                    QStringLiteral("\n") + padding + QStringList(text.mid(i)).join(QStringLiteral("\n") + padding);
                builder.addTrackedEditOperation(core::Range(lineCount, endColumn, lineCount, endColumn), appendedText);
                break;
            }

            core::Range range;
            QString lineText = text.at(i);
            if (i == 0)
            {
                range = m_selection;
            }
            else
            {
                const QString lineContent = model->getLineContent(lineNumber);
                const int column = core::CursorColumns::columnFromVisibleColumn(lineContent, visibleColumn, m_tabSize);
                range = core::Range(lineNumber, column, lineNumber, column);
                if (column == model->getLineMaxColumn(lineNumber))
                {
                    const int endVisibleColumn =
                        core::CursorColumns::visibleColumnFromColumn(lineContent, column, m_tabSize);
                    lineText = QString(qMax(0, visibleColumn - endVisibleColumn), u' ') + lineText;
                }
            }
            if (m_overtype)
            {
                ReplaceOvertypeCommand cmd(range, lineText);
                cmd.getEditOperations(model, builder);
            }
            else
            {
                ReplaceCommand cmd(range, lineText);
                cmd.getEditOperations(model, builder);
            }
        }
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const auto operations = helper.getInverseEditOperations();
        const core::Range lastRange = operations.last().range;
        const core::Position pos = lastRange.getEndPosition();
        ICursorState st;
        st.selectionStart = pos;
        st.position = pos;
        return st;
    }

private:
    // 对位 ColumnSelectionPasteCommand._padTextToBlockWidth(visibleColumn)（:56）。
    QStringList padTextToBlockWidth(int visibleColumn) const
    {
        const QString prefix(visibleColumn, u' ');
        QList<int> endVisibleColumns;
        int blockEndVisibleColumn = visibleColumn;

        for (const QString &txt : m_text)
        {
            const QString textWithPrefix = prefix + txt;
            const int endVisibleColumn =
                core::CursorColumns::visibleColumnFromColumn(textWithPrefix, textWithPrefix.size() + 1, m_tabSize);
            endVisibleColumns.append(endVisibleColumn);
            blockEndVisibleColumn = qMax(blockEndVisibleColumn, endVisibleColumn);
        }

        QStringList result;
        for (int i = 0; i < m_text.size(); i++)
        {
            result.append(m_text.at(i) + QString(blockEndVisibleColumn - endVisibleColumns.at(i), u' '));
        }
        return result;
    }

    core::Selection m_selection;
    QStringList m_text;
    int m_tabSize = 0;
    bool m_overtype = false;
};

} // namespace nextpilot::plotscope::editor::commands

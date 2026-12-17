#pragma once

// 对位 VSCode src/vs/editor/common/commands/trimTrailingWhitespaceCommand.ts：
// TrimTrailingWhitespaceCommand implements ICommand + 自由函数 trimTrailingWhitespace。
// 类名、构造参数、字段、方法名逐字对齐基准。
// C++ 承载差异（文件头登记）：
//   ISingleEditOperation[] → QList<core::ISingleEditOperation>（text 用 std::optional<QString>）；
//   EditOperation.delete    → EditOperation::delete_（C++ delete 关键字规避）；
//   本仓 ITextModel 无 tokenization/StandardTokenType，trimInRegexesAndStrings=false 时的
//   "跳过字符串/正则行" 分支降级为不跳过（等价于全行参与 trim）；字段仍一比一保留。

#include "base/common/strings.h"
#include "editor/common/core/editOperation.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"

#include <QList>
#include <QString>

#include <algorithm>

namespace nextpilot::plotscope::editor::commands {

// 前置声明（类方法先于定义使用，对位 :29 trimTrailingWhitespace）。
QList<core::ISingleEditOperation> trimTrailingWhitespace(ITextModel *model, QList<core::Position> cursors,
                                                         bool trimInRegexesAndStrings);

// 对位 trimTrailingWhitespaceCommand.ts :7 TrimTrailingWhitespaceCommand implements ICommand。
class TrimTrailingWhitespaceCommand : public ICommand
{
public:
    TrimTrailingWhitespaceCommand(const core::Selection &selection, const QList<core::Position> &cursors,
                                  bool trimInRegexesAndStrings)
        : m_selection(selection), m_cursors(cursors), m_trimInRegexesAndStrings(trimInRegexesAndStrings)
    {
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        QList<core::ISingleEditOperation> ops = trimTrailingWhitespace(model, m_cursors, m_trimInRegexesAndStrings);
        for (const core::ISingleEditOperation &op : ops)
        {
            builder.addEditOperation(op.range, op.text.value_or(QString{}));
        }
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        const core::Selection sel = helper.getTrackedSelection(QString{});
        ICursorState st;
        st.inSelectionMode = true;
        st.selectionStart = sel.getSelectionStart();
        st.position = sel.getPosition();
        return st;
    }

private:
    core::Selection m_selection;
    QList<core::Position> m_cursors;
    bool m_trimInRegexesAndStrings = false;
};

// 对位 trimTrailingWhitespaceCommand.ts :29 trimTrailingWhitespace(model, cursors, trimInRegexesAndStrings)。
inline QList<core::ISingleEditOperation> trimTrailingWhitespace(ITextModel *model, QList<core::Position> cursors,
                                                                bool trimInRegexesAndStrings)
{
    Q_UNUSED(trimInRegexesAndStrings); // 本仓无 tokenization，跳过字符串/正则分支不可判定

    // Sort cursors ascending
    std::sort(cursors.begin(), cursors.end(), [](const core::Position &a, const core::Position &b) {
        if (a.lineNumber == b.lineNumber)
        {
            return a.column < b.column;
        }
        return a.lineNumber < b.lineNumber;
    });

    // Reduce multiple cursors on the same line and only keep the last one
    for (int i = cursors.size() - 2; i >= 0; i--)
    {
        if (cursors.at(i).lineNumber == cursors.at(i + 1).lineNumber)
        {
            cursors.removeAt(i);
        }
    }

    QList<core::ISingleEditOperation> r;
    int cursorIndex = 0;
    const int cursorLen = cursors.size();

    for (int lineNumber = 1, lineCount = model->getLineCount(); lineNumber <= lineCount; lineNumber++)
    {
        const QString lineContent = model->getLineContent(lineNumber);
        const int maxLineColumn = lineContent.size() + 1;
        int minEditColumn = 0;

        if (cursorIndex < cursorLen && cursors.at(cursorIndex).lineNumber == lineNumber)
        {
            minEditColumn = cursors.at(cursorIndex).column;
            cursorIndex++;
            if (minEditColumn == maxLineColumn)
            {
                continue;
            }
        }

        if (lineContent.isEmpty())
        {
            continue;
        }

        const int lastNonWhitespaceIndex = foundation::strings::lastNonWhitespaceIndex(lineContent);

        int fromColumn = 0;
        if (lastNonWhitespaceIndex == -1)
        {
            fromColumn = 1;
        }
        else if (lastNonWhitespaceIndex != lineContent.size() - 1)
        {
            fromColumn = lastNonWhitespaceIndex + 2;
        }
        else
        {
            continue;
        }

        fromColumn = qMax(minEditColumn, fromColumn);
        r.append(core::EditOperation::delete_(core::Range(lineNumber, fromColumn, lineNumber, maxLineColumn)));
    }

    return r;
}

} // namespace nextpilot::plotscope::editor::commands

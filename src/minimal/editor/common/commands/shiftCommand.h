#pragma once

// 对位 VSCode src/vs/editor/common/commands/shiftCommand.ts：ShiftCommand implements ICommand
// （行缩进/反缩进）。接口 IShiftCommandOpts、静态工具 unshiftIndent/shiftIndent、
// 字段与方法名逐字对齐基准。
// C++ 承载差异（文件头登记）：
//   EditorAutoIndentStrategy（本仓未搬，config/editorOptions）→ int 承载 IShiftCommandOpts.autoIndent；
//   @ILanguageConfigurationService 注入 → 构造期可空指针，getEnterAction 微调分支在服务缺失时跳过；
//   computeCursorState 返回 ICursorState（本仓 ICommand 契约，基准返回 Selection）。

#include "base/common/charCode.h"
#include "base/common/strings.h"
#include "editor/common/core/cursorColumns.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"

#include <QHash>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::editor::commands {

// 前向声明：本仓尚未搬运 ILanguageConfigurationService，仅以指针占位注入。
class ILanguageConfigurationService;

// 对位 shiftCommand.ts :15 IShiftCommandOpts。
struct IShiftCommandOpts
{
    bool isUnshift = false;
    int tabSize = 0;
    int indentSize = 0;
    bool insertSpaces = false;
    bool useTabStops = false;
    int autoIndent = 0; // 对位 EditorAutoIndentStrategy（本仓未搬，int 承载）
};

// 对位 shiftCommand.ts :32 ShiftCommand implements ICommand。
class ShiftCommand : public ICommand
{
public:
    // 对位 ShiftCommand.unshiftIndent(line, column, tabSize, indentSize, insertSpaces)（:45）。
    static QString unshiftIndent(const QString &line, int column, int tabSize, int indentSize, bool insertSpaces)
    {
        const int contentStartVisibleColumn = core::CursorColumns::visibleColumnFromColumn(line, column, tabSize);
        if (insertSpaces)
        {
            const QString indent = cachedStringRepeat(QStringLiteral(" "), indentSize);
            const int desiredTabStop = core::CursorColumns::prevIndentTabStop(contentStartVisibleColumn, indentSize);
            const int indentCount = desiredTabStop / indentSize;
            return cachedStringRepeat(indent, indentCount);
        }
        const QString indent = QStringLiteral("\t");
        const int desiredTabStop = core::CursorColumns::prevRenderTabStop(contentStartVisibleColumn, tabSize);
        const int indentCount = desiredTabStop / tabSize;
        return cachedStringRepeat(indent, indentCount);
    }

    // 对位 ShiftCommand.shiftIndent(line, column, tabSize, indentSize, insertSpaces)（:62）。
    static QString shiftIndent(const QString &line, int column, int tabSize, int indentSize, bool insertSpaces)
    {
        const int contentStartVisibleColumn = core::CursorColumns::visibleColumnFromColumn(line, column, tabSize);
        if (insertSpaces)
        {
            const QString indent = cachedStringRepeat(QStringLiteral(" "), indentSize);
            const int desiredTabStop = core::CursorColumns::nextIndentTabStop(contentStartVisibleColumn, indentSize);
            const int indentCount = desiredTabStop / indentSize;
            return cachedStringRepeat(indent, indentCount);
        }
        const QString indent = QStringLiteral("\t");
        const int desiredTabStop = core::CursorColumns::nextRenderTabStop(contentStartVisibleColumn, tabSize);
        const int indentCount = desiredTabStop / tabSize;
        return cachedStringRepeat(indent, indentCount);
    }

    ShiftCommand(const core::Selection &range, const IShiftCommandOpts &opts,
                 ILanguageConfigurationService *languageConfigurationService = nullptr)
        : m_opts(opts), m_selection(range), m_languageConfigurationService(languageConfigurationService)
    {
    }

    void getEditOperations(ITextModel *model, IEditOperationBuilder &builder) override
    {
        int startLine = m_selection.startLineNumber;
        int endLine = m_selection.endLineNumber;
        if (m_selection.endColumn == 1 && startLine != endLine)
        {
            endLine = endLine - 1;
        }

        const int tabSize = m_opts.tabSize;
        const int indentSize = m_opts.indentSize;
        const bool insertSpaces = m_opts.insertSpaces;
        const bool shouldIndentEmptyLines = (startLine == endLine);

        if (m_opts.useTabStops)
        {
            if (m_selection.isEmpty() && isWhitespaceOnly(model->getLineContent(startLine)))
            {
                m_useLastEditRangeForCursorEndPosition = true;
            }
            int previousLineExtraSpaces = 0;
            int extraSpaces = 0;
            for (int lineNumber = startLine; lineNumber <= endLine; lineNumber++, previousLineExtraSpaces = extraSpaces)
            {
                extraSpaces = 0;
                const QString lineText = model->getLineContent(lineNumber);
                int indentationEndIndex = foundation::strings::firstNonWhitespaceIndex(lineText);

                if (m_opts.isUnshift && (lineText.isEmpty() || indentationEndIndex == 0))
                {
                    continue;
                }
                if (!shouldIndentEmptyLines && !m_opts.isUnshift && lineText.isEmpty())
                {
                    continue;
                }
                if (indentationEndIndex == -1)
                {
                    indentationEndIndex = lineText.size();
                }
                Q_UNUSED(previousLineExtraSpaces); // getEnterAction 微调依赖未搬服务，跳过

                if (m_opts.isUnshift && indentationEndIndex == 0)
                {
                    continue;
                }

                QString desiredIndent;
                if (m_opts.isUnshift)
                {
                    desiredIndent = unshiftIndent(lineText, indentationEndIndex + 1, tabSize, indentSize, insertSpaces);
                }
                else
                {
                    desiredIndent = shiftIndent(lineText, indentationEndIndex + 1, tabSize, indentSize, insertSpaces);
                }

                addEditOperation(builder, core::Range(lineNumber, 1, lineNumber, indentationEndIndex + 1),
                                 desiredIndent);
                if (lineNumber == startLine && !m_selection.isEmpty())
                {
                    m_selectionStartColumnStaysPut = (m_selection.startColumn <= indentationEndIndex + 1);
                }
            }
        }
        else
        {
            // 载体差异：本仓 ITextModel 无 getLineLength，等价于 getLineContent 为空。
            if (!m_opts.isUnshift && m_selection.isEmpty() && model->getLineContent(startLine).isEmpty())
            {
                m_useLastEditRangeForCursorEndPosition = true;
            }
            const QString oneIndent =
                insertSpaces ? cachedStringRepeat(QStringLiteral(" "), indentSize) : QStringLiteral("\t");
            for (int lineNumber = startLine; lineNumber <= endLine; lineNumber++)
            {
                const QString lineText = model->getLineContent(lineNumber);
                int indentationEndIndex = foundation::strings::firstNonWhitespaceIndex(lineText);

                if (m_opts.isUnshift && (lineText.isEmpty() || indentationEndIndex == 0))
                {
                    continue;
                }
                if (!shouldIndentEmptyLines && !m_opts.isUnshift && lineText.isEmpty())
                {
                    continue;
                }
                if (indentationEndIndex == -1)
                {
                    indentationEndIndex = lineText.size();
                }
                if (m_opts.isUnshift && indentationEndIndex == 0)
                {
                    continue;
                }

                if (m_opts.isUnshift)
                {
                    indentationEndIndex = qMin(indentationEndIndex, indentSize);
                    for (int i = 0; i < indentationEndIndex; i++)
                    {
                        if (lineText.at(i).unicode() == static_cast<unsigned int>(foundation::CharCode::Tab))
                        {
                            indentationEndIndex = i + 1;
                            break;
                        }
                    }
                    addEditOperation(builder, core::Range(lineNumber, 1, lineNumber, indentationEndIndex + 1),
                                     QString{});
                }
                else
                {
                    addEditOperation(builder, core::Range(lineNumber, 1, lineNumber, 1), oneIndent);
                    if (lineNumber == startLine && !m_selection.isEmpty())
                    {
                        m_selectionStartColumnStaysPut = (m_selection.startColumn == 1);
                    }
                }
            }
        }
    }

    ICursorState computeCursorState(ITextModel *model, const ICursorStateComputerData &helper) override
    {
        Q_UNUSED(model);
        if (m_useLastEditRangeForCursorEndPosition)
        {
            const auto ops = helper.getInverseEditOperations();
            const core::Range last = ops.first().range;
            core::Selection sel(last.endLineNumber, last.endColumn, last.endLineNumber, last.endColumn);
            ICursorState st;
            st.selectionStart = sel.getSelectionStart();
            st.position = sel.getPosition();
            return st;
        }
        const core::Selection result = helper.getTrackedSelection(QString{});
        if (m_selectionStartColumnStaysPut)
        {
            const int initialStartColumn = m_selection.startColumn;
            if (result.startColumn <= initialStartColumn)
            {
                ICursorState st;
                st.selectionStart = result.getSelectionStart();
                st.position = result.getPosition();
                return st;
            }
            core::Selection sel;
            if (result.getDirection() == core::SelectionDirection::LTR)
            {
                sel =
                    core::Selection(result.startLineNumber, initialStartColumn, result.endLineNumber, result.endColumn);
            }
            else
            {
                sel =
                    core::Selection(result.endLineNumber, result.endColumn, result.startLineNumber, initialStartColumn);
            }
            ICursorState st;
            st.selectionStart = sel.getSelectionStart();
            st.position = sel.getPosition();
            return st;
        }
        ICursorState st;
        st.selectionStart = result.getSelectionStart();
        st.position = result.getPosition();
        return st;
    }

private:
    static QString cachedStringRepeat(const QString &str, int count)
    {
        if (count <= 0)
        {
            return QString{};
        }
        return str.repeated(count);
    }

    static bool isWhitespaceOnly(const QString &line)
    {
        return foundation::strings::firstNonWhitespaceIndex(line) == -1;
    }

    void addEditOperation(IEditOperationBuilder &builder, const core::Range &range, const QString &text)
    {
        if (m_useLastEditRangeForCursorEndPosition)
        {
            builder.addTrackedEditOperation(range, text);
        }
        else
        {
            builder.addEditOperation(range, text);
        }
    }

    IShiftCommandOpts m_opts;
    core::Selection m_selection;
    ILanguageConfigurationService *m_languageConfigurationService = nullptr;
    bool m_useLastEditRangeForCursorEndPosition = false;
    bool m_selectionStartColumnStaysPut = false;
};

} // namespace nextpilot::plotscope::editor::commands

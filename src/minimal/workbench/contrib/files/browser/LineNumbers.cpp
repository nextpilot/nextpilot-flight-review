#include "LineNumbers.h"

#include "AbstractTextEditor.h"

#include <QSize>

namespace nextpilot::plotscope::workbench::files {

LineNumbers::LineNumbers(AbstractTextEditor *editor) : QWidget(editor), m_editor(editor)
{
    setObjectName(QStringLiteral("workbench.editor.lineNumbers"));
    setCursor(Qt::ArrowCursor);
    // 行号栏只做展示，不参与焦点链；点击与滚轮交给编辑器。
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
}

QSize LineNumbers::sizeHint() const { return QSize(m_editor->lineNumbersWidth(), 0); }

void LineNumbers::paintEvent(QPaintEvent *event) { m_editor->paintLineNumbers(event); }

} // namespace nextpilot::plotscope::workbench::files

#include "editor/contrib/hover/browser/contentHoverWidget.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

#include "Scintilla.h"

#include <QLabel>

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

ContentHoverWidget::ContentHoverWidget(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent)
    , m_editor(editor)
{
    // 对位 contentHoverWidget IContentWidget → editor 子控件覆层（载体差异 1）。
    m_label = new QLabel(editor);
    m_label->setWindowFlags(Qt::Widget);
    m_label->setTextFormat(Qt::RichText);
    m_label->setWordWrap(true);
    m_label->setMaximumWidth(480);
    m_label->hide();
}

ContentHoverWidget::~ContentHoverWidget() = default;

void ContentHoverWidget::showAt(const QStringList &contents, int line1, int column1)
{
    if (m_editor.isNull() || contents.isEmpty())
    {
        hide();
        return;
    }
    QString html;
    for (const QString &content : contents)
        html += QStringLiteral("<div>%1</div>").arg(content.toHtmlEscaped());
    m_label->setText(html);
    const int pos = static_cast<int>(m_editor->positionFromLineColumn(line1, column1));
    const long x = m_editor->send(SCI_POINTXFROMPOSITION, 0, pos);
    const long y = m_editor->send(SCI_POINTYFROMPOSITION, 0, pos);
    m_label->adjustSize();
    m_label->setGeometry(static_cast<int>(x), static_cast<int>(y) + 18, m_label->width(),
                         m_label->height());
    m_label->show();
    m_label->raise();
}

void ContentHoverWidget::showAtGlyph(const QStringList &contents, int x, int y)
{
    // 对位 glyphHoverWidget：margin 呈现（视口坐标直挂，载体差异 3）。
    if (m_editor.isNull() || contents.isEmpty())
    {
        hide();
        return;
    }
    QString html;
    for (const QString &content : contents)
        html += QStringLiteral("<div>%1</div>").arg(content.toHtmlEscaped());
    m_label->setText(html);
    m_label->adjustSize();
    m_label->setGeometry(x, y, m_label->width(), m_label->height());
    m_label->show();
    m_label->raise();
}

void ContentHoverWidget::hide()
{
    if (m_label)
        m_label->hide();
}

bool ContentHoverWidget::isVisible() const
{
    return m_label && m_label->isVisible();
}

} // namespace nextpilot::plotscope::editor

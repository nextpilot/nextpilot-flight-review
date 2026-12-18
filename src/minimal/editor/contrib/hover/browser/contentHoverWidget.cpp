#include "editor/contrib/hover/browser/contentHoverWidget.h"

#include "editor/browser/editorBrowser.h"

#include <QLabel>

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

ContentHoverWidget::ContentHoverWidget(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor), m_editorGuard(editor ? editor->getDomNode() : nullptr)
{
    // 对位 contentHoverWidget IContentWidget → editor 子控件覆层（载体差异 1）。
    m_label = new QLabel(editor->getDomNode());
    m_label->setWindowFlags(Qt::Widget);
    m_label->setTextFormat(Qt::RichText);
    m_label->setWordWrap(true);
    m_label->setMaximumWidth(480);
    m_label->hide();
}

ContentHoverWidget::~ContentHoverWidget() = default;

void ContentHoverWidget::showAt(const QStringList &contents, int line1, int column1)
{
    if (m_editorGuard.isNull() || contents.isEmpty())
    {
        hide();
        return;
    }
    QString html;
    for (const QString &content : contents)
        html += QStringLiteral("<div>%1</div>").arg(content.toHtmlEscaped());
    m_label->setText(html);
    const int pos = static_cast<int>(m_editor->positionFromLineColumn(line1, column1));
    // 文档位置→屏幕像素收敛进载体助手（清零 POINTX/POINTYFROMPOSITION）。
    const QPoint pt = m_editor->positionPoint(pos);
    m_label->adjustSize();
    m_label->setGeometry(pt.x(), pt.y() + 18, m_label->width(), m_label->height());
    m_label->show();
    m_label->raise();
}

void ContentHoverWidget::showAtGlyph(const QStringList &contents, int x, int y)
{
    // 对位 glyphHoverWidget：margin 呈现（视口坐标直挂，载体差异 3）。
    if (m_editorGuard.isNull() || contents.isEmpty())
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

bool ContentHoverWidget::isVisible() const { return m_label && m_label->isVisible(); }

} // namespace nextpilot::plotscope::editor

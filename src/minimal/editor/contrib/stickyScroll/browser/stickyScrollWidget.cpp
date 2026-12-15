#include "editor/contrib/stickyScroll/browser/stickyScrollWidget.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>

namespace nextpilot::plotscope::scintillaeditor {

namespace {
constexpr int kRowHeight = 20;
constexpr int kLeftPad = 8;
} // namespace

StickyScrollWidget::StickyScrollWidget(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("editor.scintilla.stickyScroll"));
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(true);
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    hide();
}

void StickyScrollWidget::setLines(const QList<int> &lines, const QStringList &texts, std::function<void(int)> onJump)
{
    m_lines = lines;
    m_texts = texts;
    m_onJump = std::move(onJump);
    m_hoverIndex = -1;
    if (m_lines.isEmpty())
    {
        hide();
        return;
    }
    setFixedHeight(kRowHeight * m_lines.size());
    show();
    raise();
    update();
}

void StickyScrollWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    // 背景随父编辑器（半透明底），sticky 行自上而下固定；行号 + 缩进行文本。
    p.fillRect(rect(), palette().window());
    const QFontMetrics fm(font());
    for (int i = 0; i < m_lines.size(); ++i)
    {
        const QRect row(0, i * kRowHeight, width(), kRowHeight);
        if (i == m_hoverIndex)
            p.fillRect(row, palette().highlight());
        const QString label = QStringLiteral("%1  %2").arg(m_lines[i]).arg(m_texts.value(i));
        p.drawText(row.adjusted(kLeftPad, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft,
                   fm.elidedText(label, Qt::ElideRight, width() - kLeftPad * 2));
    }
}

void StickyScrollWidget::mousePressEvent(QMouseEvent *event)
{
    const int index = event->pos().y() / kRowHeight;
    if (index >= 0 && index < m_lines.size() && m_onJump)
        m_onJump(m_lines[index]);
}

} // namespace nextpilot::plotscope::scintillaeditor

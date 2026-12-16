#include "editor/contrib/codeAction/browser/lightBulbWidget.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

#include "Scintilla.h"

#include <QEvent>
#include <QLabel>
#include <QMouseEvent>

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

LightBulbWidget::LightBulbWidget(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent)
    , m_editor(editor)
{
    // 对位 IContentWidget gutter 灯泡 → QLabel 覆层（载体差异 1）。
    m_label = new QLabel(editor);
    m_label->setWindowFlags(Qt::Widget);
    m_label->setText(QStringLiteral("\xF0\x9F\x92\xA1")); // 💡
    m_label->setToolTip(QStringLiteral("Quick Fix..."));
    m_label->hide();
    m_label->installEventFilter(this);
}

bool LightBulbWidget::eventFilter(QObject *watched, QEvent *event)
{
    // 对位基准 lightBulb onClick → quickFix 触发。
    if (watched == m_label && event->type() == QEvent::MouseButtonPress)
    {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton)
        {
            Q_EMIT clicked();
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

LightBulbWidget::~LightBulbWidget() = default;

void LightBulbWidget::updateAtLine(int line1, bool hasQuickFixes)
{
    // 对位 :60 行更新面：quickfixes 可用 → 行首呈现；无 → 隐藏。
    if (m_editor.isNull() || !hasQuickFixes)
    {
        hide();
        return;
    }
    const int pos = static_cast<int>(m_editor->positionFromLineColumn(line1 - 1, 0));
    const long x = m_editor->send(SCI_POINTXFROMPOSITION, 0, pos);
    const long y = m_editor->send(SCI_POINTYFROMPOSITION, 0, pos);
    m_label->setGeometry(static_cast<int>(x) - 18, static_cast<int>(y), 16, 16);
    m_label->show();
    m_label->raise();
}

void LightBulbWidget::hide()
{
    if (m_label)
        m_label->hide();
}

bool LightBulbWidget::isVisible() const
{
    return m_label && m_label->isVisible();
}

} // namespace nextpilot::plotscope::editor

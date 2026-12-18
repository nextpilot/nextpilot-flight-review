#include "editor/contrib/codeAction/browser/lightBulbWidget.h"

#include "editor/browser/editorBrowser.h"

#include <QEvent>
#include <QLabel>
#include <QMouseEvent>

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

LightBulbWidget::LightBulbWidget(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor), m_editorGuard(editor ? editor->getDomNode() : nullptr)
{
    // 对位 IContentWidget gutter 灯泡 → QLabel 覆层（载体差异 1）。
    m_label = new QLabel(editor->getDomNode());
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
    if (m_editorGuard.isNull() || !hasQuickFixes)
    {
        hide();
        return;
    }
    const int pos = static_cast<int>(m_editor->positionFromLineColumn(line1 - 1, 0));
    // 文档位置→屏幕像素收敛进载体助手（清零 POINTX/POINTYFROMPOSITION）。
    const QPoint pt = m_editor->positionPoint(pos);
    m_label->setGeometry(pt.x() - 18, pt.y(), 16, 16);
    m_label->show();
    m_label->raise();
}

void LightBulbWidget::hide()
{
    if (m_label)
        m_label->hide();
}

bool LightBulbWidget::isVisible() const { return m_label && m_label->isVisible(); }

} // namespace nextpilot::plotscope::editor

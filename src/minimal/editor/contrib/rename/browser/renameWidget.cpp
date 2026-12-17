#include "editor/contrib/rename/browser/renameWidget.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages.h"

#include "Scintilla.h"

#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

// ---- renameWidget.ts:666 / :895 / :1009 三个视图类（DOM → QWidget 承载）----

RenameCandidateListView::RenameCandidateListView(QWidget *parent) : QWidget(parent) {}

void RenameCandidateListView::setCandidates(const QStringList &candidates)
{
    m_candidates = candidates;
    m_selected = m_candidates.isEmpty() ? -1 : 0;
}

QString RenameCandidateListView::selected() const
{
    return (m_selected >= 0 && m_selected < m_candidates.size()) ? m_candidates.at(m_selected) : QString();
}

InputWithButton::InputWithButton(QWidget *parent) : QWidget(parent)
{
    m_input = new QLineEdit(this);
    connect(m_input, &QLineEdit::textChanged, this, &InputWithButton::inputChanged);
}

QString InputWithButton::text() const { return m_input ? m_input->text() : QString(); }

RenameCandidateView::RenameCandidateView(const QString &label, QWidget *parent) : QWidget(parent), m_labelText(label)
{
    m_labelWidget = new QLabel(label, this);
}

RenameWidget::RenameWidget(ScintillaEditorWidget *editor, QObject *parent) : QObject(parent), m_editor(editor)
{
    // 对位 :200 domNode 'monaco-editor rename-box' + :232 _label。
    m_input = new QLineEdit(editor); // editor 子控件覆层（载体差异 1）
    m_input->setWindowFlags(Qt::Widget);
    m_input->setFrame(true);
    m_label = new QLabel(editor);
    m_label->hide();

    // 对位 :213 mouse click acceptInput(false)：回车即 accept。
    connect(m_input, &QLineEdit::returnPressed, this, [this]() {
        if (m_accept)
        {
            const QString newName = acceptInput(false);
            m_input->hide();
            m_label->hide();
            m_accept(newName);
        }
    });
    // 对位 Esc → cancelRenameInput 路径（基准 :434 keydown Esc 面）。
    m_input->installEventFilter(this);
}

RenameWidget::~RenameWidget() = default;

bool RenameWidget::isVisible() const { return m_input && m_input->isVisible(); }

bool RenameWidget::eventFilter(QObject *watched, QEvent *event)
{
    // 对位 Esc 取消（renameWidget.ts :434 keydown 面）。
    if (watched == m_input && event->type() == QEvent::KeyPress)
    {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Escape)
        {
            cancel();
            if (m_cancel)
                m_cancel();
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

void RenameWidget::showAt(const core::IRange &renameRange, const QString &currentName, const QString &label)
{
    if (m_editor.isNull())
        return;
    // 对位 :154 show(range, currentName)：定位在 rename range 起点。
    const int start =
        static_cast<int>(m_editor->positionFromLineColumn(renameRange.startLineNumber, renameRange.startColumn));
    const long x = m_editor->send(SCI_POINTXFROMPOSITION, 0, start);
    const long y = m_editor->send(SCI_POINTYFROMPOSITION, 0, start);
    m_input->setGeometry(static_cast<int>(x), static_cast<int>(y), 200, m_input->sizeHint().height());
    if (!label.isEmpty())
    {
        m_label->setText(label);
        m_label->setGeometry(static_cast<int>(x), static_cast<int>(y) - m_label->sizeHint().height(),
                             qMax(120, m_label->sizeHint().width()), m_label->sizeHint().height());
        m_label->show();
    }
    m_input->setText(currentName);
    m_input->selectAll(); // 对位基准 rename-box 预填全选语义
    m_input->show();
    m_input->raise();
    m_input->setFocus();
}

QString RenameWidget::acceptInput(bool wantsPreview)
{
    (void)wantsPreview; // preview 记账由控制器承载（文件头注 3）
    return m_input ? m_input->text() : QString();
}

void RenameWidget::cancelInput(bool focusEditor, const QString &caller)
{
    (void)focusEditor;
    (void)caller;
    cancel();
    if (m_cancel)
        m_cancel();
}

void RenameWidget::focusNextRenameSuggestion()
{
    // 单输入框承载：无候选联想列表焦点可移（文件头注 2）。
}

void RenameWidget::focusPreviousRenameSuggestion()
{
    // 单输入框承载：无候选联想列表焦点可移（文件头注 2）。
}

void RenameWidget::cancel()
{
    if (m_input)
    {
        m_input->hide();
    }
    if (m_label)
        m_label->hide();
}

void RenameWidget::setCallbacks(std::function<void(const QString &)> accept, std::function<void()> cancel)
{
    m_accept = std::move(accept);
    m_cancel = std::move(cancel);
}

void RenameWidget::reposition()
{
    // 对位 beforeRender（:310）定位刷新面：showAt 已定位，覆层无滚动跟随（登记）。
}

} // namespace nextpilot::plotscope::editor

#include "editor/contrib/find/browser/findWidget.h"

#include "editor/browser/editorBrowser.h"

#include <QApplication>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QToolButton>
#include <QVBoxLayout>

namespace nextpilot::plotscope::scintillaeditor {

namespace {
QToolButton *makeButton(QWidget *parent, const QString &text, const QString &tooltip)
{
    auto *button = new QToolButton(parent);
    button->setText(text);
    button->setToolTip(tooltip);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    return button;
}
} // namespace

FindWidget::FindWidget(editor::ICodeEditor *editor, QWidget *parent) : QWidget(parent), m_editor(editor)
{
    setObjectName(QStringLiteral("editor.scintilla.findWidget"));
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(3);

    auto *findRow = new QHBoxLayout;
    findRow->setSpacing(4);
    m_find = new QLineEdit(this);
    m_find->setPlaceholderText(QStringLiteral("查找"));
    m_find->setClearButtonEnabled(true);
    findRow->addWidget(m_find, 1);
    m_caseSensitive = new QCheckBox(QStringLiteral("大小写"), this);
    m_caseSensitive->setFocusPolicy(Qt::NoFocus);
    findRow->addWidget(m_caseSensitive);
    m_wholeWord = new QCheckBox(QStringLiteral("全词"), this);
    m_wholeWord->setFocusPolicy(Qt::NoFocus);
    findRow->addWidget(m_wholeWord);
    // 对位 VSCode findOptionsWidget.ts:84 RegexToggle 与 findController.ts 的 find-in-selection。
    m_regex = new QCheckBox(QStringLiteral("正则"), this);
    m_regex->setFocusPolicy(Qt::NoFocus);
    m_regex->setToolTip(QStringLiteral("使用正则表达式查找（. * [ ] \\d 等）"));
    findRow->addWidget(m_regex);
    m_inSelection = new QCheckBox(QStringLiteral("所选"), this);
    m_inSelection->setFocusPolicy(Qt::NoFocus);
    m_inSelection->setToolTip(QStringLiteral("仅在当前选中内容中查找"));
    findRow->addWidget(m_inSelection);
    m_status = new QLabel(this);
    m_status->setMinimumWidth(96);
    m_status->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    findRow->addWidget(m_status);
    m_previous = makeButton(this, QStringLiteral("↑"), QStringLiteral("上一个匹配"));
    m_next = makeButton(this, QStringLiteral("↓"), QStringLiteral("下一个匹配"));
    m_toggleReplace = makeButton(this, QStringLiteral("⇄"), QStringLiteral("显示/隐藏替换"));
    m_close = makeButton(this, QStringLiteral("✕"), QStringLiteral("关闭查找"));
    findRow->addWidget(m_previous);
    findRow->addWidget(m_next);
    findRow->addWidget(m_toggleReplace);
    findRow->addWidget(m_close);
    layout->addLayout(findRow);

    auto *replaceRow = new QHBoxLayout;
    replaceRow->setSpacing(4);
    m_replace = new QLineEdit(this);
    m_replace->setObjectName(QStringLiteral("editor.scintilla.findWidget.replace"));
    m_replace->setPlaceholderText(QStringLiteral("替换为"));
    m_replace->setClearButtonEnabled(true);
    replaceRow->addWidget(m_replace, 1);
    m_replaceOne = makeButton(this, QStringLiteral("替换"), QStringLiteral("替换当前匹配"));
    m_replaceAll = makeButton(this, QStringLiteral("全部"), QStringLiteral("替换全部匹配"));
    replaceRow->addWidget(m_replaceOne);
    replaceRow->addWidget(m_replaceAll);
    layout->addLayout(replaceRow);

    connect(m_find, &QLineEdit::textChanged, this, [this]() { find(false); });
    connect(m_find, &QLineEdit::returnPressed, this, [this]() { find(false); });
    connect(m_caseSensitive, &QCheckBox::toggled, this, [this]() { find(false); });
    connect(m_wholeWord, &QCheckBox::toggled, this, [this]() { find(false); });
    connect(m_regex, &QCheckBox::toggled, this, [this]() { find(false); });
    // 勾选"所选"时冻结当前选区（find 会移动选区，必须现捕现存）；取消时释放。
    connect(m_inSelection, &QCheckBox::toggled, this, [this](bool checked) {
        if (!checked)
        {
            // setChecked(false) 的重入也走这里：只清理一次，不重复 find。
            m_lockedScope = {-1, -1};
            find(false);
            return;
        }
        // 对位基准 findWidget.ts:518 _codeEditor.getSelection()：选区行列经契约
        // ITextModel.getOffsetAt 换成字节区间（m_lockedScope/replaceAll 用字节位），
        // 清零 SCI_GETSELECTIONSTART/END 两处裸消息。
        const auto sel = m_editor->getSelection();
        auto *model = m_editor->getModel();
        const int start = model->getOffsetAt(editor::core::Position(sel.startLineNumber, sel.startColumn));
        const int end = model->getOffsetAt(editor::core::Position(sel.endLineNumber, sel.endColumn));
        if (end <= start)
        {
            // 无选区则不允许勾选；setChecked(false) 递归回本分支的 !checked 路径收尾。
            m_inSelection->setChecked(false);
            return;
        }
        m_lockedScope = {start, end};
        find(false);
    });
    connect(m_previous, &QToolButton::clicked, this, [this]() { find(true); });
    connect(m_next, &QToolButton::clicked, this, [this]() { find(false); });
    connect(m_close, &QToolButton::clicked, this, [this]() {
        hide();
        m_editor->focus();
    });
    connect(m_toggleReplace, &QToolButton::clicked, this, [this]() {
        m_replace->setVisible(!m_replace->isVisible());
        if (m_replace->isVisible())
            m_replace->setFocus();
    });
    connect(m_replaceOne, &QToolButton::clicked, this, [this]() {
        if (m_editor->replaceSelectionText(m_replace->text()))
            find(false);
    });
    connect(m_replaceAll, &QToolButton::clicked, this, [this]() {
        const auto scope = searchScope();
        const int replaced = m_editor->replaceAllText(m_find->text(), m_replace->text(), matchCase(), wholeWord(),
                                                      isRegex(), scope.first, scope.second);
        setStatus(replaced > 0 ? QStringLiteral("已替换 %1 处").arg(replaced) : QStringLiteral("无匹配"),
                  replaced == 0);
    });

    hide();
}

void FindWidget::reveal(bool withReplace)
{
    int selStart = 0;
    int selEnd = 0;
    selStart = m_editor->getModel()->getOffsetAt(m_editor->getSelection().getStartPosition());
    selEnd = m_editor->getModel()->getOffsetAt(m_editor->getSelection().getEndPosition());
    const QString seed =
        QString::fromUtf8(m_editor->getModel()->getValue().toUtf8().mid(selStart, (selEnd) - (selStart)));
    if (!seed.isEmpty())
        m_find->setText(seed);
    m_replace->setVisible(withReplace);
    show();
    raise();
    m_find->selectAll();
    m_find->setFocus();
    find(false);
}

void FindWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
    {
        hide();
        m_editor->focus();
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        find(event->modifiers().testFlag(Qt::ShiftModifier));
        return;
    }
    QWidget::keyPressEvent(event);
}

bool FindWidget::matchCase() const { return m_caseSensitive->isChecked(); }
bool FindWidget::wholeWord() const { return m_wholeWord->isChecked(); }
bool FindWidget::isRegex() const { return m_regex->isChecked(); }

QPair<int, int> FindWidget::searchScope() const
{
    return m_inSelection->isChecked() ? m_lockedScope : QPair<int, int>(-1, -1);
}

void FindWidget::find(bool backwards)
{
    const QString query = m_find->text();
    if (query.isEmpty())
    {
        setStatus(QString(), false);
        return;
    }
    const auto scope = searchScope();
    if (!m_editor->findText(query, backwards, matchCase(), wholeWord(), isRegex(), scope.first, scope.second))
    {
        setStatus(QStringLiteral("无匹配"), true);
        return;
    }
    const int total = m_editor->matchesCountText(query, matchCase(), wholeWord(), isRegex(), scope.first, scope.second);
    setStatus(total > 0 ? QStringLiteral("共 %1 处").arg(total) : QString(), false);
}

void FindWidget::setStatus(const QString &text, bool warn)
{
    m_status->setText(text);
    QPalette palette = m_status->palette();
    // 基准 errorForeground（error 语义色）；warn 时用红色系，避免依赖未登记 token。
    if (warn)
        palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#F14C4C")));
    m_status->setPalette(palette);
}

} // namespace nextpilot::plotscope::scintillaeditor

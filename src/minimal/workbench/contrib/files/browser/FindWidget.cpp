#include "FindWidget.h"

#include "FindController.h"
#include "AbstractTextEditor.h"
#include "platform/theme/common/ThemeTokens.h"

#include <QApplication>

#include <QCheckBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QToolButton>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench::files {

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

FindWidget::FindWidget(AbstractTextEditor *editor, QWidget *parent) : QWidget(parent), m_editor(editor)
{
    setObjectName(QStringLiteral("workbench.editor.findWidget"));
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
    connect(m_previous, &QToolButton::clicked, this, [this]() { find(true); });
    connect(m_next, &QToolButton::clicked, this, [this]() { find(false); });
    connect(m_close, &QToolButton::clicked, this, [this]() {
        hide();
        m_editor->setFocus();
    });
    connect(m_toggleReplace, &QToolButton::clicked, this, [this]() {
        m_replace->setVisible(!m_replace->isVisible());
        if (m_replace->isVisible())
            m_replace->setFocus();
        m_editor->layoutFindWidget();
    });
    connect(m_replaceOne, &QToolButton::clicked, this, [this]() {
        m_editor->findController()->replace(m_find->text(), m_replace->text(), m_caseSensitive->isChecked(),
                                            m_wholeWord->isChecked());
        find(false);
    });
    connect(m_replaceAll, &QToolButton::clicked, this, [this]() {
        const int replaced = m_editor->findController()->replaceAll(
            m_find->text(), m_replace->text(), m_caseSensitive->isChecked(), m_wholeWord->isChecked());
        setStatus(replaced > 0 ? QStringLiteral("已替换 %1 处").arg(replaced) : QStringLiteral("无匹配"),
                  replaced == 0);
    });

    hide();
}

void FindWidget::reveal(bool withReplace)
{
    const QString seed = m_editor->textCursor().selectedText();
    if (!seed.isEmpty())
        m_find->setText(seed);
    m_replace->setVisible(withReplace);
    show();
    raise();
    m_find->selectAll();
    m_find->setFocus();
    m_editor->layoutFindWidget();
    find(false);
}

void FindWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
    {
        hide();
        m_editor->setFocus();
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        find(event->modifiers().testFlag(Qt::ShiftModifier));
        return;
    }
    QWidget::keyPressEvent(event);
}

void FindWidget::find(bool backwards)
{
    const QString query = m_find->text();
    if (query.isEmpty())
    {
        setStatus(QString(), false);
        return;
    }
    if (!m_editor->findController()->find(query, backwards, m_caseSensitive->isChecked(), m_wholeWord->isChecked()))
    {
        setStatus(QStringLiteral("无匹配"), true);
        return;
    }
    const int total =
        m_editor->findController()->matchesCount(query, m_caseSensitive->isChecked(), m_wholeWord->isChecked());
    setStatus(total > 0 ? QStringLiteral("共 %1 处").arg(total) : QString(), false);
}

void FindWidget::setStatus(const QString &text, bool warn)
{
    m_status->setText(text);
    using ::nextpilot::plotscope::theme::ThemeTokens;
    const ThemeTokens::Theme theme = QApplication::palette().color(QPalette::Window).lightness() < 128
                                         ? ThemeTokens::Theme::Dark
                                         : ThemeTokens::Theme::Light;
    QPalette palette = m_status->palette();
    palette.setColor(QPalette::WindowText,
                     warn ? ThemeTokens::color(theme, QStringLiteral("stateError")) : palette.text().color());
    m_status->setPalette(palette);
}

} // namespace nextpilot::plotscope::workbench::files

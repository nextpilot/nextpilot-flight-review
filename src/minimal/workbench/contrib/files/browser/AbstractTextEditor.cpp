#include "AbstractTextEditor.h"

#include "FindController.h"
#include "FindWidget.h"
#include "LineNumbers.h"
#include "SyntaxHighlighter.h"
#include "platform/theme/common/ThemeTokens.h"
#include "workbench/common/include/IThemeService.h"

#include <QApplication>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QShortcut>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

namespace nextpilot::plotscope::workbench::files {

namespace {
// 缩进宽度。与 VSCode 默认 4 空格一致；不按语言区分。
constexpr int kIndentSpaces = 4;
// 括号配对扫描上限：光标移动要本机级快，不为超长单行付出线性代价。
constexpr int kMaxBracketScan = 200000;

const QString kOpenBrackets = QStringLiteral("([{\"");
const QString kCloseBrackets = QStringLiteral(")]}\"");

// 无 VSCode 对位：VSCode 由 IColorTheme 给出当前主题；本仓 contrib 层拿不到主题服务，
// 先按应用 palette 亮度判断，取色仍走 ThemeTokens 的 ColorId。
::nextpilot::plotscope::theme::ThemeTokens::Theme themeOfPalette()
{
    using ::nextpilot::plotscope::theme::ThemeTokens;
    return QApplication::palette().color(QPalette::Window).lightness() < 128 ? ThemeTokens::Theme::Dark
                                                                             : ThemeTokens::Theme::Light;
}

QChar closingFor(QChar open)
{
    if (open == QLatin1Char('('))
        return QLatin1Char(')');
    if (open == QLatin1Char('['))
        return QLatin1Char(']');
    if (open == QLatin1Char('{'))
        return QLatin1Char('}');
    return open; // 引号同字符闭合
}

QChar openingFor(QChar close)
{
    if (close == QLatin1Char(')'))
        return QLatin1Char('(');
    if (close == QLatin1Char(']'))
        return QLatin1Char('[');
    if (close == QLatin1Char('}'))
        return QLatin1Char('{');
    return close;
}

// 从 position 起向右找配对括号，返回配对字符位置；找不到返回 -1。
int matchForward(const QTextDocument *document, int position, QChar open)
{
    const QChar close = closingFor(open);
    int depth = 1;
    const int limit = qMin(document->characterCount(), position + kMaxBracketScan);
    for (int index = position; index < limit; ++index)
    {
        const QChar character = document->characterAt(index);
        if (character == open)
        {
            ++depth;
        }
        else if (character == close)
        {
            if (--depth == 0)
                return index;
        }
    }
    return -1;
}

// 从 closePosition 起向左找配对括号。
int matchBackward(const QTextDocument *document, int closePosition, QChar close)
{
    const QChar open = openingFor(close);
    int depth = 1;
    const int limit = qMax(0, closePosition - kMaxBracketScan);
    for (int index = closePosition - 1; index >= limit; --index)
    {
        const QChar character = document->characterAt(index);
        if (character == close)
        {
            ++depth;
        }
        else if (character == open)
        {
            if (--depth == 0)
                return index;
        }
    }
    return -1;
}

} // namespace

AbstractTextEditor::AbstractTextEditor(QWidget *parent, IThemeService *theme)
    : QPlainTextEdit(parent), m_themeService(theme)
{
    setObjectName(QStringLiteral("workbench.editor.text"));
    setFrameShape(QFrame::NoFrame);
    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    // 不折行：行号栏按 block 对齐，折行会让视觉行与逻辑行分叉。
    setWordWrapMode(QTextOption::NoWrap);
    setTabChangesFocus(false);

    m_lineNumbers = new LineNumbers(this);
    connect(this, &QPlainTextEdit::blockCountChanged, this, &AbstractTextEditor::updateLineNumbersWidth);
    connect(this, &QPlainTextEdit::updateRequest, this, &AbstractTextEditor::updateLineNumbers);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &AbstractTextEditor::refreshExtraSelections);

    m_findController = std::make_unique<FindController>(this);
    m_findWidget = new FindWidget(this, this);
    m_findWidget->hide();

    auto *findShortcut = new QShortcut(QKeySequence::Find, this);
    findShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(findShortcut, &QShortcut::activated, this, [this]() { revealFindWidget(false); });

    auto *replaceShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_H), this);
    replaceShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(replaceShortcut, &QShortcut::activated, this, [this]() { revealFindWidget(true); });

    if (m_themeService)
    {
        m_themeConnection = m_themeService->onDidChangeTheme([this](const QString &) {
            if (m_highlighter)
                m_highlighter->refreshTheme();
            refreshExtraSelections();
            if (m_lineNumbers)
                m_lineNumbers->update();
        });
    }

    updateLineNumbersWidth(0);
    refreshExtraSelections();
}

AbstractTextEditor::~AbstractTextEditor()
{
    if (m_themeConnection)
        QObject::disconnect(m_themeConnection);
}

void AbstractTextEditor::setLanguageFromPath(const QString &path)
{
    if (!SyntaxHighlighter::hasRulesFor(path))
        return;
    delete m_highlighter;
    m_highlighter = new SyntaxHighlighter(document(), path, m_themeService);
}

QColor AbstractTextEditor::colorOf(const QString &token) const
{
    if (m_themeService)
        return m_themeService->color(token);
    // 没有主题服务时按 palette 推断；错色也好过洋红哨兵，取色仍只走 ThemeTokens。
    using nextpilot::plotscope::theme::ThemeTokens;
    const ThemeTokens::Theme theme = themeOfPalette();
    return ThemeTokens::color(theme, token);
}

int AbstractTextEditor::lineNumbersWidth() const
{
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10)
    {
        max /= 10;
        ++digits;
    }
    return 12 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void AbstractTextEditor::updateLineNumbersWidth(int) { setViewportMargins(lineNumbersWidth(), 0, 0, 0); }

void AbstractTextEditor::updateLineNumbers(const QRect &rect, int dy)
{
    if (!m_lineNumbers)
        return;
    if (dy)
        m_lineNumbers->scroll(0, dy);
    else
        m_lineNumbers->update(0, rect.y(), m_lineNumbers->width(), rect.height());
    if (rect.contains(viewport()->rect()))
        updateLineNumbersWidth(0);
}

void AbstractTextEditor::paintLineNumbers(QPaintEvent *event)
{
    if (!m_lineNumbers)
        return;
    QPainter painter(m_lineNumbers);
    QColor gutter = palette().color(QPalette::Window);
    gutter.setAlpha(230);
    painter.fillRect(event->rect(), gutter);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    const int currentLine = textCursor().blockNumber();
    const QColor numberColor = colorOf(QStringLiteral("editorLineNumberForeground"));
    const QColor currentColor = colorOf(QStringLiteral("editorForeground"));

    while (block.isValid() && top <= event->rect().bottom())
    {
        if (block.isVisible() && bottom >= event->rect().top())
        {
            const QString number = QString::number(blockNumber + 1);
            painter.setPen(blockNumber == currentLine ? currentColor : numberColor);
            painter.drawText(0, top, m_lineNumbers->width() - 6, fontMetrics().height(), Qt::AlignRight, number);
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void AbstractTextEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    const QRect contents = contentsRect();
    if (m_lineNumbers)
        m_lineNumbers->setGeometry(QRect(contents.left(), contents.top(), lineNumbersWidth(), contents.height()));
    layoutFindWidget();
}

// --- 定位与查找 ---

void AbstractTextEditor::revealLineInCenter(int line)
{
    if (!document())
        return;
    const int target = qBound(1, line, qMax(1, blockCount()));
    QTextCursor cursor(document()->findBlockByNumber(target - 1));
    cursor.clearSelection();
    setTextCursor(cursor);
    centerCursor();
}

void AbstractTextEditor::revealFindWidget(bool withReplace)
{
    if (!m_findWidget)
        return;
    m_findWidget->reveal(withReplace);
}

void AbstractTextEditor::layoutFindWidget()
{
    if (!m_findWidget)
        return;
    m_findWidget->adjustSize();
    const QRect viewportRect = viewport()->geometry();
    const int width = qMin(qMax(m_findWidget->width(), 340), qMax(320, viewportRect.width() - 24));
    const int height = m_findWidget->height();
    m_findWidget->setGeometry(viewportRect.left() + viewportRect.width() - width - 12,
                              viewportRect.top() + viewportRect.height() - height - 12, width, height);
}

// --- 编辑辅助 ---

void AbstractTextEditor::keyPressEvent(QKeyEvent *event)
{
    if (isReadOnly())
    {
        QPlainTextEdit::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Tab)
    {
        indentSelection(false);
        return;
    }
    if (event->key() == Qt::Key_Backtab)
    {
        indentSelection(true);
        return;
    }
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
        !event->modifiers().testFlag(Qt::ControlModifier))
    {
        QPlainTextEdit::keyPressEvent(event);
        insertAutoIndent();
        return;
    }
    if (tryAutoCloseBracket(event))
        return;
    QPlainTextEdit::keyPressEvent(event);
}

void AbstractTextEditor::insertAutoIndent()
{
    const QTextBlock block = textCursor().block();
    // 只在整行为空时继承缩进；在行中间回车不猜后续结构。
    if (!block.text().isEmpty())
        return;
    const QTextBlock previous = block.previous();
    if (!previous.isValid())
        return;

    QString indent;
    for (const QChar character : previous.text())
    {
        if (character == QLatin1Char(' ') || character == QLatin1Char('\t'))
            indent.append(character);
        else
            break;
    }
    if (previous.text().trimmed().endsWith(QLatin1Char('{')))
        indent.append(QString(kIndentSpaces, QLatin1Char(' ')));
    if (indent.isEmpty())
        return;
    insertPlainText(indent);
}

void AbstractTextEditor::indentSelection(bool outdent)
{
    QTextCursor cursor = textCursor();
    const QString step(kIndentSpaces, QLatin1Char(' '));
    cursor.beginEditBlock();

    if (!cursor.hasSelection())
    {
        if (!outdent)
        {
            cursor.insertText(step);
        }
        else
        {
            const int position = cursor.position();
            int removable = 0;
            while (removable < kIndentSpaces && document()->characterAt(position - 1 - removable) == QLatin1Char(' '))
                ++removable;
            if (removable > 0)
            {
                QTextCursor removal(document());
                removal.setPosition(position - removable);
                removal.setPosition(position, QTextCursor::KeepAnchor);
                removal.removeSelectedText();
            }
        }
        cursor.endEditBlock();
        return;
    }

    const int firstBlock = document()->findBlock(cursor.selectionStart()).blockNumber();
    const int lastBlock = document()->findBlock(cursor.selectionEnd()).blockNumber();
    for (int index = firstBlock; index <= lastBlock; ++index)
    {
        const QTextBlock block = document()->findBlockByNumber(index);
        if (!block.isValid())
            continue;
        QTextCursor line(block);
        line.setPosition(block.position());
        if (!outdent)
        {
            line.insertText(step);
            continue;
        }
        const QString text = block.text();
        int removable = 0;
        while (removable < kIndentSpaces && removable < text.size() && text.at(removable) == QLatin1Char(' '))
            ++removable;
        if (removable > 0)
        {
            line.setPosition(block.position() + removable, QTextCursor::KeepAnchor);
            line.removeSelectedText();
        }
    }
    cursor.endEditBlock();
}

bool AbstractTextEditor::tryAutoCloseBracket(QKeyEvent *event)
{
    if (event->modifiers().testFlag(Qt::ControlModifier) || event->modifiers().testFlag(Qt::AltModifier))
        return false;
    const QString text = event->text();
    if (text.size() != 1)
        return false;
    const QChar typed = text.at(0);

    if (kOpenBrackets.contains(typed))
    {
        const QChar closing = closingFor(typed);
        QTextCursor cursor = textCursor();
        if (cursor.hasSelection())
        {
            const QString selected = cursor.selectedText();
            cursor.insertText(QString(typed) + selected + QString(closing));
            return true;
        }
        // 右侧已是同一个闭括号（比如引号成对输入）时只越过，不再重复插入。
        if (document()->characterAt(cursor.position()) == closing)
        {
            cursor.movePosition(QTextCursor::Right);
            setTextCursor(cursor);
            return true;
        }
        cursor.insertText(QString(typed) + QString(closing));
        cursor.movePosition(QTextCursor::Left);
        setTextCursor(cursor);
        return true;
    }

    if (kCloseBrackets.contains(typed))
    {
        QTextCursor cursor = textCursor();
        if (!cursor.hasSelection() && document()->characterAt(cursor.position()) == typed)
        {
            cursor.movePosition(QTextCursor::Right);
            setTextCursor(cursor);
            return true;
        }
    }
    return false;
}

void AbstractTextEditor::refreshExtraSelections()
{
    QList<QTextEdit::ExtraSelection> selections;

    // 当前行整行底色与括号配对态都用 VSCode ColorId，不写死色值。
    QTextEdit::ExtraSelection currentLine;
    currentLine.format.setBackground(colorOf(QStringLiteral("editorLineHighlightBackground")));
    currentLine.format.setProperty(QTextFormat::FullWidthSelection, true);
    currentLine.cursor = textCursor();
    currentLine.cursor.clearSelection();
    selections.append(currentLine);

    const QTextCursor cursor = textCursor();
    if (!cursor.hasSelection())
    {
        QTextCharFormat bracketFormat;
        bracketFormat.setBackground(colorOf(QStringLiteral("editorBracketMatchBackground")));
        bracketFormat.setUnderlineColor(colorOf(QStringLiteral("editorBracketMatchBorder")));
        bracketFormat.setUnderlineStyle(QTextCharFormat::SingleUnderline);

        const int position = cursor.position();
        const QChar before = document()->characterAt(position - 1);
        const QChar after = document()->characterAt(position);

        int leftPosition = -1;
        int rightPosition = -1;
        if (kOpenBrackets.contains(before))
        {
            leftPosition = position - 1;
            rightPosition = matchForward(document(), position, before);
        }
        else if (kCloseBrackets.contains(before))
        {
            rightPosition = position - 1;
            leftPosition = matchBackward(document(), position - 1, before);
        }
        else if (kCloseBrackets.contains(after))
        {
            rightPosition = position;
            leftPosition = matchBackward(document(), position, after);
        }

        if (leftPosition >= 0 && rightPosition >= 0)
        {
            for (const int target : {leftPosition, rightPosition})
            {
                QTextEdit::ExtraSelection selection;
                selection.cursor = QTextCursor(document());
                selection.cursor.setPosition(target);
                selection.cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor);
                selection.format = bracketFormat;
                selections.append(selection);
            }
        }
    }
    setExtraSelections(selections);
}

} // namespace nextpilot::plotscope::workbench::files

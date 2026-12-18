#include "editor/contrib/wordHighlighter/browser/wordHighlighter.h"

#include "editor/browser/editorBrowser.h"

#include <algorithm>
#include <cctype>
#include <optional>


namespace nextpilot::plotscope::editor {

namespace {

using editor::ICodeEditor;

// 对位 runDelayer = new Delayer<void>(50)（wordHighlighter.ts:265）。
constexpr int kRunDelayMs = 50;
// 对位 restoreViewState → restore(250)（:929）。
constexpr int kRestoreDelayMs = 250;
// 对位 highlightDecorations.ts:76 的 MODEL_DECORATION_OPTIONS className 'wordHighlightText'：
// 装饰经 ICodeEditor.deltaDecorations 投放，className 承载语义，样式映射归承载层（对位 links.cpp 的 detected-link）。
constexpr char kWordHighlightClassName[] = "wordHighlightText";
// 差异 10：对位 isTooLargeForTokenization 前置（:888）的文档长度上限。
constexpr int kMaxHighlightTextLength = 20 * 1024 * 1024;

// 对位 USUAL_WORD_SEPARATORS（wordHelper.ts:47）边界口径：字母数字下划线为词字符（差异 3）。
bool isWordChar(char c)
{
    const auto byte = static_cast<unsigned char>(c);
    return std::isalnum(byte) != 0 || c == '_';
}

// 1 基行列 ↔ 字节偏移（与 bracketMatching 同构；此处预建行首表，词高亮一屏可达数百次换算）。
struct LineIndex
{
    QList<int> starts;

    explicit LineIndex(const QByteArray &source)
    {
        starts.append(0);
        for (int i = 0; i < source.size(); ++i)
        {
            if (source.at(i) == '\n')
                starts.append(i + 1);
        }
    }

    core::Position positionOf(int offset) const
    {
        const int clamped = std::max(0, offset);
        const auto it = std::upper_bound(starts.cbegin(), starts.cend(), clamped);
        const int lineNumber = static_cast<int>(it - starts.cbegin());
        return core::Position{lineNumber, clamped - starts.at(lineNumber - 1) + 1};
    }

    int offsetOf(int lineNumber, int column) const
    {
        const int line = std::clamp(lineNumber, 1, static_cast<int>(starts.size()));
        return starts.at(line - 1) + std::max(0, column - 1);
    }
};

// 对位 findMatches(word.word, true, false, true, USUAL_WORD_SEPARATORS, false)
// （textualHighlightProvider.ts:32）：全词、大小写不敏感。差异 3：本仓按 wordchars
// 逐字节扫描承载（不与 SCI_SEARCHINTARGET 的 target/搜索态耦合，词字符集与
// USUAL_WORD_SEPARATORS 的边界一致）。
QList<core::Range> findWordMatches(const QByteArray &source, const LineIndex &index, const QByteArray &word)
{
    QList<core::Range> ranges;
    const int length = static_cast<int>(source.size());
    const int wordLength = static_cast<int>(word.size());
    if (wordLength <= 0)
        return ranges;
    for (int start = 0; start + wordLength <= length; ++start)
    {
        // 全词边界：前一字与后一字都不能是词字符（对位 wordSeparators=true）。
        if (start > 0 && isWordChar(source.at(start - 1)))
            continue;
        if (start + wordLength < length && isWordChar(source.at(start + wordLength)))
            continue;
        // 大小写不敏感（对位 caseSensitive=false）。
        if (qstrnicmp(source.constData() + start, word.constData(), wordLength) != 0)
            continue;
        const core::Position from = index.positionOf(start);
        const core::Position to = index.positionOf(start + wordLength);
        ranges.append(core::Range{from.lineNumber, from.column, to.lineNumber, to.column});
        start += wordLength - 1; // 对位 findMatches：命中后不重叠前进
    }
    return ranges;
}

} // namespace

WordHighlighter::WordHighlighter(editor::ICodeEditor *editor, QObject *parent) : QObject(parent), m_editor(editor)
{
    // 对位 _registerListeners（:271-292）：内容变化 → 停高亮；光标/选区变化 → 防抖重算。
    m_runTimer.setSingleShot(true);
    m_runTimer.setInterval(kRunDelayMs);
    connect(&m_runTimer, &QTimer::timeout, this, [this] {
        m_runTimer.setInterval(kRunDelayMs);
        run();
    });
    if (!m_editor)
        return;
    // 对位 _registerListeners（:271-292）：内容变化 → 停高亮；光标/选区/焦点变化 → 防抖重算。
    // 载体差异：SCN_MODIFIED 也会因 indicator/样式等非内容改动发出（Scintilla 行为），而对位口径
    // 是 onDidChangeModelContent——只认 InsertText/DeleteText；否则自己写 indicator 会触发
    // 「停高亮」，把刚算出的结果清掉（实测：装饰写入后 lastHighlights 归零）。
    m_disposables.add(m_editor->onDidChangeModelContent([this](const auto &) { stop(); }));
    m_disposables.add(m_editor->onDidChangeCursorSelection([this](const auto &) { scheduleRun(); }));
    m_disposables.add(m_editor->onDidFocusEditorText([this] { scheduleRun(); }));
    m_disposables.add(m_editor->onDidBlurEditorText([this] { scheduleRun(); }));

    // 与 bracketMatching 同例：构造即调度一轮（首帧光标处词面）。
    scheduleRun();
}

void WordHighlighter::setOccurrencesHighlight(const QString &mode)
{
    // 差异 6：对位 EditorOption.occurrencesHighlight 变更 → 立即重算（'off' 直接清空）。
    m_occurrencesHighlight = mode;
    if (mode == QStringLiteral("off"))
        stop();
    else
        scheduleRun();
}

void WordHighlighter::restore(int delayMs)
{
    // 对位 restore(delay)（:399）：已有装饰才恢复，延迟 delay 后跑一次。
    if (!hasDecorations())
        return;
    m_runTimer.setInterval(std::max(1, delayMs));
    m_runTimer.start();
}

void WordHighlighter::stop()
{
    // 对位 stop()（:413）：停防抖 + 清装饰 + 清词。
    m_runTimer.stop();
    clearDecorations();
    m_highlights.clear();
    m_word.clear();
}

void WordHighlighter::dispose()
{
    // 对位 dispose()（:861）：停调度 + 清装饰 + 摘监听。
    m_runTimer.stop();
    clearDecorations();
    m_highlights.clear();
    m_word.clear();
    m_disposables.dispose();
    m_editor = nullptr;
}

void WordHighlighter::scheduleRun()
{
    // 对位 runDelayer.trigger(() => this._run()（:274-286）。
    if (!m_editor || !m_editor->hasModel())
        return;
    m_runTimer.setInterval(kRunDelayMs);
    m_runTimer.start();
}

void WordHighlighter::run()
{
    // 对位 _run（:675）：off / 无模型 / 大文件 → 停高亮。
    if (!m_editor || !m_editor->hasModel() || m_occurrencesHighlight == QStringLiteral("off"))
    {
        stop();
        return;
    }
    const core::Selection selection = m_editor->getSelection();
    if (!selection.isEmpty())
    {
        // 差异（头注 9）：基准对单行内含词选区仍高亮该词；此处按折叠光标载体口径停高亮。
        stop();
        return;
    }
    const QByteArray source = m_editor->modelValue();
    if (source.size() > kMaxHighlightTextLength)
    {
        stop();
        return;
    }
    const LineIndex index(source);
    const core::Position position = selection.getPosition();
    const int offset =
        std::clamp(index.offsetOf(position.lineNumber, position.column), 0, static_cast<int>(source.size()));

    // 对位 _getWord（:600）：取光标所在/紧邻的词；无词 → 停高亮。
    int wordStart = offset;
    while (wordStart > 0 && isWordChar(source.at(wordStart - 1)))
        --wordStart;
    int wordEnd = offset;
    while (wordEnd < source.size() && isWordChar(source.at(wordEnd)))
        ++wordEnd;
    if (wordEnd <= wordStart)
    {
        stop();
        return;
    }
    const QByteArray word = source.mid(wordStart, wordEnd - wordStart);

    const QList<core::Range> highlights = findWordMatches(source, index, word);
    if (highlights.isEmpty())
    {
        stop();
        return;
    }
    m_word = QString::fromUtf8(word);
    m_highlights = highlights;
    renderDecorations();
}

void WordHighlighter::renderDecorations()
{
    // 对位 renderDecorations（:815）+ _beginRenderDecorations（:799）：经 ICodeEditor 契约投放装饰，
    // className 承载语义，承载层翻译成 SCI indicator（对位 links.cpp 的 detected-link 路径）。
    if (!m_editor)
        return;
    clearDecorations();
    QList<editor::IModelDeltaDecoration> decorations;
    decorations.reserve(m_highlights.size());
    for (const core::Range &range : m_highlights)
    {
        editor::IModelDeltaDecoration deco;
        deco.range = range;
        deco.options.className = QString::fromLatin1(kWordHighlightClassName);
        decorations.append(deco);
    }
    m_decorationIds = m_editor->deltaDecorations(m_decorationIds, decorations);
}

void WordHighlighter::clearDecorations()
{
    // 对位 _removeAllDecorations / dispose 的装饰清理段（:786-797 / :865-867）：回收本集合持有的装饰 id。
    if (m_editor && !m_decorationIds.isEmpty())
        m_decorationIds = m_editor->deltaDecorations(m_decorationIds, {});
    m_decorationIds.clear();
}

void WordHighlighter::moveNext()
{
    // 对位 _moveNext（:428）：光标之后的第一个出现处，末尾回绕到首个。
    if (!m_editor || m_highlights.isEmpty())
        return;
    const core::Position caret = m_editor->getSelection().getPosition();
    std::optional<core::Range> target;
    for (const core::Range &range : m_highlights)
    {
        const bool after = range.startLineNumber > caret.lineNumber ||
                           (range.startLineNumber == caret.lineNumber && range.startColumn > caret.column);
        if (after)
        {
            target = range;
            break;
        }
    }
    if (!target)
        target = m_highlights.first(); // 对位 % decorations.length 回绕（:435）
    const core::Selection newSelection = core::Selection::collapsed(target->startLineNumber, target->startColumn);
    m_editor->setSelection(newSelection);
    // 对位 :430 setPosition + revealRangeInCenterIfOutsideViewport：揭示走契约
    // revealRangeInCenter（清零 SCI_GOTOPOS）。
    m_editor->revealRangeInCenter(*target, ScrollType::Smooth);
}

void WordHighlighter::moveBack()
{
    // 对位 _moveBack（:447）：光标之前的最后一个出现处，头部回绕到末个。
    if (!m_editor || m_highlights.isEmpty())
        return;
    const core::Position caret = m_editor->getSelection().getPosition();
    std::optional<core::Range> target;
    for (const core::Range &range : m_highlights)
    {
        const bool before = range.startLineNumber < caret.lineNumber ||
                            (range.startLineNumber == caret.lineNumber && range.startColumn < caret.column);
        if (!before)
            break;
        target = range;
    }
    if (!target)
        target = m_highlights.last();
    const core::Selection newSelection = core::Selection::collapsed(target->startLineNumber, target->startColumn);
    m_editor->setSelection(newSelection);
    // 对位 :449 setPosition + revealRangeInCenterIfOutsideViewport：揭示走契约
    // revealRangeInCenter（清零 SCI_GOTOPOS）。
    m_editor->revealRangeInCenter(*target, ScrollType::Smooth);
}

WordHighlighterContribution::WordHighlighterContribution(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_highlighter(editor, this)
{
}

WordHighlighterContribution *WordHighlighterContribution::get(editor::ICodeEditor *editor)
{
    // 对位 static get(editor)（:871）。
    if (!editor)
        return nullptr;
    return static_cast<WordHighlighterContribution *>(editor->getContribution(ID));
}

void WordHighlighterContribution::dispose()
{
    // 对位 dispose（:914-916 → _wordHighlighter.dispose()）。
    m_highlighter.dispose();
}

bool WordHighlighterContribution::saveViewState() const
{
    // 对位 saveViewState（:911）：装饰是否存在即视图状态。
    return m_highlighter.hasDecorations();
}

void WordHighlighterContribution::restoreViewState(bool state)
{
    // 对位 restoreViewState（:926）：需要恢复才按 250ms 延迟重算。
    if (state)
        m_highlighter.restore(kRestoreDelayMs);
}

void WordHighlighterContribution::moveNext() { m_highlighter.moveNext(); }

void WordHighlighterContribution::moveBack() { m_highlighter.moveBack(); }

void WordHighlighterContribution::stopHighlighting() { m_highlighter.stop(); }

namespace {

// 对位 NextWordHighlightAction（:969 'editor.action.wordHighlight.next'，F7）。
class NextWordHighlightAction final : public EditorAction
{
public:
    NextWordHighlightAction()
        : EditorAction(
              {QStringLiteral("editor.action.wordHighlight.next"), QStringLiteral("Go to Next Symbol Highlight")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        if (auto *contribution = WordHighlighterContribution::get(editor))
            contribution->moveNext();
        return QVariant();
    }
};

// 对位 PrevWordHighlightAction（:984 'editor.action.wordHighlight.prev'，Shift+F7）。
class PrevWordHighlightAction final : public EditorAction
{
public:
    PrevWordHighlightAction()
        : EditorAction(
              {QStringLiteral("editor.action.wordHighlight.prev"), QStringLiteral("Go to Previous Symbol Highlight")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        if (auto *contribution = WordHighlighterContribution::get(editor))
            contribution->moveBack();
        return QVariant();
    }
};

// 对位 TriggerWordHighlightAction（:999 'editor.action.wordHighlight.trigger'）。
class TriggerWordHighlightAction final : public EditorAction
{
public:
    TriggerWordHighlightAction()
        : EditorAction(
              {QStringLiteral("editor.action.wordHighlight.trigger"), QStringLiteral("Trigger Symbol Highlight")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        if (auto *contribution = WordHighlighterContribution::get(editor))
            contribution->wordHighlighter()->trigger();
        return QVariant();
    }
};

// 对位 :1023-1026：registerEditorContribution(Eager) + registerEditorAction 三连
// （差异 7：基准的 hasWordHighlights precondition 由控制器内 hasDecorations() 早退承载）。
struct WordHighlighterRegistrar
{
    WordHighlighterRegistrar()
    {
        static NextWordHighlightAction nextWord;
        static PrevWordHighlightAction prevWord;
        static TriggerWordHighlightAction triggerWord;
        registerEditorAction(&nextWord);
        registerEditorAction(&prevWord);
        registerEditorAction(&triggerWord);
        registerEditorContribution(
            QString::fromUtf8(WordHighlighterContribution::ID),
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new WordHighlighterContribution(editor, editor->getDomNode());
            },
            EditorContributionInstantiation::Eager);
    }
};

const WordHighlighterRegistrar s_wordHighlighterRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

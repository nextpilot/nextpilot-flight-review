#include "editor/contrib/suggest/browser/wordDistance.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/languageProviders.h"

#include "Scintilla.h"

#include <algorithm>

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

namespace {

// 词字符判定（对位 model word 定义 [A-Za-z0-9_]，Scintilla WORDCHARIBUTES 同面）。
bool isWordChar(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_');
}

// 文本行号（0 基）→ 列（1 基）：词表行承载。
struct WordRange
{
    int lineNumber = 0;
    int column = 0; // 词首列（1 基）
};

// 对位基准 BracketSelectionRangeProvider + computeWordRanges：括号嵌套域内
// word → 行列表。本地扫描承载（载体差异 1/2）。
class LocalWordDistance final : public WordDistance
{
public:
    LocalWordDistance(QHash<QString, QList<WordRange>> wordRanges,
                      QList<Range> bracketRanges, core::Position position)
        : m_wordRanges(std::move(wordRanges))
        , m_bracketRanges(std::move(bracketRanges))
        , m_position(std::move(position))
    {
    }

    int distance(const core::Position &anchor, const CompletionItem &item) const override
    {
        // 对位 :73-75：光标漂移即放弃（返回 0 = 不影响）。
        if (!m_position.equals(anchor))
            return 0;
        // 对位 :76-78：Keyword 恒远。
        if (item.kind == CompletionItemKind::Keyword)
            return 2 << 20;
        const auto it = m_wordRanges.constFind(item.label);
        if (it == m_wordRanges.constEnd() || it.value().isEmpty())
            return 2 << 20; // 对位 :82-84：词表未命中恒远
        // 对位 :85-89：binarySearch wordLines（Range.fromPositions(anchor) 起点序）→
        // 命中即取，未命中取 ~idx-1（最近前驱）。
        const WordRange anchorKey{anchor.lineNumber - 1, anchor.column};
        int bestIdx = -1;
        for (int i = 0; i < it.value().size(); ++i)
        {
            const WordRange &wr = it.value()[i];
            if (wr.lineNumber * 10000 + wr.column <= (anchorKey.lineNumber) * 10000 + anchorKey.column)
                bestIdx = i;
            else
                break;
        }
        const WordRange best =
            bestIdx >= 0 ? it.value()[bestIdx] : it.value()[qMax(0, bestIdx)];
        Q_UNUSED(best);
        // 对位 :90-96：括号嵌套逐层递减块距（外层包含 bestWordRange 即 -1）。
        int blockDistance = m_bracketRanges.size();
        for (const Range &range : m_bracketRanges)
        {
            if (!rangeContains(range, best.lineNumber + 1, best.column))
                break;
            blockDistance -= 1;
        }
        return blockDistance;
    }

private:
    static bool rangeContains(const Range &range, int lineNumber, int column)
    {
        // 对位 Range.containsRange：range 包含 (line, col) 点。
        const bool startOk = range.startLineNumber < lineNumber
                             || (range.startLineNumber == lineNumber && range.startColumn <= column);
        const bool endOk = range.endLineNumber > lineNumber
                           || (range.endLineNumber == lineNumber && range.endColumn >= column);
        return startOk && endOk;
    }

    QHash<QString, QList<WordRange>> m_wordRanges;
    QList<Range> m_bracketRanges; // 内层 → 外层
    core::Position m_position;
};

} // namespace

std::unique_ptr<WordDistance> createWordDistance(ScintillaEditorWidget *editor,
                                                 const core::Position &position,
                                                 bool localityBonus)
{
    // 对位 :24-28：localityBonus 关 → None。
    if (!localityBonus)
        return std::make_unique<NoneWordDistance>();
    if (!editor)
        return std::make_unique<NoneWordDistance>();

    const QString text = QString::fromUtf8(editor->content());
    if (text.isEmpty())
        return std::make_unique<NoneWordDistance>();

    // 对位 :36-40 BracketSelectionRangeProvider：光标处向前扫配对开括号链（内层 → 外层），
    // 承载括号嵌套域（'{' 优先，'(' 次之——C 族语义）。
    const int pos1 = static_cast<int>(editor->positionFromLineColumn(position.lineNumber - 1,
                                                                     position.column - 1));
    QList<Range> bracketRanges;
    int depthStart = pos1;
    int depth = 0;
    for (int i = qMin(pos1, text.size() - 1); i >= 0 && bracketRanges.size() < 32; --i)
    {
        const QChar ch = text.at(i);
        if (ch == QLatin1Char('}') || ch == QLatin1Char(')'))
            ++depth;
        else if (ch == QLatin1Char('{') || ch == QLatin1Char('('))
        {
            if (depth > 0)
                --depth;
            else
            {
                // 开括号 → 向前找配对闭括号（同构承载基准 bracket pair 域）。
                int closeDepth = 0;
                int closeIdx = -1;
                for (int j = i + 1; j < text.size(); ++j)
                {
                    const QChar cj = text.at(j);
                    if (cj == QLatin1Char('{') || cj == QLatin1Char('('))
                        ++closeDepth;
                    else if (cj == QLatin1Char('}') || cj == QLatin1Char(')'))
                    {
                        if (closeDepth > 0)
                            --closeDepth;
                        else
                        {
                            closeIdx = j;
                            break;
                        }
                    }
                }
                if (closeIdx >= 0)
                {
                    // 字节偏移 → 行列（1 基，载体：Scintilla 位置即字节偏移）。
                    const auto toLineCol = [&text](int idx) {
                        int line = 1;
                        int col = 1;
                        for (int k = 0; k < idx && k < text.size(); ++k)
                        {
                            if (text.at(k) == QLatin1Char('\n'))
                            {
                                ++line;
                                col = 1;
                            }
                            else
                            {
                                ++col;
                            }
                        }
                        return qMakePair(line, col);
                    };
                    const QPair<int, int> s = toLineCol(i);
                    const QPair<int, int> e = toLineCol(closeIdx + 1);
                    Range r;
                    r.startLineNumber = s.first;
                    r.startColumn = s.second;
                    r.endLineNumber = e.first;
                    r.endColumn = e.second;
                    bracketRanges.append(r);
                    depthStart = i;
                }
            }
        }
    }
    if (bracketRanges.isEmpty())
        return std::make_unique<NoneWordDistance>(); // 对位 :34-35 ranges 空 → None
    Q_UNUSED(depthStart);

    // 对位 :40-52 computeWordRanges：最外层域内 word → 行列表 + 当前词剔除。
    const Range &outer = bracketRanges.last();
    const auto lineColToOffset = [&text](int line, int col) {
        int idx = 0;
        int curLine = 1;
        int curCol = 1;
        while (idx < text.size() && (curLine < line || (curLine == line && curCol < col)))
        {
            if (text.at(idx) == QLatin1Char('\n'))
            {
                ++curLine;
                curCol = 1;
            }
            else
            {
                ++curCol;
            }
            ++idx;
        }
        return idx;
    };
    const int begin = lineColToOffset(outer.startLineNumber, outer.startColumn);
    int end = lineColToOffset(outer.endLineNumber, outer.endColumn);
    end = qMin(end, text.size());

    QHash<QString, QList<WordRange>> wordRanges;
    QString current;
    int currentLine = 1;
    int currentCol = 1;
    int currentStartLine = 1;
    int currentStartCol = 1;
    for (int i = begin; i < end; ++i)
    {
        const QChar ch = text.at(i);
        if (isWordChar(ch))
        {
            if (current.isEmpty())
            {
                currentStartLine = currentLine;
                currentStartCol = currentCol;
            }
            current += ch;
        }
        else
        {
            if (!current.isEmpty())
                wordRanges[current].append({currentStartLine - 1, currentStartCol});
            current.clear();
        }
        if (ch == QLatin1Char('\n'))
        {
            ++currentLine;
            currentCol = 1;
        }
        else
        {
            ++currentCol;
        }
    }
    if (!current.isEmpty())
        wordRanges[current].append({currentStartLine - 1, currentStartCol});

    // 对位 :55-58：剔除当前词（wordUntilPosition.word）。
    // 当前词 = 光标前紧邻词字符序列（基准 getWordUntilPosition 语义）。
    QString wordUntil;
    for (int i = pos1 - 1; i >= 0 && isWordChar(text.at(i)); --i)
        wordUntil.prepend(text.at(i));
    if (!wordUntil.isEmpty())
        wordRanges.remove(wordUntil);

    return std::make_unique<LocalWordDistance>(std::move(wordRanges), std::move(bracketRanges),
                                               position);
}

} // namespace nextpilot::plotscope::editor

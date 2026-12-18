// ScintillaTextModel.cpp —— 对位 VSCode src/vs/editor/common/model/textModel.ts 的契约转发。
// 文本、撤销栈、只读位全部来自 Scintilla 内核（SCI_* 消息），本类不缓存正文，
// 保证「一份文本一份真相」：视图与模型不会漂移。

#include "editor/browser/widget/scintilla/ScintillaTextModel.h"

#include "Scintilla.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

#include <QByteArray>
#include <QString>
#include <memory>

namespace nextpilot::plotscope::scintillaeditor {

namespace {

// 对位 ITextSnapshot：快照即当时的全文（基准 TextModel 的快照有写时复制优化，
// 本仓按需读取，命令路径只用来取文本，不做增量比对）。
class ScintillaTextSnapshot final : public editor::ITextSnapshot
{
public:
    explicit ScintillaTextSnapshot(QString text) : m_text(std::move(text)) {}
    QString read() const override { return m_text; }

private:
    QString m_text;
};

} // namespace

ScintillaTextModel::ScintillaTextModel(ScintillaEditorWidget *view) : m_view(view) {}

const foundation::URI &ScintillaTextModel::uri() const
{
    // 资源身份取编辑器输入（本仓 URI 的 path 即文件路径），只构造一次。
    if (!m_uriReady)
    {
        m_uri = foundation::URI::file(m_view->resource().resource);
        m_uriReady = true;
    }
    return m_uri;
}

int ScintillaTextModel::getVersionId() const { return m_version; }

QString ScintillaTextModel::getValue() const { return QString::fromUtf8(m_view->content()); }

std::unique_ptr<editor::ITextSnapshot> ScintillaTextModel::createSnapshot() const
{
    return std::make_unique<ScintillaTextSnapshot>(getValue());
}

int ScintillaTextModel::getLineCount() const { return static_cast<int>(m_view->send(SCI_GETLINECOUNT)); }

QString ScintillaTextModel::getLineContent(int lineNumber) const
{
    const int lineCount = getLineCount();
    if (lineNumber < 1 || lineNumber > lineCount)
        return QString();
    const sptr_t lineStart = m_view->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(lineNumber - 1));
    const sptr_t lineEnd = m_view->send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(lineNumber - 1));
    QByteArray buffer(static_cast<int>(lineEnd - lineStart) + 1, Qt::Uninitialized);
    Sci_TextRange range{};
    range.chrg.cpMin = static_cast<Sci_Position>(lineStart);
    range.chrg.cpMax = static_cast<Sci_Position>(lineEnd);
    range.lpstrText = buffer.data();
    m_view->send(SCI_GETTEXTRANGE, 0, reinterpret_cast<sptr_t>(&range));
    return QString::fromUtf8(buffer.constData());
}

bool ScintillaTextModel::isReadonly() const { return m_view->send(SCI_GETREADONLY) != 0; }

foundation::Event<void> ScintillaTextModel::onDidChangeContent() const
{
    // 内容变更事件由视图经 dirty 回调广播；模型侧暂无独立订阅者，按无事件返回
    // （基准 ITextModel.onDidChangeContent 的消费者是 editorStatus，本仓经视图直连）。
    return foundation::eventNoneVoid();
}

foundation::Event<void> ScintillaTextModel::onWillDispose() const { return foundation::eventNoneVoid(); }

void ScintillaTextModel::dispose()
{
    // 模型由视图持有（生命周期跟随控件），此处不析构自身。
}

QString ScintillaTextModel::getEncoding() const { return m_view->encoding(); }
QString ScintillaTextModel::getEOL() const { return m_view->eol(); }
int ScintillaTextModel::tabSize() const { return m_view->tabSize(); }
bool ScintillaTextModel::insertSpaces() const { return m_view->insertSpaces(); }
QString ScintillaTextModel::getLanguageId() const { return m_view->languageId(); }

void ScintillaTextModel::pushStackElement()
{
    // 对位 model.ts:1242：把当前累积的编辑切分出一个 undo 步骤。
    // Scintilla 每次修改自动成步，无累积编辑需要切分，故无操作（结果与基准一致）。
}

void ScintillaTextModel::undo() { m_view->send(SCI_UNDO); }
void ScintillaTextModel::redo() { m_view->send(SCI_REDO); }

// 对位 textModel.ts:742 mightContainUnusualLineTerminators：判全文是否含
// Line Separator (U+2028) / Paragraph Separator (U+2029)。载体差异：基准由文本
// buffer 的位标记 O(1) 判定，此处按 UTF-8 解码扫描（Scintilla 不缓存该标记）。
bool ScintillaTextModel::containsUnusualLineTerminatorBytes(const QByteArray &text)
{
    // 按 UTF-8 字节扫 E2 80 A8 (U+2028) / E2 80 A9 (U+2029)：与 remove 的删除判据同一口径。
    for (int i = 0; i + 2 < text.size(); ++i)
    {
        if (static_cast<unsigned char>(text.at(i)) == 0xE2 && static_cast<unsigned char>(text.at(i + 1)) == 0x80 &&
            (static_cast<unsigned char>(text.at(i + 2)) == 0xA8 || static_cast<unsigned char>(text.at(i + 2)) == 0xA9))
            return true;
    }
    return false;
}

bool ScintillaTextModel::mightContainUnusualLineTerminators() const
{
    return containsUnusualLineTerminatorBytes(m_view->content());
}

// 对位 textModel.ts:750 removeUnusualLineTerminators(selections)：删除全文的
// U+2028/U+2029，并按传入 selections 保持选区（基准经 pushEditOperations 的 selections
// 参数完成跟踪）。
// 载体差异：基准经 findMatches + 一次 pushEditOperations 成组；Scintilla 以 UTF-8 字节位
// 从后向前逐个删（避免偏移漂移），包在一个 undo 组内（对位基准单撤销单元）。
void ScintillaTextModel::removeUnusualLineTerminators(const QList<editor::core::Selection> &selections)
{
    const QByteArray raw = m_view->content();
    QList<int> offsets; // 被删字符起始字节位，升序
    for (int i = 0; i + 2 < raw.size();)
    {
        // U+2028 = E2 80 A8 / U+2029 = E2 80 A9，UTF-8 恒 3 字节。
        if (static_cast<unsigned char>(raw.at(i)) == 0xE2 && static_cast<unsigned char>(raw.at(i + 1)) == 0x80 &&
            (static_cast<unsigned char>(raw.at(i + 2)) == 0xA8 || static_cast<unsigned char>(raw.at(i + 2)) == 0xA9))
        {
            offsets.append(i);
            i += 3;
        }
        else
        {
            ++i;
        }
    }
    if (offsets.isEmpty())
        return;

    // 编辑位移映射（对位基准 pushEditOperations 对 selections 的跟踪语义）：
    //   位置在被删字符起点之前 → 不动；落在该字符字节区间内 → 折叠到起点；在其之后 → 左移 3。
    const auto mapOffset = [&offsets](int pos) {
        for (const int off : offsets)
        {
            if (pos >= off + 3)
                pos -= 3;
            else if (pos > off)
                pos = off;
        }
        return pos;
    };

    // selections 首项为主选区（对位 getSelections 列表顺序）。附加选区不承载——
    // 与 widget setSelections 同口径（多光标命令面未接，契约面只保主选区）。
    const editor::core::Selection mainSelection = selections.isEmpty() ? m_view->getSelection() : selections.first();
    const int anchor = mapOffset(static_cast<int>(m_view->positionFromLineColumn(
        mainSelection.selectionStartLineNumber(), mainSelection.selectionStartColumn())));
    const int caret = mapOffset(static_cast<int>(
        m_view->positionFromLineColumn(mainSelection.positionLineNumber(), mainSelection.positionColumn())));

    m_view->send(SCI_BEGINUNDOACTION);
    for (int i = offsets.size() - 1; i >= 0; --i)
    {
        const int pos = offsets.at(i);
        m_view->send(SCI_SETTARGETRANGE, pos, pos + 3);
        m_view->send(SCI_REPLACETARGET, 0, reinterpret_cast<sptr_t>(""));
    }
    m_view->send(SCI_ENDUNDOACTION);
    m_view->send(SCI_SETSEL, static_cast<uptr_t>(anchor), static_cast<sptr_t>(caret));
}

int ScintillaTextModel::getLineMaxColumn(int lineNumber) const
{
    // 对位 getLineMaxColumn：行字符数 + 1。Scintilla 的字节位置换算到字符列，
    // 需要用 SCI_GETLINEENDPOSITION 与行首的差值（UTF-8 多字节逐字符计数）。
    const int lineCount = getLineCount();
    if (lineNumber < 1 || lineNumber > lineCount)
        return 1;
    const sptr_t lineStart = m_view->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(lineNumber - 1));
    const sptr_t lineEnd = m_view->send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(lineNumber - 1));
    if (lineEnd <= lineStart)
        return 1;
    // 按字符列（非字节）返回：基准列号是 UTF-16 码元口径，本仓统一按字符计。
    return static_cast<int>(
               m_view->send(SCI_COUNTCHARACTERS, static_cast<uptr_t>(lineStart), static_cast<sptr_t>(lineEnd))) +
           1;
}

QString ScintillaTextModel::getValueInRange(const editor::core::Range &range) const
{
    const int lineCount = getLineCount();
    if (lineCount <= 0)
        return QString();
    const editor::core::Range r(range);
    const sptr_t start = m_view->positionFromLineColumn(r.startLineNumber, r.startColumn);
    const sptr_t end = m_view->positionFromLineColumn(r.endLineNumber, r.endColumn);
    const sptr_t from = qMin(start, end);
    const sptr_t to = qMax(start, end);
    if (to <= from)
        return QString();
    QByteArray buffer(static_cast<int>(to - from) + 1, Qt::Uninitialized);
    Sci_TextRange textRange{};
    textRange.chrg.cpMin = static_cast<Sci_Position>(from);
    textRange.chrg.cpMax = static_cast<Sci_Position>(to);
    textRange.lpstrText = buffer.data();
    m_view->send(SCI_GETTEXTRANGE, 0, reinterpret_cast<sptr_t>(&textRange));
    return QString::fromUtf8(buffer.constData());
}

// 位置↔偏移（对位 model.ts getOffsetAt/getPositionAt）：Scintilla 字节位记账，
// 走 widget 换算，UTF-8 多字节字符下坐标不漂移（基类默认按 QString 字符数会偏）。
int ScintillaTextModel::getOffsetAt(const editor::core::Position &position) const
{
    const sptr_t offset = m_view->positionFromLineColumn(position.lineNumber, position.column);
    return static_cast<int>(offset);
}

editor::core::Position ScintillaTextModel::getPositionAt(int offset) const
{
    const sptr_t pos = qBound<sptr_t>(static_cast<sptr_t>(0), static_cast<sptr_t>(offset), m_view->send(SCI_GETLENGTH));
    const int line0 = static_cast<int>(m_view->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(pos)));
    const sptr_t lineStart = m_view->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line0));
    // 列号按字符数计（对位基准 UTF-16 码元列；本仓以 UTF-8 字符简化），与
    // getLineMaxColumn/positionFromLineColumn 同口径。不能用 SCI_GETCOLUMN：那是 tab
    // 展开后的显示列（\t 占多列），会让 byte→Position→byte 往返在含 tab 行上不闭合。
    const int column =
        static_cast<int>(m_view->send(SCI_COUNTCHARACTERS, static_cast<uptr_t>(lineStart), static_cast<sptr_t>(pos))) +
        1;
    return editor::core::Position(line0 + 1, column);
}

// 词查询（对位 model.ts getWordAtPosition）：承载层用 SCI_WORDSTARTPOSITION/END 保住
// Scintilla 分词语义。whitespace=true 让光标落在标识符上时取该标识符边界（对位基准当前词）；
// 命中区间经 getPositionAt 换成 1 基列，word 文本经 getValueInRange 取，返回 IWordAtPosition。
std::optional<editor::core::IWordAtPosition>
ScintillaTextModel::getWordAtPosition(const editor::core::Position &position) const
{
    if (!m_view)
        return std::nullopt;
    const sptr_t caret = getOffsetAt(position);
    const sptr_t start = m_view->send(SCI_WORDSTARTPOSITION, static_cast<uptr_t>(caret), true);
    const sptr_t end = m_view->send(SCI_WORDENDPOSITION, static_cast<uptr_t>(caret), true);
    if (end <= start)
        return std::nullopt;
    const editor::core::Position from = getPositionAt(static_cast<int>(start));
    const editor::core::Position to = getPositionAt(static_cast<int>(end));
    editor::core::IWordAtPosition word;
    word.word = getValueInRange(editor::core::Range(from.lineNumber, from.column, to.lineNumber, to.column));
    word.startColumn = from.column;
    word.endColumn = to.column;
    return word;
}

// ---- ITextModel 装饰查询（IL43YG）----
// 三个查询共用同一份只读全量快照，按各自语义过滤；不改表、不重绘。
// 载体差异：基准装饰挂在 ITextModel，本仓挂在编辑器承载层，故经 m_view 桥读取；
// filterOutValidation / filterFontDecorations 本仓装饰表暂无 validation / font 分类，
// 按「无该类装饰」处理（不过滤任何项），头注登记于 ITextModel 声明处。

namespace {

// ownerId 过滤：非空则只保留同归属者的装饰（对位基准 ownerId 过滤）。
bool ownerMatches(const editor::IModelDecoration &decoration, const QString &ownerId)
{
    return ownerId.isEmpty() || decoration.ownerId == ownerId;
}

} // namespace

QList<editor::IModelDecoration> ScintillaTextModel::getAllDecorations(const QString &ownerId, bool filterOutValidation,
                                                                      bool filterFontDecorations) const
{
    Q_UNUSED(filterOutValidation);
    Q_UNUSED(filterFontDecorations);
    QList<editor::IModelDecoration> result;
    if (!m_view)
        return result;
    for (const editor::IModelDecoration &decoration : m_view->getAllDecorationsForModel())
    {
        if (ownerMatches(decoration, ownerId))
            result.append(decoration);
    }
    return result;
}

QList<editor::IModelDecoration> ScintillaTextModel::getLinesDecorations(int startLineNumber, int endLineNumber,
                                                                        const QString &ownerId,
                                                                        bool filterOutValidation,
                                                                        bool filterFontDecorations) const
{
    if (endLineNumber < startLineNumber)
        return {};
    QList<editor::IModelDecoration> result;
    if (!m_view)
        return result;
    for (const editor::IModelDecoration &decoration : m_view->getAllDecorationsForModel())
    {
        if (!ownerMatches(decoration, ownerId))
            continue;
        // 行区间相交判定（对位基准 getLinesDecorations 按 [start,end] 行过滤）。
        if (decoration.range.endLineNumber < startLineNumber || decoration.range.startLineNumber > endLineNumber)
            continue;
        Q_UNUSED(filterOutValidation);
        Q_UNUSED(filterFontDecorations);
        result.append(decoration);
    }
    return result;
}

QList<editor::IModelDecoration> ScintillaTextModel::getOverviewRulerDecorations(const QString &ownerId,
                                                                                bool filterOutValidation,
                                                                                bool filterFontDecorations) const
{
    Q_UNUSED(filterOutValidation);
    Q_UNUSED(filterFontDecorations);
    QList<editor::IModelDecoration> result;
    if (!m_view)
        return result;
    for (const editor::IModelDecoration &decoration : m_view->getAllDecorationsForModel())
    {
        if (!ownerMatches(decoration, ownerId))
            continue;
        // overview ruler 分类：options.overviewRuler 有值即渲染到 overview ruler（对位基准）。
        if (decoration.options && decoration.options->overviewRuler.has_value())
            result.append(decoration);
    }
    return result;
}

// 对位 model.ts :findMatchesLineByLine：在 [searchRange) 内按 SearchData 逐处查找。
// 承载层翻译成 SCI_SEARCHINTARGET：wholeWord（wordSeparators 非空）→ SCFIND_WHOLEWORD，
// matchCase → SCFIND_MATCHCASE，regex 源串非空 → SCFIND_REGEXP；保住 Scintilla 语义不回退。
QList<editor::FindMatch> ScintillaTextModel::findMatchesLineByLine(const editor::core::Range &searchRange,
                                                                   const editor::SearchData &searchData,
                                                                   bool captureMatches, int limitResultCount) const
{
    QList<editor::FindMatch> result;
    if (!m_view || searchRange.isEmpty())
        return result;

    const QByteArray needle =
        searchData.simpleSearch.isEmpty() ? searchData.regex.toUtf8() : searchData.simpleSearch.toUtf8();
    if (needle.isEmpty())
        return result;

    int flags = 0;
    if (searchData.matchCase)
        flags |= SCFIND_MATCHCASE;
    if (searchData.wordSeparators)
        flags |= SCFIND_WHOLEWORD;
    if (searchData.simpleSearch.isEmpty() && !searchData.regex.isEmpty())
        flags |= SCFIND_REGEXP;
    m_view->send(SCI_SETSEARCHFLAGS, static_cast<uptr_t>(flags));

    int scan = getOffsetAt(searchRange.getStartPosition());
    const int end = getOffsetAt(searchRange.getEndPosition());
    while (scan < end && (limitResultCount < 0 || result.size() < limitResultCount))
    {
        m_view->send(SCI_SETTARGETSTART, static_cast<uptr_t>(scan));
        m_view->send(SCI_SETTARGETEND, static_cast<uptr_t>(end));
        const sptr_t found = m_view->send(SCI_SEARCHINTARGET, static_cast<uptr_t>(needle.size()),
                                          reinterpret_cast<sptr_t>(needle.constData()));
        if (found < 0)
            break;
        const int hitStart = static_cast<int>(m_view->send(SCI_GETTARGETSTART));
        const int hitEnd = static_cast<int>(m_view->send(SCI_GETTARGETEND));
        if (hitEnd <= hitStart)
            break; // 防零长匹配死循环（基准空 regex 命中由调用方规避）
        const editor::core::Position from = getPositionAt(hitStart);
        const editor::core::Position to = getPositionAt(hitEnd);
        QStringList captures;
        if (captureMatches)
            captures.append(QString::fromUtf8(needle));
        result.append(
            editor::FindMatch(editor::core::Range(from.lineNumber, from.column, to.lineNumber, to.column), captures));
        scan = hitEnd;
    }
    return result;
}

} // namespace nextpilot::plotscope::scintillaeditor

#include "editor/contrib/inPlaceReplace/browser/inPlaceReplace.h"

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

// 光标所在词的字节边界（对位 ITextModel.getWordAtPosition；承载层用 SCI 分词语义）。
QPair<int, int> wordBytesAt(editor::ITextModel *model, int offset)
{
    const core::Position caret = model->getPositionAt(offset);
    const auto word = model->getWordAtPosition(caret);
    if (!word.has_value())
        return {offset, offset};
    return {model->getOffsetAt(core::Position(caret.lineNumber, word->startColumn)),
            model->getOffsetAt(core::Position(caret.lineNumber, word->endColumn))};
}

// 对位 editor.executeEdits：字节区间 [start,end) 替换为 text（单撤销单元）。
// byte↔Position 换算经契约 ITextModel，contrib 只见中性 Range；返回插入点字节位，
// 与原 replaceRange 语义一致（start + 文本字节数）。
int replaceBytes(editor::ICodeEditor *editor, int start, int end, const QByteArray &text)
{
    const auto model = editor->getModel();
    const core::Position from = model->getPositionAt(start);
    const core::Position to = model->getPositionAt(end);
    const core::Range range(from.lineNumber, from.column, to.lineNumber, to.column);
    editor->executeEdits(QStringLiteral("inPlaceReplace"),
                         {core::EditOperation::replace(range, QString::fromUtf8(text))});
    return start + static_cast<int>(text.size());
}

// 对位 inPlaceReplaceCommand.ts 的 valueSetReplacement 装饰 className：
// 经 ICodeEditor.deltaDecorations 投放，className 承载语义，样式映射归承载层。
constexpr char kInPlaceReplaceClassName[] = "valueSetReplacement";

// 对位 InPlaceReplaceCommand.computeCursorState（inPlaceReplaceCommand.ts:26-45）。
struct ReplaceResult
{
    int rangeStart = 0;
    int rangeEnd = 0;
    QByteArray value;
};

// 载体差异 1（数值分支）：对位 editorSimpleWorker._navigateValueSet 数值路径——
// 纯数字文本 ±1（up 加 down 减，十进制字符串承载）。
bool navigateNumber(const QString &text, bool up, QString &out)
{
    bool ok = false;
    const qlonglong n = text.toLongLong(&ok);
    if (!ok)
        return false;
    out = QString::number(up ? n + 1 : n - 1);
    return true;
}

// 载体差异 1（字符串分支）：对位 _navigateValueSet 正则出现序——全文大小写不敏感收集
// 该文本的全部出现位置，up 取当前之后下一处（无则回卷首处）、down 取之前上一处
// （无则回卷末处）。
bool navigateWord(editor::ICodeEditor *editor, const QString &word, int wordStart, bool up, ReplaceResult &out)
{
    if (word.trimmed().isEmpty())
        return false;
    const int length = editor->getModel()->getValue().toUtf8().size();
    const QByteArray raw = editor->getModel()->getValue().toUtf8().mid(0, (length) - (0));
    const QString doc = QString::fromUtf8(raw);
    QList<int> occurrences;
    for (int idx = doc.indexOf(word, 0, Qt::CaseInsensitive); idx >= 0;
         idx = doc.indexOf(word, idx + word.size(), Qt::CaseInsensitive))
        occurrences.append(idx);
    if (occurrences.isEmpty())
        return false;
    // 字节偏移 → UTF-16 索引：wordStart 为字节偏移，换算当前词的 doc 索引。
    const QByteArray head = editor->getModel()->getValue().toUtf8().mid(0, (wordStart) - (0));
    const int docCurrent = QString::fromUtf8(head).size();
    int hit = -1;
    if (up)
    {
        for (int pos : occurrences) // 下一处：当前之后最近的出现
            if (pos > docCurrent)
            {
                hit = pos;
                break;
            }
        if (hit < 0)
            hit = occurrences.first(); // 回卷首处
    }
    else
    {
        for (int i = occurrences.size() - 1; i >= 0; --i) // 上一处：当前之前最近的出现
            if (occurrences.at(i) < docCurrent)
            {
                hit = occurrences.at(i);
                break;
            }
        if (hit < 0)
            hit = occurrences.last(); // 回卷末处
    }
    if (hit < 0 || hit == docCurrent)
        return false;
    const QByteArray before = QString(doc.left(hit)).toUtf8();
    const QByteArray value = QString(doc.mid(hit, word.size())).toUtf8();
    out.rangeStart = before.size();
    out.rangeEnd = out.rangeStart + value.size();
    out.value = value;
    return true;
}

} // namespace

InPlaceReplaceController::InPlaceReplaceController(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    m_decorationsRemover.setSingleShot(true);
    m_decorationsRemover.setInterval(350); // 对位 :94 timeout(350)
    connect(&m_decorationsRemover, &QTimer::timeout, this, [this]() {
        if (!m_editor || m_decorationIds.isEmpty())
            return;
        m_decorationIds = m_editor->deltaDecorations(m_decorationIds, {});
    });
}

InPlaceReplaceController *InPlaceReplaceController::get(editor::ICodeEditor *editor)
{
    // 对位 :31 editor.getContribution<ID> 的类型化包装。
    return static_cast<InPlaceReplaceController *>(editor->getContribution(ID));
}

void InPlaceReplaceController::dispose() { m_editor = nullptr; }

void InPlaceReplaceController::run(bool up)
{
    if (!m_editor || !m_editor->hasModel())
        return;
    // 选区起止字节位经契约 getSelection + getOffsetAt 取得（清零 SCI_GETSELECTIONSTART/END）。
    const core::Selection selection = m_editor->getSelection();
    const int selStart = m_editor->getModel()->getOffsetAt(selection.getStartPosition());
    const int selEnd = m_editor->getModel()->getOffsetAt(selection.getEndPosition());
    const bool selectionEmpty = selStart == selEnd;
    // 对位 :52-56：跨行选区不接受。行号经契约 getPositionAt 取得（清零 SCI_LINEFROMPOSITION）。
    if (m_editor->getModel()->getPositionAt(selStart).lineNumber !=
        m_editor->getModel()->getPositionAt(selEnd).lineNumber)
        return;

    // 载体差异 1：navigateValueSet 本地承载——先选区文本（数值分支），退词文本（字符串分支）。
    ReplaceResult result;
    bool hasResult = false;
    // 光标字节位经契约 getOffsetAt(getSelection().getPosition()) 取得（清零 SCI_GETCURRENTPOS）。
    const int caret = m_editor->getModel()->getOffsetAt(selection.getPosition());
    if (!selectionEmpty)
    {
        const QString selText =
            QString::fromUtf8(m_editor->getModel()->getValue().toUtf8().mid(selStart, (selEnd) - (selStart)));
        QString numberValue;
        if (navigateNumber(selText, up, numberValue))
        {
            result.rangeStart = selStart;
            result.rangeEnd = selEnd;
            result.value = numberValue.toUtf8();
            hasResult = true;
        }
    }
    if (!hasResult)
    {
        // 词边界经契约 getWordAtPosition（承载层 SCI 分词），字节换算走 getOffsetAt。
        const QPair<int, int> wordBytes = wordBytesAt(m_editor->getModel(), caret);
        const int wordStart = wordBytes.first;
        const int wordEnd = wordBytes.second;
        if (wordEnd > wordStart)
        {
            const QString word =
                QString::fromUtf8(m_editor->getModel()->getValue().toUtf8().mid(wordStart, (wordEnd) - (wordStart)));
            QString numberValue;
            if (navigateNumber(word, up, numberValue))
            {
                result.rangeStart = wordStart;
                result.rangeEnd = wordEnd;
                result.value = numberValue.toUtf8();
                hasResult = true;
            }
            else
            {
                hasResult = navigateWord(m_editor, word, wordStart, up, result);
            }
        }
    }
    if (!hasResult || result.value.isEmpty())
        return; // 对位 :78-81：无结果早退

    // 对位 InPlaceReplaceCommand：替换 + 光标语义（载体差异 3）。
    m_editor->pushUndoStop(); // 对位 :87 pushUndoStop（清零 SCI_BEGIN/ENDUNDOACTION）
    replaceBytes(m_editor, result.rangeStart, result.rangeEnd, result.value);
    m_editor->popUndoStop();
    if (selectionEmpty)
    {
        // 对位 :38-41：光标 min(positionColumn, 替换末列)。置位走契约（清零 SCI_SETSEL）。
        const int newCaret = qMin(caret <= selStart ? selStart : caret, result.rangeStart + result.value.size());
        m_editor->setPosition(m_editor->getModel()->getPositionAt(newCaret));
    }
    else
    {
        // 对位 :30-36：非空选区收窄至替换文本。置位走契约（清零 SCI_SETSEL）。
        const core::Position from = m_editor->getModel()->getPositionAt(result.rangeStart);
        const core::Position to = m_editor->getModel()->getPositionAt(result.rangeStart + result.value.size());
        m_editor->setSelection(
            core::Selection::liftSelection(core::Selection(from.lineNumber, from.column, to.lineNumber, to.column)));
    }

    // 对位 :93-97：高亮替换区，350ms 后清除。经 ICodeEditor 契约投放 className 装饰，
    // 字节区间经 ITextModel.getPositionAt 转 Range（清零字节级 indicator 调用）。
    const core::Position from = m_editor->getModel()->getPositionAt(result.rangeStart);
    const core::Position to = m_editor->getModel()->getPositionAt(result.rangeStart + result.value.size());
    editor::IModelDeltaDecoration deco;
    deco.range = core::Range(from.lineNumber, from.column, to.lineNumber, to.column);
    deco.options.className = QString::fromLatin1(kInPlaceReplaceClassName);
    m_decorationIds = m_editor->deltaDecorations(m_decorationIds, {deco});
    m_decorationsRemover.start();
}

namespace {

class InPlaceReplaceUp final : public EditorAction
{
public:
    InPlaceReplaceUp()
        : EditorAction(
              {QStringLiteral("editor.action.inPlaceReplace.up"), QStringLiteral("Replace with Previous Value")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        if (InPlaceReplaceController *c = InPlaceReplaceController::get(editor))
            c->run(false); // 对位 :135 controller.run(id, false)
        return QVariant();
    }
};

class InPlaceReplaceDown final : public EditorAction
{
public:
    InPlaceReplaceDown()
        : EditorAction({QStringLiteral("editor.action.inPlaceReplace.down"), QStringLiteral("Replace with Next Value")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        if (InPlaceReplaceController *c = InPlaceReplaceController::get(editor))
            c->run(true); // 对位 :155 controller.run(id, true)
        return QVariant();
    }
};

class InPlaceReplaceRegistrar
{
public:
    InPlaceReplaceRegistrar()
    {
        // 对位 :182 registerEditorContribution(..., Lazy) + :184-185 两 action。
        registerEditorContribution(
            QString::fromUtf8(InPlaceReplaceController::ID),
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new InPlaceReplaceController(editor, editor->getDomNode());
            },
            EditorContributionInstantiation::Lazy);
        static InPlaceReplaceUp up;
        static InPlaceReplaceDown down;
        registerEditorAction(&up);
        registerEditorAction(&down);
    }
};

const InPlaceReplaceRegistrar s_inPlaceReplaceRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

#include "editor/contrib/inPlaceReplace/browser/inPlaceReplace.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 载体差异 4：valueSetReplacement 装饰 → indicator 槽 12（槽位表：…/ 10 括号匹配 /
// 11 选区锚点 / 12 原位替换高亮）。
constexpr int kInPlaceReplaceIndicator = 12;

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
bool navigateWord(ScintillaEditorWidget *editor, const QString &word, int wordStart, bool up, ReplaceResult &out)
{
    if (word.trimmed().isEmpty())
        return false;
    const int length = static_cast<int>(editor->send(SCI_GETLENGTH));
    const QByteArray raw = scintillaEdit::rangeText(editor, 0, length);
    const QString doc = QString::fromUtf8(raw);
    QList<int> occurrences;
    for (int idx = doc.indexOf(word, 0, Qt::CaseInsensitive); idx >= 0;
         idx = doc.indexOf(word, idx + word.size(), Qt::CaseInsensitive))
        occurrences.append(idx);
    if (occurrences.isEmpty())
        return false;
    // 字节偏移 → UTF-16 索引：wordStart 为字节偏移，换算当前词的 doc 索引。
    const QByteArray head = scintillaEdit::rangeText(editor, 0, wordStart);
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

InPlaceReplaceController::InPlaceReplaceController(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 载体差异 4：INDIC_FULLBOX 蓝框承载 valueSetReplacement 类装饰。
    m_editor->send(SCI_INDICSETSTYLE, kInPlaceReplaceIndicator, INDIC_FULLBOX);
    m_editor->send(SCI_INDICSETFORE, kInPlaceReplaceIndicator, 0x4FC3F7);
    m_decorationsRemover.setSingleShot(true);
    m_decorationsRemover.setInterval(350); // 对位 :94 timeout(350)
    connect(&m_decorationsRemover, &QTimer::timeout, this, [this]() {
        if (!m_editor)
            return;
        m_editor->send(SCI_SETINDICATORCURRENT, kInPlaceReplaceIndicator);
        m_editor->send(SCI_INDICATORCLEARRANGE, 0, m_editor->send(SCI_GETLENGTH));
    });
}

InPlaceReplaceController *InPlaceReplaceController::get(ScintillaEditorWidget *editor)
{
    // 对位 :31 editor.getContribution<ID> 的类型化包装。
    return static_cast<InPlaceReplaceController *>(editor->getContribution(ID));
}

void InPlaceReplaceController::dispose() { m_editor = nullptr; }

void InPlaceReplaceController::run(bool up)
{
    if (!m_editor)
        return;
    const int selStart = static_cast<int>(m_editor->send(SCI_GETSELECTIONSTART));
    const int selEnd = static_cast<int>(m_editor->send(SCI_GETSELECTIONEND));
    const bool selectionEmpty = selStart == selEnd;
    // 对位 :52-56：跨行选区不接受。
    if (static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, selStart)) !=
        static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, selEnd)))
        return;

    // 载体差异 1：navigateValueSet 本地承载——先选区文本（数值分支），退词文本（字符串分支）。
    ReplaceResult result;
    bool hasResult = false;
    const int caret = static_cast<int>(m_editor->send(SCI_GETCURRENTPOS));
    if (!selectionEmpty)
    {
        const QString selText = QString::fromUtf8(scintillaEdit::rangeText(m_editor, selStart, selEnd));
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
        const int wordStart = static_cast<int>(m_editor->send(SCI_WORDSTARTPOSITION, caret, true));
        const int wordEnd = static_cast<int>(m_editor->send(SCI_WORDENDPOSITION, caret, true));
        if (wordEnd > wordStart)
        {
            const QString word = QString::fromUtf8(scintillaEdit::rangeText(m_editor, wordStart, wordEnd));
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
    m_editor->send(SCI_BEGINUNDOACTION); // 对位 :87 pushUndoStop
    scintillaEdit::replaceRange(m_editor, result.rangeStart, result.rangeEnd, result.value);
    m_editor->send(SCI_ENDUNDOACTION);
    if (selectionEmpty)
    {
        // 对位 :38-41：光标 min(positionColumn, 替换末列)。
        const int newCaret = qMin(caret <= selStart ? selStart : caret, result.rangeStart + result.value.size());
        m_editor->send(SCI_SETSEL, newCaret, newCaret);
    }
    else
    {
        // 对位 :30-36：非空选区收窄至替换文本。
        m_editor->send(SCI_SETSEL, result.rangeStart, result.rangeStart + result.value.size());
    }

    // 对位 :93-97：高亮替换区，350ms 后清除（载体差异 4）。
    m_editor->send(SCI_SETINDICATORCURRENT, kInPlaceReplaceIndicator);
    m_editor->send(SCI_INDICATORCLEARRANGE, 0, m_editor->send(SCI_GETLENGTH));
    m_editor->send(SCI_INDICATORFILLRANGE, result.rangeStart, result.value.size());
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
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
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
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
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
            [](ScintillaEditorWidget *editor) -> IEditorContribution * {
                return new InPlaceReplaceController(editor, editor);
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

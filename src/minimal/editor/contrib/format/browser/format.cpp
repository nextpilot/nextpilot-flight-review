#include "editor/contrib/format/browser/format.h"

#include "base/common/lifecycle.h"
#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/formatting.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// TextEdit[] 应用（对位 formattingEdit.ts :38-66 的 EditingState 推进算法）：
// 基准按位置降序应用防偏移；单组 undo 承载。
bool applyEdits(ScintillaEditorWidget *editor, const QList<TextEdit> &edits)
{
    if (edits.isEmpty())
        return false;
    editor->send(SCI_BEGINUNDOACTION);
    for (const TextEdit &edit : edits)
    {
        // languages::Range（1 基行列）→ 字节区间。
        const int start = editor->positionFromLineColumn(edit.range.startLineNumber, edit.range.startColumn);
        const int end = editor->positionFromLineColumn(edit.range.endLineNumber, edit.range.endColumn);
        scintillaEdit::replaceRange(editor, start, end, edit.newText.toUtf8());
    }
    editor->send(SCI_ENDUNDOACTION);
    return true;
}

OutlineTarget targetOf(ScintillaEditorWidget *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
    return target;
}

} // namespace

bool executeFormatDocumentProvider(ScintillaEditorWidget *editor)
{
    // 对位 formattingEdit.ts :68-108：第一个可用 provider 的 edits 直接应用。
    const QList<DocumentFormattingEditProvider *> providers =
        DocumentFormattingEditProviderRegistry::instance().allFor(editor->languageId());
    if (providers.isEmpty())
        return false; // 基准 NoProviderError 路径（载体差异 2：静默）
    return applyEdits(editor, providers.first()->provideDocumentFormattingEdits(targetOf(editor)));
}

bool triggerOnTypeFormatting(ScintillaEditorWidget *editor, QChar ch)
{
    // 对位 languages.ts OnTypeFormattingEditProvider 消费面 + format.ts 调度。
    if (!editor || !editor->hasModel())
        return false;
    const QList<OnTypeFormattingEditProvider *> providers =
        OnTypeFormattingEditProviderRegistry::instance().allFor(editor->languageId());
    if (!providers.isEmpty())
    {
        const int line1 = editor->currentLine() + 1;
        const int column1 = editor->currentColumn() + 1;
        const QList<TextEdit> edits =
            providers.first()->provideOnTypeFormattingEdits(targetOf(editor), line1, column1, ch);
        return applyEdits(editor, edits);
    }
    // 无 provider：'\n' 走基本 autoIndent（缩进继承 + 括号加深——基准语言配置
    // indentRules 默认面；语言生态的 indentRules 接入后切 provider 驱动）。
    if (ch != QLatin1Char('\n'))
        return false;
    const int line0 = editor->currentLine(); // 新行（0 基）
    if (line0 == 0)
        return false;
    // 前导空白继承：取上一行前导空白（SCI_GETLINE + 前缀扫描）。
    const int prevLen = static_cast<int>(editor->send(SCI_LINELENGTH, line0 - 1));
    QByteArray prev(static_cast<int>(editor->send(SCI_GETLINE, line0 - 1)), '\0');
    editor->send(SCI_GETLINE, line0 - 1, reinterpret_cast<sptr_t>(prev.data()));
    prev.truncate(prevLen);
    QString indent;
    for (const char c : prev)
    {
        if (c == ' ' || c == '\t')
            indent += QLatin1Char(c);
        else
            break;
    }
    // 括号加深：上一行以 '{'/':' 结尾 → 缩进进一层（tabSize 面以同宽空格承载，登记）。
    const QString prevTrimmed = QString::fromUtf8(prev).trimmed();
    if (prevTrimmed.endsWith(QLatin1Char('{')) || prevTrimmed.endsWith(QLatin1Char(':')))
        indent += QStringLiteral("    ");
    if (indent.isEmpty())
        return false;
    const int lineStart = static_cast<int>(editor->send(SCI_POSITIONFROMLINE, line0));
    editor->send(SCI_BEGINUNDOACTION);
    scintillaEdit::replaceRange(editor, lineStart, lineStart, indent.toUtf8());
    editor->send(SCI_ENDUNDOACTION);
    return true;
}

bool executeFormatRangeProvider(ScintillaEditorWidget *editor, const core::Range &range)
{
    const QList<DocumentRangeFormattingEditProvider *> providers =
        DocumentRangeFormattingEditProviderRegistry::instance().allFor(editor->languageId());
    if (providers.isEmpty())
        return false;
    Range langRange{range.startLineNumber, range.startColumn, range.endLineNumber, range.endColumn};
    return applyEdits(editor, providers.first()->provideDocumentRangeFormattingEdits(targetOf(editor), langRange));
}

namespace {

// FormatDocumentAction（formatActions.ts:214）。
class FormatDocumentAction final : public EditorAction
{
public:
    FormatDocumentAction()
        : EditorAction({QStringLiteral("editor.action.formatDocument"), QStringLiteral("Format Document")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :227-244：无 provider → alert（载体差异 2：静默 false）。
        return QVariant(executeFormatDocumentProvider(editor));
    }
};

// FormatSelectionAction（formatActions.ts:246）。
class FormatSelectionAction final : public EditorAction
{
public:
    FormatSelectionAction()
        : EditorAction({QStringLiteral("editor.action.formatSelection"), QStringLiteral("Format Selection")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :260-287：选区 → formatRange；minimumFormattingRange 裁剪语义（差异 3）：
        // 无选区 → 光标行整行。
        // 取字段构造（Selection→Range 直接拷贝会裁掉方向两元，tidy slicing）。
        const core::Selection sel = editor->getSelection();
        core::Range range(sel.startLineNumber, sel.startColumn, sel.endLineNumber, sel.endColumn);
        if (range.isEmpty())
        {
            range = core::Range(range.startLineNumber, 1, range.startLineNumber,
                                static_cast<int>(editor->send(SCI_LINELENGTH, range.startLineNumber - 1)) + 1);
        }
        return QVariant(executeFormatRangeProvider(editor, range));
    }
};

// 对位 formatActions.ts :30 FormatOnType（'editor.contrib.autoFormat'，
// BeforeFirstInteraction）。
class FormatOnType final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.autoFormat"; // 对位 :33 逐字

    explicit FormatOnType(ScintillaEditorWidget *editor, QObject *parent = nullptr) : QObject(parent), m_editor(editor)
    {
        // 对位 :89-99 onDidType 挂点：字符命中 provider.autoFormatTriggerCharacters →
        // _trigger（多选区/非空选区早退面收敛为 charAdded 单点承载）。
        connect(editor, &ScintillaEditBase::charAdded, this, [this](int ch) { trigger(QString(QChar(ch))); });
    }

    void dispose() override { m_editor = nullptr; }

    static FormatOnType *get(ScintillaEditorWidget *editor)
    {
        return static_cast<FormatOnType *>(editor->getContribution(QString::fromUtf8(ID)));
    }

private:
    void trigger(const QString &ch)
    {
        // 对位 _trigger（:101-110）：非空选区早退（多选区面载体收敛单选区）。
        if (!m_editor || !m_editor->hasModel())
            return;
        if (m_editor->send(SCI_GETSELECTIONEMPTY) == 0)
            return;
        // 对位 :80-88 support.autoFormatTriggerCharacters 门：provider 无触发字符表
        // → 换行也走 autoIndent 基本承载（triggerOnTypeFormatting 内收敛）。
        triggerOnTypeFormatting(m_editor, ch.isEmpty() ? QLatin1Char('\n') : ch.at(0));
    }

    ScintillaEditorWidget *m_editor = nullptr;
};

struct FormatRegistrar
{
    FormatRegistrar()
    {
        static FormatDocumentAction formatDocument;
        static FormatSelectionAction formatSelection;
        registerEditorAction(&formatDocument);
        registerEditorAction(&formatSelection);
        // 对位 :118 registerEditorContribution(FormatOnType.ID, ... BeforeFirstInteraction)。
        registerEditorContribution(
            QStringLiteral("editor.contrib.autoFormat"),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * { return new FormatOnType(editor, editor); },
            EditorContributionInstantiation::BeforeFirstInteraction);
    }
};

const FormatRegistrar s_formatRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

// ---- FormattingConflicts（format.ts:86） ----

namespace {
// 选择器栈：基准 LinkedList，unshift（ newest first）；首个即最近注册。
std::vector<IFormattingEditProviderSelector> &formattingSelectors()
{
    static std::vector<IFormattingEditProviderSelector> selectors;
    return selectors;
}
} // namespace

std::unique_ptr<base::IDisposable> FormattingConflicts::setFormatterSelector(IFormattingEditProviderSelector selector)
{
    formattingSelectors().insert(formattingSelectors().begin(), std::move(selector));
    // 对位 :90-93：dispose 移除自身。以索引令牌承载（选择器无身份比较）。
    const size_t token = 0;
    return base::toDisposable([token] {
        if (!formattingSelectors().empty())
            formattingSelectors().erase(formattingSelectors().begin() + static_cast<ptrdiff_t>(token));
    });
}

QVariant FormattingConflicts::select(const std::vector<QVariant> &formatter, ITextModel *document, FormattingMode mode,
                                     FormattingKind kind)
{
    // 对位 :96-104：无 formatter 或无条件选择器 → undefined（invalid QVariant）。
    if (formatter.empty())
        return QVariant();
    if (!formattingSelectors().empty())
        return formattingSelectors().front()(formatter, document, mode, kind);
    return QVariant();
}

} // namespace nextpilot::plotscope::editor

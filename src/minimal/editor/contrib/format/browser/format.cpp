#include "editor/contrib/format/browser/format.h"

#include "editor/browser/editorBrowser.h"

#include "base/common/lifecycle.h"
#include "editor/common/core/editOperation.h"
#include "editor/common/languages/formatting.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

// TextEdit[] 应用（对位 formattingEdit.ts :38-66）：TextEdit(languages.Range 1 基) →
// core::ISingleEditOperation，整批经 ICodeEditor.executeEdits('format', edits) 一次落地（单撤销单元）。
bool applyEdits(editor::ICodeEditor *editor, const QList<TextEdit> &edits)
{
    if (edits.isEmpty())
        return false;
    QList<core::ISingleEditOperation> operations;
    operations.reserve(edits.size());
    for (const TextEdit &edit : edits)
    {
        const core::Range range(edit.range.startLineNumber, edit.range.startColumn, edit.range.endLineNumber,
                                edit.range.endColumn);
        operations.append(core::EditOperation::replace(range, edit.newText));
    }
    // 对位 formattingEdit.ts executeEdits('format', ...)：单个 undo 单元。
    return editor->executeEdits(QStringLiteral("format"), operations);
}

OutlineTarget targetOf(editor::ICodeEditor *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->getModel()->getValue().toUtf8();
    return target;
}

} // namespace

bool executeFormatDocumentProvider(editor::ICodeEditor *editor)
{
    // 对位 formattingEdit.ts :68-108：第一个可用 provider 的 edits 直接应用。
    const QList<DocumentFormattingEditProvider *> providers =
        DocumentFormattingEditProviderRegistry::instance().allFor(editor->languageId());
    if (providers.isEmpty())
        return false; // 基准 NoProviderError 路径（载体差异 2：静默）
    return applyEdits(editor, providers.first()->provideDocumentFormattingEdits(targetOf(editor)));
}

bool triggerOnTypeFormatting(editor::ICodeEditor *editor, QChar ch)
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
    // 前导空白继承：取上一行（line0 为 0 基新行，上一行为 1 基 line0）文本前缀扫描。
    // 对位基准 getLineContent(lineNumber)：清零 SCI_LINELENGTH / SCI_GETLINE。
    const QByteArray prev = editor->getModel()->getLineContent(line0).toUtf8();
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
    // 对位 executeEdits：行首插入缩进（1 基行列），单撤销单元。
    return editor->executeEdits(QStringLiteral("format"),
                                {core::EditOperation::insert(core::Position(line0 + 1, 1), indent)});
}

bool executeFormatRangeProvider(editor::ICodeEditor *editor, const core::Range &range)
{
    const QList<DocumentRangeFormattingEditProvider *> providers =
        DocumentRangeFormattingEditProviderRegistry::instance().allFor(editor->languageId());
    if (providers.isEmpty())
        return false;
    return applyEdits(editor, providers.first()->provideDocumentRangeFormattingEdits(targetOf(editor), range));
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        // 对位 :260-287：选区 → formatRange；minimumFormattingRange 裁剪语义（差异 3）：
        // 无选区 → 光标行整行。
        // 取字段构造（Selection→Range 直接拷贝会裁掉方向两元，tidy slicing）。
        const core::Selection sel = editor->getSelection();
        core::Range range(sel.startLineNumber, sel.startColumn, sel.endLineNumber, sel.endColumn);
        if (range.isEmpty())
        {
            // 整行范围列上限对位基准 getLineMaxColumn（清零 SCI_LINELENGTH）。
            range = core::Range(range.startLineNumber, 1, range.startLineNumber,
                                editor->getModel()->getLineMaxColumn(range.startLineNumber));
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

    explicit FormatOnType(editor::ICodeEditor *editor, QObject *parent = nullptr) : QObject(parent), m_editor(editor)
    {
        // 对位 :89-99 onDidType 挂点：字符命中 provider.autoFormatTriggerCharacters →
        // _trigger（多选区/非空选区早退面收敛为 charAdded 单点承载）。
        m_disposables.add(editor->onDidType([this](const QString &ch) { trigger(ch); }));
    }

    void dispose() override
    {
        m_disposables.dispose();
        m_editor = nullptr;
    }

    static FormatOnType *get(editor::ICodeEditor *editor)
    {
        return static_cast<FormatOnType *>(editor->getContribution(QString::fromUtf8(ID)));
    }

private:
    void trigger(const QString &ch)
    {
        // 对位 _trigger（:101-110）：非空选区早退（多选区面载体收敛单选区）。
        if (!m_editor || !m_editor->hasModel())
            return;
        // 非空选区早退对位基准 getSelection().isEmpty()（清零 SCI_GETSELECTIONEMPTY）。
        if (!m_editor->getSelection().isEmpty())
            return;
        // 对位 :80-88 support.autoFormatTriggerCharacters 门：provider 无触发字符表
        // → 换行也走 autoIndent 基本承载（triggerOnTypeFormatting 内收敛）。
        triggerOnTypeFormatting(m_editor, ch.isEmpty() ? QLatin1Char('\n') : ch.at(0));
    }

    editor::ICodeEditor *m_editor = nullptr;
    base::DisposableStore m_disposables; // 订阅契约事件的生命周期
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
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new FormatOnType(editor, editor->getDomNode());
            },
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

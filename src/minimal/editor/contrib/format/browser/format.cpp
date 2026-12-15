#include "editor/contrib/format/browser/format.h"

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

struct FormatRegistrar
{
    FormatRegistrar()
    {
        static FormatDocumentAction formatDocument;
        static FormatSelectionAction formatSelection;
        registerEditorAction(&formatDocument);
        registerEditorAction(&formatSelection);
    }
};

const FormatRegistrar s_formatRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

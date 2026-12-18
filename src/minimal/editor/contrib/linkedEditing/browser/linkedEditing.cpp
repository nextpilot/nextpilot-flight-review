#include "editor/contrib/linkedEditing/browser/linkedEditing.h"

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/editOperation.h"
#include <QRegularExpression>

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

OutlineTarget targetOf(editor::ICodeEditor *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
    return target;
}

} // namespace

LinkedEditingContribution::LinkedEditingContribution(editor::ICodeEditor *editor) : m_editor(editor) {}

void LinkedEditingContribution::dispose()
{
    // 对位 :393 dispose：清区间、置空宿主引用（幂等）。
    clearRanges();
    m_editor = nullptr;
}

LinkedEditingContribution *LinkedEditingContribution::get(editor::ICodeEditor *editor)
{
    // 对位 :71 static get。
    return static_cast<LinkedEditingContribution *>(editor->getContribution(QString::fromUtf8(ID)));
}

bool LinkedEditingContribution::updateRanges(bool)
{
    // 对位 :300-360 updateRanges：位置处取 provider 区间（首个非空结果，基准 first
    // orderedByScore 语义）→ 建 reference 区间表；无结果 → clearRanges。
    if (!m_editor || !m_editor->hasModel())
    {
        clearRanges();
        return false;
    }
    const int line1 = m_editor->currentLine();
    const int column1 = m_editor->currentColumn();
    const QList<LinkedEditingRangeProvider *> providers =
        linkedEditingRangeProviderRegistry().orderedFor(m_editor->languageId());
    for (LinkedEditingRangeProvider *provider : providers)
    {
        const LinkedEditingRanges result = provider->provideLinkedEditingRanges(targetOf(m_editor), line1, column1);
        if (!result.ranges.isEmpty())
        {
            m_ranges.clear();
            m_wordPattern = result.wordPattern;
            for (const core::IRange &r : result.ranges)
            {
                // 1 基行列 → 字节偏移走 model.getOffsetAt（对位基准 getOffsetAt）。
                const int start = m_editor->getModel()->getOffsetAt(core::Position(r.startLineNumber, r.startColumn));
                const int end = m_editor->getModel()->getOffsetAt(core::Position(r.endLineNumber, r.endColumn));
                m_ranges.append({start, end});
            }
            m_visible = true; // 对位 :130 _visibleContextKey.set(true)
            return true;
        }
    }
    clearRanges();
    return false;
}

void LinkedEditingContribution::clearRanges()
{
    // 对位 :420-430 clearRanges：清装饰 + 记账复位。
    m_ranges.clear();
    m_visible = false;
}

void LinkedEditingContribution::syncRanges()
{
    // 对位 :470 _doSyncRanges：reference（index 0）当前文本 = 打字后词形；把其余区间
    // 替换为同一文本并按长度差平移。无 reference 或区间含非法位置 → clearRanges（基准
    // "Invalid syncRanges state" 路径 :490-520）。
    if (m_ranges.size() < 2)
        return;
    const int refStart = m_ranges.first().first;
    const int refEnd = m_ranges.first().second;
    if (refStart < 0 || refEnd < refStart)
    {
        clearRanges();
        return;
    }
    const QByteArray word = m_editor->getModel()->getValue().toUtf8().mid(refStart, (refEnd) - (refStart));
    // 词形校验（对位基准 word pattern 检查 :512-540：打字后非词则 clearRanges）。
    const QString wordStr = QString::fromUtf8(word);
    const QString pattern = m_wordPattern.isEmpty() ? QStringLiteral("[_a-zA-Z]\\w*") : m_wordPattern;
    const QRegularExpression re(pattern);
    if (!re.isValid() || re.match(wordStr).capturedLength() != wordStr.size())
    {
        clearRanges();
        return;
    }
    // 对位基准 linkedEditing.ts:244-247：popUndoStop + executeEdits('linkedEditing', edits)
    // 一次性提交所有联动区间。契约 executeEdits 内部已含撤销点（widget :1266），
    // 清零 SCI_BEGIN/ENDUNDOACTION + GETTEXTLENGTH×2 的字节位 delta 追赶。
    // 载体差异：本仓 m_ranges 为字节偏移，经契约 getPositionAt 换成行列 Range 承载 edit。
    auto *model = m_editor->getModel();
    QList<core::ISingleEditOperation> edits;
    QList<QPair<int, int>> updated;
    for (int i = 1; i < m_ranges.size(); ++i)
    {
        const int start = m_ranges.at(i).first;
        const int end = m_ranges.at(i).second;
        if (start < 0 || end < start)
            continue;
        const core::Position startPos = model->getPositionAt(start);
        const core::Position endPos = model->getPositionAt(end);
        edits.append(core::EditOperation::replace(
            core::Range(startPos.lineNumber, startPos.column, endPos.lineNumber, endPos.column), wordStr));
        updated.append({start, start + static_cast<int>(word.size())});
    }
    if (!edits.isEmpty())
        m_editor->executeEdits(QStringLiteral("linkedEditing"), edits);
    m_ranges = QList<QPair<int, int>>{{refStart, refStart + static_cast<int>(word.size())}} + updated;
}

namespace {

// 对位 linkedEditing.ts :400-411 LinkedEditingAction（'editor.action.linkedEditing'，
// "Start Linked Editing"）。
class LinkedEditingAction final : public EditorAction
{
public:
    LinkedEditingAction()
        : EditorAction({QStringLiteral("editor.action.linkedEditing"), QStringLiteral("Start Linked Editing")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        // 对位 :425-429 run：controller.updateRanges(true)。
        LinkedEditingContribution *controller = LinkedEditingContribution::get(editor);
        if (!controller)
            return QVariant();
        return controller->updateRanges(true);
    }
};

// 对位 :411-418 cancelLinkedEditingInput EditorCommand（ESC 清区间）。
class CancelLinkedEditingInputCommand final : public EditorCommand
{
public:
    CancelLinkedEditingInputCommand()
        : EditorCommand(ICommandOptions{QStringLiteral("cancelLinkedEditingInput"), std::function<bool()>(),
                                        QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                              const QVariantMap &) override
    {
        LinkedEditingContribution *controller = LinkedEditingContribution::get(editor);
        if (controller)
            controller->clearRanges();
        return QVariant();
    }
};

struct LinkedEditingRegistrar
{
    LinkedEditingRegistrar()
    {
        static LinkedEditingAction action;
        registerEditorAction(&action);
        registerEditorCommand(new CancelLinkedEditingInputCommand());
        // 对位 :568 registerEditorContribution(LinkedEditingContribution.ID, ..., AfterFirstRender)。
        registerEditorContribution(
            QString::fromUtf8(LinkedEditingContribution::ID),
            [](editor::ICodeEditor *editor) -> IEditorContribution * { return new LinkedEditingContribution(editor); },
            EditorContributionInstantiation::AfterFirstRender);
    }
};

const LinkedEditingRegistrar s_linkedEditingRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

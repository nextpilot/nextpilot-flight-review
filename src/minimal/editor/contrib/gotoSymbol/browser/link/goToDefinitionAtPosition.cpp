#include "editor/contrib/gotoSymbol/browser/link/goToDefinitionAtPosition.h"

#include "editor/browser/editorBrowser.h"
#include "editor/browser/editorExtensions.h"
#include "editor/contrib/gotoSymbol/browser/goToSymbol.h"
#include "editor/contrib/gotoSymbol/browser/link/clickLinkGesture.h"

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

namespace {

// 对位基准定义命中装饰：className 语义装饰经 deltaDecorations 投递，承载层翻译成高亮。
// byte 偏移区间 → 1 基 Range（对位 model.getPositionAt）。
core::Range byteRangeToRange(editor::ICodeEditor *editor, int start, int end)
{
    const auto model = editor->getModel();
    const core::Position from = model->getPositionAt(start);
    const core::Position to = model->getPositionAt(end);
    return core::Range(from.lineNumber, from.column, to.lineNumber, to.column);
}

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

} // namespace

GotoDefinitionAtPositionEditorContribution::GotoDefinitionAtPositionEditorContribution(editor::ICodeEditor *editor,
                                                                                       QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 对位 :52-87 构造：ClickLinkGesture + 三事件订阅（载体差异 1：Qt signal 链）。
    auto *gesture = new ClickLinkGesture(editor, this);
    connect(gesture, &ClickLinkGesture::onMouseMoveOrRelevantKeyDown, this, [this](const ClickLinkMouseEvent &e) {
        if (e.position >= 0)
            startFindDefinitionFromMouse(e.position);
        else
        {
            removeLinkDecorations();
            m_currentWordAtPositionStart = -1;
            m_currentWordAtPositionEnd = -1;
        }
    });
    connect(gesture, &ClickLinkGesture::onExecute, this, [this](const ClickLinkMouseEvent &e) {
        if (e.position >= 0)
            gotoDefinition(e.position, e.hasSideBySideModifier);
        removeLinkDecorations();
    });
    connect(gesture, &ClickLinkGesture::onCancel, this, [this]() {
        removeLinkDecorations();
        m_currentWordAtPositionStart = -1;
        m_currentWordAtPositionEnd = -1;
    });
}

GotoDefinitionAtPositionEditorContribution::~GotoDefinitionAtPositionEditorContribution() = default;

GotoDefinitionAtPositionEditorContribution *GotoDefinitionAtPositionEditorContribution::get(editor::ICodeEditor *editor)
{
    // 对位 :89-93 static get：editor.getContribution<ID> 类型化包装（同 cursorUndo 先例）。
    return static_cast<GotoDefinitionAtPositionEditorContribution *>(editor->getContribution(QString::fromUtf8(ID)));
}

void GotoDefinitionAtPositionEditorContribution::startFindDefinitionFromMouse(int position)
{
    // 对位 :82-88 / :95-147 startFindDefinitionFromMouse：光标 → 行列 → findDefinition。
    if (!m_editor || !m_editor->hasModel())
        return;
    // 字节位经契约 getPositionAt 换 1 基行列（清零 SCI_LINEFROMPOSITION / SCI_GETCOLUMN）。
    const core::Position hit = m_editor->getModel()->getPositionAt(position);
    findDefinition(hit.lineNumber, hit.column);
}

void GotoDefinitionAtPositionEditorContribution::startFindDefinitionFromCursor(int line1, int column1)
{
    // 对位 :82-88（键盘路径）。
    findDefinition(line1, column1);
}

bool GotoDefinitionAtPositionEditorContribution::findDefinition(int line1, int column1)
{
    // 对位 :149-230 findDefinitionFromMouse：定义命中 → 词形装饰。
    // 词形记账漂移即先清理（基准 :160-166 同词记账面）。
    // 1 基行列 → 字节位走契约 getOffsetAt，词边界经 getWordAtPosition（承载层 SCI 分词）。
    const int pos = m_editor->getModel()->getOffsetAt(core::Position(line1, column1));
    const QPair<int, int> wordBytes = wordBytesAt(m_editor->getModel(), pos);
    const int wordStart = wordBytes.first;
    const int wordEnd = wordBytes.second;
    if (wordStart == m_currentWordAtPositionStart && wordEnd == m_currentWordAtPositionEnd && m_hasDecorations)
        return true; // 同词已装饰

    removeLinkDecorations();
    m_currentWordAtPositionStart = static_cast<int>(wordStart);
    m_currentWordAtPositionEnd = static_cast<int>(wordEnd);

    const QList<LocationLink> links = getDefinitionsAtPosition(m_editor, line1, column1, /*recursive*/ false);
    if (links.isEmpty())
        return false; // 对位 :172 无定义 → 不装饰

    // 对位 :195-215 装饰面（基准 decorations collection → deltaDecorations + className）。
    editor::IModelDeltaDecoration decoration;
    decoration.range = byteRangeToRange(m_editor, static_cast<int>(wordStart), static_cast<int>(wordEnd));
    decoration.options.className = QStringLiteral("definitionLink");
    m_decorationIds = m_editor->deltaDecorations(m_decorationIds, {decoration});
    m_decoratedStart = static_cast<int>(wordStart);
    m_decoratedEnd = static_cast<int>(wordEnd);
    m_hasDecorations = true;
    return true;
}

void GotoDefinitionAtPositionEditorContribution::removeLinkDecorations()
{
    // 对位 removeLinkDecorations（:230-240）：deltaDecorations 撤回全部装饰（幂等）。
    if (!m_editor)
        return;
    if (!m_decorationIds.isEmpty())
        m_editor->deltaDecorations(m_decorationIds, {});
    m_decorationIds.clear();

    m_hasDecorations = false;
    m_decoratedStart = -1;
    m_decoratedEnd = -1;
}

void GotoDefinitionAtPositionEditorContribution::gotoDefinition(int position, bool openToSide)
{
    Q_UNUSED(openToSide); // 载体差异 2：openToSide 同语义（单编辑器）
    if (!m_editor || !m_editor->hasModel())
        return;
    // 位置换算走契约 getPositionAt（清零 SCI_LINEFROMPOSITION / SCI_GETCOLUMN）。
    const core::Position hit = m_editor->getModel()->getPositionAt(position);
    const QList<LocationLink> links =
        getDefinitionsAtPosition(m_editor, hit.lineNumber, hit.column, /*recursive*/ false);
    if (links.isEmpty())
        return;
    // 对位基准 openDefinitionAtPosition 面：单编辑器跳目标 range 起（同 goToCommands 口径）。
    const LocationLink &link = links.first();
    const core::IRange &target = link.hasTargetSelectionRange && link.targetSelectionRange.startLineNumber != 0
                                     ? link.targetSelectionRange
                                     : link.range;
    // 置位走契约 setPosition（清零 SCI_GOTOPOS），setFocus 保留。
    m_editor->setPosition(core::Position(target.startLineNumber, target.startColumn));
    m_editor->focus();
}

void GotoDefinitionAtPositionEditorContribution::dispose()
{
    // 对位 DisposableStore.dispose：装饰清理 + 断链。
    removeLinkDecorations();
    m_editor = nullptr;
}

namespace {

// 对位 :323 registerEditorContribution(BeforeFirstInteraction)。
struct GotoDefinitionAtPositionRegistrar
{
    GotoDefinitionAtPositionRegistrar()
    {
        registerEditorContribution(
            QStringLiteral("editor.contrib.gotodefinitionatposition"),
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new GotoDefinitionAtPositionEditorContribution(editor, editor->getDomNode());
            },
            EditorContributionInstantiation::BeforeFirstInteraction);
    }
};

const GotoDefinitionAtPositionRegistrar
    s_gotoDefinitionAtPositionRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

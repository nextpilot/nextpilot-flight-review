#include "editor/contrib/gotoSymbol/browser/link/goToDefinitionAtPosition.h"

#include "editor/browser/editorExtensions.h"
#include "editor/contrib/gotoSymbol/browser/goToSymbol.h"
#include "editor/contrib/gotoSymbol/browser/link/clickLinkGesture.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

namespace {

// 定义悬停装饰 indicator 槽位（本仓 indicator 分配：8 = 定义悬停专用槽，登记）。
constexpr int kDefinitionIndicator = 8;

void clearIndicator(ScintillaEditorWidget *editor, int start, int end)
{
    editor->send(SCI_SETINDICATORCURRENT, kDefinitionIndicator);
    editor->send(SCI_INDICATORCLEARRANGE, start, end - start);
}

void fillIndicator(ScintillaEditorWidget *editor, int start, int end)
{
    editor->send(SCI_SETINDICATORCURRENT, kDefinitionIndicator);
    editor->send(SCI_INDICSETSTYLE, kDefinitionIndicator, INDIC_PLAIN); // 对位基准下划线面
    editor->send(SCI_INDICSETFORE, kDefinitionIndicator, 0x4444AA);
    editor->send(SCI_INDICATORFILLRANGE, start, end - start);
}

} // namespace

GotoDefinitionAtPositionEditorContribution::GotoDefinitionAtPositionEditorContribution(
    ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent)
    , m_editor(editor)
{
    // 对位 :52-87 构造：ClickLinkGesture + 三事件订阅（载体差异 1：Qt signal 链）。
    auto *gesture = new ClickLinkGesture(editor, this);
    connect(gesture, &ClickLinkGesture::onMouseMoveOrRelevantKeyDown, this,
            [this](const ClickLinkMouseEvent &e) {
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

GotoDefinitionAtPositionEditorContribution *
GotoDefinitionAtPositionEditorContribution::get(ScintillaEditorWidget *editor)
{
    // 对位 :89-93 static get：editor.getContribution<ID> 类型化包装（同 cursorUndo 先例）。
    return static_cast<GotoDefinitionAtPositionEditorContribution *>(
        editor->getContribution(QString::fromUtf8(ID)));
}

void GotoDefinitionAtPositionEditorContribution::startFindDefinitionFromMouse(int position)
{
    // 对位 :82-88 / :95-147 startFindDefinitionFromMouse：光标 → 行列 → findDefinition。
    if (!m_editor || !m_editor->hasModel())
        return;
    const int line1 = static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, position)) + 1;
    const int column1 = static_cast<int>(m_editor->send(SCI_GETCOLUMN, position)) + 1;
    findDefinition(line1, column1);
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
    const long pos = m_editor->positionFromLineColumn(line1 - 1, column1 - 1);
    const long wordStart = m_editor->send(SCI_WORDSTARTPOSITION, pos, 1);
    const long wordEnd = m_editor->send(SCI_WORDENDPOSITION, pos, 1);
    if (wordStart == m_currentWordAtPositionStart && wordEnd == m_currentWordAtPositionEnd
        && m_hasDecorations)
        return true; // 同词已装饰

    removeLinkDecorations();
    m_currentWordAtPositionStart = static_cast<int>(wordStart);
    m_currentWordAtPositionEnd = static_cast<int>(wordEnd);

    const QList<LocationLink> links =
        getDefinitionsAtPosition(m_editor, line1, column1, /*recursive*/ false);
    if (links.isEmpty())
        return false; // 对位 :172 无定义 → 不装饰

    // 对位 :195-215 装饰面（基准 decorations collection → SCI indicator 承载）。
    fillIndicator(m_editor, static_cast<int>(wordStart), static_cast<int>(wordEnd));
    m_decoratedStart = static_cast<int>(wordStart);
    m_decoratedEnd = static_cast<int>(wordEnd);
    m_hasDecorations = true;
    return true;
}

void GotoDefinitionAtPositionEditorContribution::removeLinkDecorations()
{
    // 对位 removeLinkDecorations（:230-240）。dispose 幂等（宿主已置空即静默返回）。
    if (!m_editor)
        return;
    if (m_hasDecorations && m_decoratedStart >= 0 && m_decoratedEnd >= 0)
        clearIndicator(m_editor, m_decoratedStart, m_decoratedEnd);
    // 词形 indicator 一并清理（记账区间承载）。
    if (m_currentWordAtPositionStart >= 0 && m_currentWordAtPositionEnd > m_currentWordAtPositionStart)
        clearIndicator(m_editor, m_currentWordAtPositionStart, m_currentWordAtPositionEnd);

    m_hasDecorations = false;
    m_decoratedStart = -1;
    m_decoratedEnd = -1;
}

void GotoDefinitionAtPositionEditorContribution::gotoDefinition(int position, bool openToSide)
{
    Q_UNUSED(openToSide); // 载体差异 2：openToSide 同语义（单编辑器）
    if (!m_editor)
        return;
    const int line1 = static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, position)) + 1;
    const int column1 = static_cast<int>(m_editor->send(SCI_GETCOLUMN, position)) + 1;
    const QList<LocationLink> links =
        getDefinitionsAtPosition(m_editor, line1, column1, /*recursive*/ false);
    if (links.isEmpty())
        return;
    // 对位基准 openDefinitionAtPosition 面：单编辑器跳目标 range 起（同 goToCommands 口径）。
    const LocationLink &link = links.first();
    const Range &target = link.hasTargetSelectionRange && link.targetSelectionRange.startLineNumber != 0
                              ? link.targetSelectionRange
                              : link.range;
    const long targetPos =
        m_editor->positionFromLineColumn(target.startLineNumber - 1, target.startColumn - 1);
    m_editor->send(SCI_GOTOPOS, targetPos);
    m_editor->setFocus();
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
            [](ScintillaEditorWidget *editor) -> IEditorContribution * {
                return new GotoDefinitionAtPositionEditorContribution(editor, editor);
            },
            EditorContributionInstantiation::BeforeFirstInteraction);
    }
};

const GotoDefinitionAtPositionRegistrar s_gotoDefinitionAtPositionRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

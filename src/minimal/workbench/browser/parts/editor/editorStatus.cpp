#include "parts/editor/editorStatus.h"

#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "workbench/services/editor/common/codeEditor.h"
#include "editor/browser/services/contribution.h"
#include "platform/instantiation/common/instantiation.h"

#include <memory>

#include <QByteArray>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

namespace {

// 名称/命令/tooltip 逐字照基准 1.148.0 editorStatus.ts。
// 用 QLatin1String（QStringLiteral 只收字面量，不收 char* 变量）。
const QLatin1String kSelName("Editor Selection");
const QLatin1String kIndentName("Editor Indentation");
const QLatin1String kEncName("Editor Encoding");
const QLatin1String kEolName("Editor End of Line");
const QLatin1String kModeName("Editor Language");
const QLatin1String kInfoName("File Information");

const QLatin1String kCmdGotoLine("workbench.action.gotoLine");
const QLatin1String kCmdIndent("changeEditorIndentation");
const QLatin1String kCmdEncoding("workbench.action.editor.changeEncoding");
const QLatin1String kCmdEol("workbench.action.editor.changeEOL");
const QLatin1String kCmdMode("workbench.action.editor.changeLanguageMode");

workbench::IStatusbarEntry makeEntry(const QString &name, const QString &text, const QString &tooltip,
                                     const QString &command)
{
    workbench::IStatusbarEntry e;
    e.name = name;
    e.text = text;
    e.ariaLabel = text;
    e.tooltip = tooltip;
    e.command = command;
    return e;
}

// 对位基准 editorStatus.ts:663 的 nlsSingleSelection "Ln {0}, Col {1}"：行列皆取活动编辑器真实位置，
// 不写死列号。列号语义为 ICodeEditor.getPosition().column（Scintilla 侧已按 tab 宽度折算）。
QString selectionLabel(int line, int column) { return QStringLiteral("Ln %1, Col %2").arg(line).arg(column); }

} // namespace

EditorStatusContribution::EditorStatusContribution(const instantiation::ServicesAccessor &accessor)
    : m_statusbar(accessor.get(Extensions::StatusbarSpecs)),
      m_editorService(accessor.get(Extensions::CodeEditorService))
{
    if (!m_statusbar)
        return;

    // 6 个常驻 RIGHT 项，priority 按基准 ×10（浮点 100.5..100 → int 1005..1000）。
    // 构造即 addEntry（基准 addEntry 即登记显示），保证状态栏不再空白。
    m_selection = m_statusbar->addEntry(
        makeEntry(kSelName, selectionLabel(1, 1), QStringLiteral("Go to Line/Column"), kCmdGotoLine),
        QStringLiteral("status.editor.selection"), StatusbarAlignment::RIGHT, 1005);
    m_indentation = m_statusbar->addEntry(
        makeEntry(kIndentName, QStringLiteral("Spaces: 4"), QStringLiteral("Select Indentation"), kCmdIndent),
        QStringLiteral("status.editor.indentation"), StatusbarAlignment::RIGHT, 1004);
    m_encoding = m_statusbar->addEntry(
        makeEntry(kEncName, QStringLiteral("UTF-8"), QStringLiteral("Select Encoding"), kCmdEncoding),
        QStringLiteral("status.editor.encoding"), StatusbarAlignment::RIGHT, 1003);
    m_eol = m_statusbar->addEntry(
        makeEntry(kEolName, QStringLiteral("LF"), QStringLiteral("Select End of Line Sequence"), kCmdEol),
        QStringLiteral("status.editor.eol"), StatusbarAlignment::RIGHT, 1002);
    m_mode = m_statusbar->addEntry(
        makeEntry(kModeName, QStringLiteral("Plain Text"), QStringLiteral("Select Language Mode"), kCmdMode),
        QStringLiteral("status.editor.mode"), StatusbarAlignment::RIGHT, 1001);
    m_info = m_statusbar->addEntry(makeEntry(kInfoName, QString(), QStringLiteral("File Information"), QString()),
                                   QStringLiteral("status.editor.info"), StatusbarAlignment::RIGHT, 1000);

    // 用活动编辑器真实数据刷新一次（构造期通常尚无编辑器，保留上面的兜底文案）。
    if (m_editorService)
    {
        if (ICodeEditor *editor = m_editorService->getActiveCodeEditor())
        {
            if (editor->hasModel())
            {
                const QByteArray value = editor->modelValue();
                const int lines = value.isEmpty() ? 1 : value.count('\n') + 1;
                if (m_selection)
                    m_selection->setText(selectionLabel(editor->currentLine(), editor->currentColumn()));
                if (m_info)
                    m_info->setText(QStringLiteral("%1 lines, %2 characters").arg(lines).arg(value.size()));
            }
        }
    }
}

EditorStatusContribution::~EditorStatusContribution() { dispose(); }

void EditorStatusContribution::dispose()
{
    // 逆序释放：句柄 dispose 幂等（StatusBarItem::dispose）。
    auto safeDispose = [](::nextpilot::plotscope::statusbar::StatusBarItem *item) {
        if (item)
            item->dispose();
    };
    safeDispose(m_info);
    safeDispose(m_mode);
    safeDispose(m_eol);
    safeDispose(m_encoding);
    safeDispose(m_indentation);
    safeDispose(m_selection);
    m_info = m_mode = m_eol = m_encoding = m_indentation = m_selection = nullptr;
}

// 进程级注册（对位基准 registerWorkbenchContribution2(EditorStatusContribution.ID,
// EditorStatusContribution, WorkbenchPhase.BlockRestore)，见 editor.contribution.ts）。
namespace {
struct EditorStatusRegistration
{
    EditorStatusRegistration() noexcept
    {
        registerWorkbenchContribution2(
            QStringLiteral("workbench.contrib.editorStatus"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<EditorStatusContribution>(a).release();
            },
            WorkbenchPhase::BlockRestore);
    }
};
[[maybe_unused]] const EditorStatusRegistration g_editorStatusRegistration;
} // namespace

} // namespace nextpilot::plotscope::workbench

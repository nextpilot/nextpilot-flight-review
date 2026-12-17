#include "editor/contrib/gotoError/browser/gotoError.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

#include <QHash>

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

// ---- gotoError.ts:28 MarkerController ----

MarkerController *MarkerController::get(ScintillaEditorWidget *editor)
{
    static QHash<ScintillaEditorWidget *, MarkerController *> registry;
    if (!editor)
        return nullptr;
    auto it = registry.find(editor);
    if (it != registry.end())
        return it.value();
    auto *controller = new MarkerController(editor);
    registry.insert(editor, controller);
    return controller;
}

MarkerController::MarkerController(ScintillaEditorWidget *editor) : m_editor(editor) {}

void MarkerController::navigate(bool next, bool multiFile)
{
    // 对位 :navigate：MarkerNavigationService.move → revealLine（单文档，inFiles 同语义）。
    Q_UNUSED(multiFile);
    if (!m_editor)
        return;
    int line1 = 0;
    if (MarkerNavigationService::instance().move(next, m_editor->getSelection().startLineNumber, line1))
        m_editor->revealLine(line1);
}

// ---- gotoError.ts:175 MarkerNavigationAction + 四个子类 ----

MarkerNavigationAction::MarkerNavigationAction(bool next, bool multiFile, const IActionOptions &opts)
    : EditorAction(opts), m_next(next), m_multiFile(multiFile)
{
}

QVariant MarkerNavigationAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                     const QVariantMap &)
{
    if (editor && editor->hasModel())
        MarkerController::get(editor)->navigate(m_next, m_multiFile);
    return QVariant();
}

NextMarkerAction::NextMarkerAction()
    : MarkerNavigationAction(
          true, false,
          {QStringLiteral("editor.action.marker.next"), QStringLiteral("Go to Next Problem (Error, Warning, Info)")})
{
}

PrevMarkerAction::PrevMarkerAction()
    : MarkerNavigationAction(false, false,
                             {QStringLiteral("editor.action.marker.prev"),
                              QStringLiteral("Go to Previous Problem (Error, Warning, Info)")})
{
}

NextMarkerInFilesAction::NextMarkerInFilesAction()
    : MarkerNavigationAction(true, true,
                             {QStringLiteral("editor.action.marker.nextInFiles"),
                              QStringLiteral("Go to Next Problem in Files (Error, Warning, Info)")})
{
}

PrevMarkerInFilesAction::PrevMarkerInFilesAction()
    : MarkerNavigationAction(false, true,
                             {QStringLiteral("editor.action.marker.prevInFiles"),
                              QStringLiteral("Go to Previous Problem in Files (Error, Warning, Info)")})
{
}

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 MarkerSeverity 权重（gotoErrorWidget.ts :100-120 附近 severityWeight）：
// Error 5 > Warning 4 > Info 2 > Hint 1（platform/markers 同值域）。
int severityWeight(int severity) { return severity; }

} // namespace

MarkerNavigationService &MarkerNavigationService::instance()
{
    static MarkerNavigationService service;
    return service;
}

void MarkerNavigationService::setMarkers(const QList<QPair<int, int>> &lineSeverityList)
{
    // 对位 :60-90 setMarkers：severity 降序 + 行号升序排序（基准 :100 系比较器）。
    m_markers = lineSeverityList;
    std::sort(m_markers.begin(), m_markers.end(), [](const QPair<int, int> &a, const QPair<int, int> &b) {
        if (a.second != b.second)
            return severityWeight(a.second) > severityWeight(b.second);
        return a.first < b.first;
    });
    m_index = -1;
}

bool MarkerNavigationService::move(bool next, int currentLine1, int &outLine1)
{
    if (m_markers.isEmpty())
        return false;
    // 对位基准 move：从当前行出发取下一/上一条（循环）。本仓按有序表线性查找最近邻。
    int best = -1;
    if (next)
    {
        for (int i = 0; i < m_markers.size(); ++i)
        {
            if (m_markers.at(i).first > currentLine1 && (best < 0 || m_markers.at(i).first < m_markers.at(best).first))
                best = i;
        }
        if (best < 0)
            best = 0; // 循环回首条
    }
    else
    {
        for (int i = 0; i < m_markers.size(); ++i)
        {
            if (m_markers.at(i).first < currentLine1 && (best < 0 || m_markers.at(i).first > m_markers.at(best).first))
                best = i;
        }
        if (best < 0)
            best = m_markers.size() - 1;
    }
    m_index = best;
    outLine1 = m_markers.at(best).first;
    return true;
}

namespace {

struct GotoErrorRegistrar
{
    GotoErrorRegistrar()
    {
        static NextMarkerAction nextMarker;
        static PrevMarkerAction prevMarker;
        static NextMarkerInFilesAction nextInFiles;
        static PrevMarkerInFilesAction prevInFiles;
        registerEditorAction(&nextMarker);
        registerEditorAction(&prevMarker);
        registerEditorAction(&nextInFiles); // 单文档同语义（差异 2）
        registerEditorAction(&prevInFiles);
    }
};

const GotoErrorRegistrar s_gotoErrorRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

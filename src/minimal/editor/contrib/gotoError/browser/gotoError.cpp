#include "editor/contrib/gotoError/browser/gotoError.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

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

// MarkerNavigationAction（gotoError.ts:175）：next/prev × 文件内（本仓单文档，差异 2）。
class MarkerNavigationAction final : public EditorAction
{
public:
    MarkerNavigationAction(bool next, bool inFiles) : EditorAction({idFor(next, inFiles), labelFor(next)}), m_next(next)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :202-238：MarkerNavigationService.move → revealLine。
        int line1 = 0;
        if (!MarkerNavigationService::instance().move(m_next, editor->getSelection().startLineNumber, line1))
            return QVariant();
        editor->revealLine(line1);
        return QVariant();
    }

private:
    static QString idFor(bool next, bool inFiles)
    {
        if (next)
            return inFiles ? QStringLiteral("editor.action.marker.nextInFiles")
                           : QStringLiteral("editor.action.marker.next");
        return inFiles ? QStringLiteral("editor.action.marker.prevInFiles")
                       : QStringLiteral("editor.action.marker.prev");
    }
    static QString labelFor(bool next)
    {
        return next ? QStringLiteral("Go to Next Problem (Error, Warning, Info)")
                    : QStringLiteral("Go to Previous Problem (Error, Warning, Info)");
    }
    bool m_next;
};

struct GotoErrorRegistrar
{
    GotoErrorRegistrar()
    {
        static MarkerNavigationAction nextMarker(true, false);
        static MarkerNavigationAction prevMarker(false, false);
        static MarkerNavigationAction nextInFiles(true, true);
        static MarkerNavigationAction prevInFiles(false, true);
        registerEditorAction(&nextMarker);
        registerEditorAction(&prevMarker);
        registerEditorAction(&nextInFiles); // 单文档同语义（差异 2）
        registerEditorAction(&prevInFiles);
    }
};

const GotoErrorRegistrar s_gotoErrorRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

#include "editor/contrib/gotoSymbol/browser/referencesModel.h"

namespace nextpilot::plotscope::editor {

ReferencesModel::ReferencesModel(const QList<LocationLink> &links, const QString &title) : m_title(title)
{
    // 对位 referencesModel.ts :80-110：排序（按 uri，同 uri 按 range 升序——基准 :90
    // "sort by uri"）→ 分组 + 全表平铺（index 连续）。
    QList<LocationLink> sorted = links;
    std::sort(sorted.begin(), sorted.end(), [](const LocationLink &a, const LocationLink &b) {
        if (a.uri != b.uri)
            return a.uri < b.uri;
        if (a.range.startLineNumber != b.range.startLineNumber)
            return a.range.startLineNumber < b.range.startLineNumber;
        return a.range.startColumn < b.range.startColumn;
    });
    int index = 0;
    for (const LocationLink &link : sorted)
    {
        if (m_groups.isEmpty() || m_groups.last().uri != link.uri)
        {
            FileReferences group;
            group.uri = link.uri;
            m_groups.append(group);
        }
        OneReference ref;
        ref.uri = link.uri;
        // 对位基准 OneReference.range 取 targetSelectionRange（未设置时回退 targetRange）。
        ref.range = link.hasTargetSelectionRange ? link.targetSelectionRange : link.range;
        ref.index = index++;
        m_groups.last().references.append(ref);
        m_references.append(ref);
    }
}

bool ReferencesModel::nearestReference(const QString &uri, int line1, int column1, OneReference &out) const
{
    // 对位 :110-130 nearestReference：同 uri 引用中与给定位置最近者（行距优先，列距次之）。
    bool found = false;
    long best = -1;
    for (const OneReference &ref : m_references)
    {
        if (ref.uri != uri)
            continue;
        const long lineDelta = std::abs(static_cast<long>(ref.range.startLineNumber) - line1);
        const long columnDelta = std::abs(static_cast<long>(ref.range.startColumn) - column1);
        const long score = lineDelta * 1'000'000 + columnDelta;
        if (best < 0 || score < best)
        {
            best = score;
            out = ref;
            found = true;
        }
    }
    return found;
}

bool ReferencesModel::referenceAt(const QString &uri, int line1, int column1, OneReference &out) const
{
    // 对位 :130-150 referenceAt：range 包含给定位置的引用。
    for (const OneReference &ref : m_references)
    {
        if (ref.uri != uri)
            continue;
        const bool lineHit = line1 >= ref.range.startLineNumber && line1 <= ref.range.endLineNumber;
        const bool colHit = !(line1 == ref.range.startLineNumber && column1 < ref.range.startColumn)
                            && !(line1 == ref.range.endLineNumber && column1 > ref.range.endColumn);
        if (lineHit && colHit)
        {
            out = ref;
            return true;
        }
    }
    return false;
}

QString ReferencesModel::summary() const
{
    // 载体差异 2：基准 toString 简版（"N references" 文案，file 数随组计数）。
    return QStringLiteral("%1 references in %2 files").arg(m_references.size()).arg(m_groups.size());
}

} // namespace nextpilot::plotscope::editor

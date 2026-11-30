#include "PanelReferenceValidator.h"

namespace nextpilot::plotscope::product {

namespace {
PanelReferenceIssue makeIssue(const QString &source, const QString &type)
{
    PanelReferenceIssue issue;
    issue.source = source;
    issue.type = type;
    issue.message = QStringLiteral("面板引用 \"%1\" 未命中任何声明面（来源: %2）；"
                                   "命中面 = views 声明 IViewsService::viewForId ∪ "
                                   "customEditors 声明 IEditorService::customEditors()。")
                        .arg(type, source);
    return issue;
}
} // namespace

QList<PanelReferenceIssue> validatePanelReferences(const QList<PanelReference> &panelRefs,
                                                   const QList<ProductPanelPlacement> &placements,
                                                   const QStringList &knownViewIds,
                                                   const QStringList &customEditorViewTypes)
{
    QList<PanelReferenceIssue> issues;

    auto check = [&issues, &knownViewIds, &customEditorViewTypes](const QString &source, const QString &type) {
        if (type.isEmpty() || knownViewIds.contains(type) || customEditorViewTypes.contains(type))
            return;
        issues.append(makeIssue(source, type));
    };

    // 1) Activity Bar 入口关联的视图 id（来源由调用方按容器 id + 字段写明）。
    for (const PanelReference &ref : panelRefs)
        check(ref.source, ref.viewId);

    // 2) 产品默认布局占位。
    for (const ProductPanelPlacement &placement : placements)
        check(QStringLiteral("产品默认布局"), placement.viewId);

    return issues;
}

} // namespace nextpilot::plotscope::product

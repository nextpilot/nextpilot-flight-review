// 验收 4：面板引用启动期校验。
//
// 声明侧两源（A2d 第②步：旧包面板声明面退场——Activity panelTypes、
// centralEditor / 产品默认布局）引用的视图 id 必须在声明面（views / customEditors）
// 命中；未命中必须产出 error 诊断，且诊断说清来源与可用类型从哪查。
//
// A0-M6b：ActivityItem 去 panelTypes/centralEditor 后，活动入口的面板 id 由
// 工作台从容器 binding 收集成 QStringList 传入；中央编辑器引用不再经本校验器，
// 改由 owner 显式打开动作承担。本用例按新入参断言。
//
// 独立链接：只链 ps_product + Qt6::Core，headless 不拉 Widgets。

#include "PanelReferenceValidator.h"

#include <QCoreApplication>
#include <QStringList>

#include <cstdio>

using nextpilot::plotscope::product::PanelReference;
using nextpilot::plotscope::product::PanelReferenceIssue;
using nextpilot::plotscope::product::ProductPanelPlacement;
using nextpilot::plotscope::product::validatePanelReferences;

namespace {
int g_failed = 0;
#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);                                                        \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

const PanelReferenceIssue *findIssue(const QList<PanelReferenceIssue> &issues, const QString &type)
{
    for (const PanelReferenceIssue &issue : issues)
        if (issue.type == type)
            return &issue;
    return nullptr;
}
} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    // --- 基线：空声明、空布局 → 零问题 ---
    {
        const QList<ProductPanelPlacement> emptyPlacements;
        const auto issues = validatePanelReferences({}, emptyPlacements);
        CHECK(issues.isEmpty());
    }

    // --- 负向：活动面板 + 产品默认布局各声明一个不存在的视图 id ---
    const QList<PanelReference> panelRefs{
        PanelReference{QStringLiteral("Activity \"test.activity\" panelTypes"), QStringLiteral("bogus-side-panel")},
        PanelReference{QStringLiteral("Activity \"test.activity\" centralEditor"), QStringLiteral("bogus-central")},
    };

    QList<ProductPanelPlacement> placements;
    ProductPanelPlacement placement;
    placement.viewId = QStringLiteral("bogus-placement");
    placements.append(placement);

    const auto issues = validatePanelReferences(panelRefs, placements);

    // 三条负例各"红"一次：校验器必须逐条报出（可见证据，PR 贴原文）。
    for (const PanelReferenceIssue &issue : issues)
        std::printf("  [panel-ref 负例检出] %s :: %s\n", qPrintable(issue.source), qPrintable(issue.type));

    // 两条活动引用 + 一条产品布局 = 三条负例。
    CHECK(issues.size() == 3);

    const PanelReferenceIssue *side = findIssue(issues, QStringLiteral("bogus-side-panel"));
    CHECK(side != nullptr);
    if (side)
    {
        CHECK(side->source == QStringLiteral("Activity \"test.activity\" panelTypes"));
        CHECK(side->message.contains(QStringLiteral("bogus-side-panel")));
        CHECK(side->message.contains(QStringLiteral("views 声明")));
    }

    const PanelReferenceIssue *central = findIssue(issues, QStringLiteral("bogus-central"));
    CHECK(central != nullptr);
    if (central)
        CHECK(central->source == QStringLiteral("Activity \"test.activity\" centralEditor"));

    const PanelReferenceIssue *placementIssue = findIssue(issues, QStringLiteral("bogus-placement"));
    CHECK(placementIssue != nullptr);
    if (placementIssue)
        CHECK(placementIssue->source == QStringLiteral("产品默认布局"));

    // --- 正向：命中 views 声明面的 id 不出现在问题清单里 ---
    const QStringList knownViewIds{QStringLiteral("known-view")};
    const auto afterHit = validatePanelReferences(
        {PanelReference{QStringLiteral("Activity \"hit.activity\" panelTypes"), QStringLiteral("known-view")}},
        placements, knownViewIds, {});
    CHECK(findIssue(afterHit, QStringLiteral("known-view")) == nullptr);
    // 产品布局的未命中依旧如实上报。
    CHECK(afterHit.size() == 1);

    // --- 正向：命中 customEditors 声明面的 id 同样不报 ---
    const auto afterEditor = validatePanelReferences(
        {PanelReference{QStringLiteral("Activity \"hit.editor\" centralEditor"), QStringLiteral("known-editor")}},
        placements, knownViewIds, QStringList{QStringLiteral("known-editor")});
    CHECK(findIssue(afterEditor, QStringLiteral("known-editor")) == nullptr);
    CHECK(afterEditor.size() == 1);

    if (g_failed)
    {
        std::printf("panel_ref: %d FAILED\n", g_failed);
        return 1;
    }
    std::printf("panel_ref: ALL PASS\n");
    return 0;
}

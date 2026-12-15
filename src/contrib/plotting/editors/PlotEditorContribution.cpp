#include "PlotEditorContribution.h"

#include "PlotEditorProvider.h"

#include "commands/PlotCommands.h"

#include "platform/actions/common/actions.h"
#include "platform/contextview/browser/contextView.h" // IContextMenuDelegate / Extensions::ContextMenuService
#include "platform/commands/common/commands.h"
#include "platform/theme/common/colorUtils.h"
#include "platform/theme/common/themeService.h"
#include "editor/common/services/resolverService.h"
#include "workbench/common/contributions.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/services/statusbar/browser/statusbar.h"

#include <QString>
#include <memory>

namespace nextpilot::plotscope::plot {

namespace {
constexpr const char *kOwner = "core.plot";
constexpr const char *kViewType = "workbench.editor.plot";
constexpr const char *kFilenamePattern = "*.psplot";
} // namespace

PlotEditorContribution::PlotEditorContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_registry = accessor.get(workbench::Extensions::EditorResolverService);
    auto *theme = accessor.get(workbench::Extensions::ThemeService);
    if (!m_registry)
        return;

    workbench::IWebviewEditor editor;
    editor.viewType = QString::fromLatin1(kViewType);
    editor.displayName = QStringLiteral("Plot");
    editor.owner = QString::fromLatin1(kOwner);
    workbench::ContributedEditorSelector selector;
    selector.filenamePattern = QString::fromLatin1(kFilenamePattern);
    editor.selector.append(selector);
    editor.priority = workbench::EditorPriority::Default;

    m_provider = std::make_unique<PlotEditorProvider>(theme);
    // 右键菜单（全 UI 统一机制）：经 DI 取 IContextMenuService，业务菜单项以
    // IContextMenuDelegate.getActions() 形态交给它弹 ContextView widget + ActionBar
    // （对位基准 showContextMenu 的自定义 delegate 分支；业务项是本仓专属、基准无对位）。
    auto *ctxMenuSvc = accessor.get(workbench::Extensions::ContextMenuService);
    m_provider->setContextMenuHandler([ctxMenuSvc](const QPoint &screenPos, std::vector<base::IAction> actions) {
        if (!ctxMenuSvc || actions.empty())
            return;
        struct PlotDelegate final : workbench::IContextMenuDelegate
        {
            QPoint screenPos;
            std::vector<base::IAction> actions;
            QRect getAnchor() const override { return QRect(screenPos, QSize(1, 1)); }
            std::vector<base::IAction> getActions() const override { return actions; }
        } delegate;
        delegate.screenPos = screenPos;
        delegate.actions = std::move(actions);
        ctxMenuSvc->showContextMenu(static_cast<const workbench::IContextMenuDelegate &>(delegate));
    });
    // ITextModelService 由 dataset 侧按 VSCode registerSingleton 注入；绘图只经 L3 契约取用。
    m_provider->setTextModelService(accessor.get(editor::kTextModelService));
    m_registration = m_registry->registerEditor(editor, m_provider.get());

    // 绘图语义色：工作台 contrib 直接 registerColor（对位 VSCode debug/testing/chat
    // 内置贡献），不经 toolbox contributes，也不撞 registerExtension 守卫。
    registerColors();

    // 状态栏项走 VSCode 服务契约 addEntry。
    m_statusbar = accessor.get(workbench::Extensions::StatusbarService);
    registerStatusbar();

    // Ribbon 页/组与 33 个绘图命令的注册收敛在 commands/PlotCommands.cpp（命令层单一入口）。
    m_ribbonDisposables = registerPlotRibbon(accessor, m_provider.get());
    m_ribbonRegistered = true;
}

void PlotEditorContribution::dispose()
{
    unregisterColors();
    // Ribbon 命令/菜单项按 token 精确撤销，展示元数据按 owner 整批撤（VSCode IDisposable 语义）。
    if (m_ribbonRegistered)
    {
        m_ribbonRegistered = false;
        for (auto &d : m_ribbonDisposables)
            if (d)
                d->dispose();
        m_ribbonDisposables.clear();
        const QString owner = QString::fromLatin1(kOwner);
        commands::commandsRegistry().removeCommandPresentations(owner);
        workbench::menuRegistry().removeMenuMetadata(owner);
    }
    if (m_cursorStatus)
    {
        m_cursorStatus->dispose();
        m_cursorStatus = nullptr;
    }
    if (m_registration)
        m_registration->dispose();
    m_registration.reset();
    m_provider.reset();
}

// 绘图语义色 token：名字用 charts.* 前缀对齐 VSCode 官方色卡命名空间，
// 只注册官方 charts.* 没有的 id（官方只有 foreground/lines/red/blue/yellow/orange/green/purple）。
// 网格线色不走新 token——VSCode 官方 charts.lines 就是"图表水平线颜色"（半透明前景，
// 比曲线淡一档），直接复用即可，既 1:1 对齐又不会和数据直线撞色；老 AxesView 注释写
// "plot.grid" 却实际取 charts.lines，正是这种错位。
// 注册走 platform/theme 的公开函数 registerColor（colorRegistry），与 VSCode 内置
// workbench contrib（debug/browser/debugColors.ts、testing/browser/theme.ts 等）一致——
// 它们都是代码里直接 registerColor，不经扩展 contributes 清单。
// 兜底色对齐老 plotting 历史硬编码实色，深浅各给一档。
namespace {
constexpr const char *kChartCursor = "charts.cursor";
constexpr const char *kChartAB = "charts.abMeasure";

using namespace nextpilot::plotscope::theme;

ColorDefaults chartColor(const char *light, const char *dark)
{
    return ColorDefaults{ColorValue{QString::fromLatin1(light)}, ColorValue{QString::fromLatin1(dark)}, std::nullopt,
                         std::nullopt};
}
} // namespace

void PlotEditorContribution::registerColors()
{
    registerColor(QString::fromLatin1(kChartCursor),
                  chartColor("#c77700", "#f2b134"), // 游标/十字线：亮底深橙、暗底亮橙
                  QStringLiteral("Cursor line color in charts."));
    registerColor(QString::fromLatin1(kChartAB), chartColor("#c77700", "#f2b134"), // A-B 测量线：与游标同族
                  QStringLiteral("A-B measurement line color in charts."));
    // 网格线色用官方 charts.lines，不注册 charts.grid——见上方说明。
}

void PlotEditorContribution::unregisterColors()
{
    // deregisterColor 按 id 精确撤销（VSCode ColorRegistry 对位），不留悬挂默认值。
    theme::getColorRegistry().deregisterColor(QString::fromLatin1(kChartCursor));
    theme::getColorRegistry().deregisterColor(QString::fromLatin1(kChartAB));
}

void PlotEditorContribution::registerStatusbar()
{
    if (!m_statusbar)
        return;
    using namespace nextpilot::plotscope;
    workbench::IStatusbarEntry entry;
    entry.text = QStringLiteral("游标: --");
    entry.tooltip = QStringLiteral("当前游标时间");
    entry.extensionId = QStringLiteral("plot");
    m_cursorStatus =
        m_statusbar->addEntry(entry, QStringLiteral("plot.axes.cursor"), workbench::StatusbarAlignment::RIGHT, 20);
    // 游标读数变化时刷新状态栏文本（provider 把各 editor 的回调汇到这里）。
    m_provider->setCursorTimeCallback([this](double t) {
        if (!m_cursorStatus)
            return;
        workbench::IStatusbarEntry updated;
        updated.text = QStringLiteral("游标: %1 s").arg(t, 0, 'f', 3);
        updated.tooltip = QStringLiteral("当前游标时间");
        updated.extensionId = QStringLiteral("plot");
        m_cursorStatus->update(updated);
    });
}

} // namespace nextpilot::plotscope::plot

namespace {

// 自注册 TU：静态对象在加载期把本贡献注册进 workbench（对位 VSCode 的模块副作用导入）。
// 构造函数标 noexcept —— registerWorkbenchContribution2 只是往 registry 塞 descriptor，
// 不抛异常；同时满足 clang-tidy 23 的 bugprone-throwing-static-initialization（静态初
// 始化不可抛），避免在升级后的 CI 上报 finding。
struct PlotPageContributionRegistrar
{
    PlotPageContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.plot"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<plot::PlotEditorContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockStartup);
    }
};
[[maybe_unused]] const PlotPageContributionRegistrar g_plotPageContributionRegistered;

} // namespace

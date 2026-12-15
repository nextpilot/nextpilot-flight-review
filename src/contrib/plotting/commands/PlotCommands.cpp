#include "PlotCommands.h"

#include "PlotEditorProvider.h"
#include "PlotEditorWidget.h"

#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/dialogs/common/dialogs.h"
#include "workbench/common/contributions.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/services/statusbar/browser/statusbar.h"

#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <functional>
#include <memory>

namespace nextpilot::plotscope::plot {

namespace {
constexpr const char *kOwner = "core.plot";
constexpr const char *kViewType = "workbench.editor.plot";
constexpr const char *kRibbonPage = "ribbon.page.plot";
// 播放/截图导出不属绘图页：播放把会话级时间游标交给数据页，截图/导出把
// 文件产物交给文件页（页/组容器由 app.skeleton 声明，这里只挂条目）。
constexpr const char *kDataRibbonPage = "ribbon.page.data";
constexpr const char *kFileRibbonPage = "ribbon.page.file";
// 撤销是文档级通用动作，不属绘图页「页面」组：按用户裁定挂到开始页「常用」组。
constexpr const char *kHomeRibbonPage = "ribbon.page.home";
constexpr const char *kHomeGroupCommon = "ribbon.group.home.data";
constexpr const char *kFileGroupExport = "ribbon.group.file.export";
constexpr const char *kFileGroupScreenshot = "ribbon.group.file.screenshot";

// 一个按钮 = 一条命令 + 一个菜单项；handler 对当前激活绘图页调用方法。
struct PlotAction
{
    const char *id;
    const char *label;
    const char *group;
    const char *icon;
    int order;
    bool large = false;
    bool checkable = false;
    const char *gallery = nullptr;
    // 命令行为：返回 true 表示需要当前 editor，false 表示无 editor 时静默跳过。
    std::function<void(PlotEditorWidget *)> handler;
    // 无绘图页时命令会自动新建一份单页空绘图；该动作本身就是为了那份新文档的页，
    // 再执行一次等于多造一页，故跳过（仅「新建页」使用）。
    bool createdDocumentSatisfies = false;
    // 是否允许"没有活动绘图时自动新建一份"。文档级动作（撤销）不该凭空造出文档，
    // 无对象时保持无操作。
    bool autoCreate = true;
    // 非空 = 本项是宿主按钮的下拉项（值为宿主 actionId），与宿主同组声明。
    const char *submenuHost = nullptr;
};

struct PlotChartType
{
    const char *kind;
    const char *label;
    int order;
    const char *icon;
};
} // namespace

std::vector<std::unique_ptr<nextpilot::plotscope::base::IDisposable>>
registerPlotRibbon(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor, PlotEditorProvider *provider)
{
    using namespace nextpilot::plotscope;
    std::vector<std::unique_ptr<nextpilot::plotscope::base::IDisposable>> tokens;
    using nextpilot::plotscope::commands::CommandPresentation;
    auto &menus = workbench::menuRegistry();
    auto &commands = commands::commandsRegistry();
    const QString owner = QString::fromLatin1(kOwner);

    // --- 页 + 组（对齐老架构的呈现分组，纯展示元数据）---
    // 绘图页只留绘图语义的组；播放组挂数据页、截图导出组挂文件页（W13）。
    menus.registerMenu(QString::fromLatin1(kRibbonPage), QStringLiteral("绘图"), 3, owner);
    struct Group
    {
        const char *id;
        const char *label;
        int order;
    };
    static const Group kGroups[] = {
        {"ribbon.group.plot.figure", "页面", 0},   {"ribbon.group.plot.layout", "布局", 1},
        {"ribbon.group.plot.display", "显示", 2},  {"ribbon.group.plot.tool", "交互", 3},
        {"ribbon.group.plot.type", "图表类型", 4}, {"ribbon.group.plot.series", "曲线与轴", 5},
    };
    for (const Group &g : kGroups)
        // g.label 是 UTF-8 中文字面量，必须 fromUtf8；fromLatin1 会逐字节解码成乱码。
        menus.registerMenuGroup(QString::fromLatin1(kRibbonPage), QString::fromLatin1(g.id), QString::fromUtf8(g.label),
                                g.order, owner);

    // 数据页 · 播放组（order 1，排在 常用 之后、数据源 之前）。
    // 不排在数据源之后：数据源是图库组，SARibbon 的布局按图库面板 sizeHint 估算宽度
    // （远大于它被 setMaximumWidth 夹住后的实绘宽度），排在它后面的组会被推到页外不可见。
    menus.registerMenuGroup(QString::fromLatin1(kDataRibbonPage), QStringLiteral("ribbon.group.plot.playback"),
                            QStringLiteral("播放"), 1, owner);

    // 当前激活绘图页。用户裁定：点了没反应不行 —— 没有活动绘图页时先自动新建一份
    // untitled 空绘图（写入走 provider 的另存为语义，不会落盘到假路径）再执行命令。
    // IEditorService 在绘图贡献的实例化子域里取不到（子域只见自己注册的服务），
    // 因此每次命令执行时用执行期 accessor 现取，与 dataload 由贡献注入 editors 同源。
    auto untitledSequence = std::make_shared<int>(0);
    auto autoCreated = std::make_shared<bool>(false);
    auto active = [provider, untitledSequence, autoCreated](workbench::IEditorService *editors) -> PlotEditorWidget * {
        *autoCreated = false;
        if (!provider)
            return nullptr;
        if (PlotEditorWidget *current = provider->activeEditor())
            return current;
        if (!editors)
            return nullptr;
        const int index = ++(*untitledSequence);
        workbench::IResourceEditorInput ref;
        // 同「＋」新建：scheme + 名字，不造假路径。
        ref.resource = QStringLiteral("untitled:新绘图 %1.psplot").arg(index);
        ref.mime = QStringLiteral("application/x-psplot");
        ref.label = QStringLiteral("新绘图 %1").arg(index);
        if (PlotEditorWidget *created =
                qobject_cast<PlotEditorWidget *>(editors->openEditor(QString::fromLatin1(kViewType), ref)))
        {
            *autoCreated = true;
            return created;
        }
        return nullptr;
    };
    // 导出类命令的文件选择走 IFileDialogService 契约（与 dataload 同一铁律），
    // 原生对话框渲染由组合根注入；headless/测试容器未注册时返回 nullptr。
    auto *dialogs = accessor.get(workbench::Extensions::FileDialogService);
    // 瞬时提示走 IStatusbarService.flash：需要"选中工具后再去图上操作"的命令，
    // 点击本身没有画面变化，必须给一句提示，否则按钮看起来没作用（对位基准状态栏提示）。
    auto *statusbar = accessor.get(workbench::Extensions::StatusbarService);

    // 前置不满足时的提示：按钮保持可点，点了给出原因（不静默无反应）。
    auto guardReasonOf = [](const QString &id, PlotEditorWidget *w) -> QString {
        if (id == QLatin1String("plot.view.undo") && !w->canUndoView())
            return QStringLiteral("没有可撤销的视图操作");
        if (id == QLatin1String("plot.document.undo") && !w->canUndoDocument())
            return QStringLiteral("没有可撤销的文档操作");
        if (id == QLatin1String("plot.layout.remove") && w->axesCount() <= 1)
            return QStringLiteral("当前页只有一个绘图区");
        if (id == QLatin1String("plot.page.close") && w->plotPageCount() <= 1)
            return QStringLiteral("当前页是唯一一页，不能删除");
        if (id == QLatin1String("plot.bookmark.add") && w->currentSampleCount() <= 0)
            return QStringLiteral("当前页还没有可标记的数据");
        // 播放组：没有时间范围就没有可扫过的数据，"播放/暂停/回到起点/单步"都无从下手。
        if ((id == QLatin1String("plot.play.toggle") || id == QLatin1String("plot.play.replay") ||
             id == QLatin1String("plot.play.step")) &&
            !w->hasPlaybackRange())
            return QStringLiteral("当前页没有可回放的时间数据");
        return {};
    };

    // 执行后的瞬时提示：说明"下一步在图上怎么操作"，让每次点击都有可感知反馈。
    auto hintOf = [](const QString &id, PlotEditorWidget *w) -> QString {
        if (id == QLatin1String("plot.tool.zoomInMode"))
            return QStringLiteral("放大工具：在图上拖框放大");
        if (id == QLatin1String("plot.tool.zoomOutMode"))
            return QStringLiteral("缩小工具：在图上拖框缩小");
        if (id == QLatin1String("plot.tool.pan"))
            return QStringLiteral("移动工具：在图上按住左键拖动平移");
        if (id == QLatin1String("plot.ab.toggle"))
            return w->abEnabled() ? QStringLiteral("A/B 测量：在图上依次点 A、B 两点")
                                  : QStringLiteral("A/B 测量已关闭");
        if (id == QLatin1String("plot.bookmark.add"))
            return QStringLiteral("已在当前游标位置添加标记");
        if (id == QLatin1String("plot.tool.reset"))
            return QStringLiteral("视图已恢复到初始范围");
        if (id == QLatin1String("plot.display.autoscale"))
            return QStringLiteral("已按数据范围重绘");
        if (id == QLatin1String("plot.view.undo"))
            return QStringLiteral("已撤销一步视图操作");
        if (id == QLatin1String("plot.play.toggle"))
            return w->isPlaying() ? QStringLiteral("播放中") : QStringLiteral("已暂停");
        if (id == QLatin1String("plot.play.replay"))
            return QStringLiteral("已回到起点");
        if (id == QLatin1String("plot.play.step"))
            return QStringLiteral("已前进一帧");
        if (id == QLatin1String("plot.play.loop"))
            return w->isLooping() ? QStringLiteral("循环已开启") : QStringLiteral("循环已关闭");
        return {};
    };

    // 保存类命令的默认文件名：文档名（多页时带页名）+ 语义后缀，避免同目录三张图互相覆盖。
    // 文档已落盘时落到同目录；未命名绘图没有目录，交给保存框的上次目录。
    auto exportDefaultPath = [](PlotEditorWidget *w, const QString &suffix, const QString &ext) -> QString {
        QString base = w->resource().label;
        if (base.isEmpty())
            base = QStringLiteral("plot");
        if (w->plotPageCount() > 1)
            base += QStringLiteral(" - ") + w->plotPageTitle(w->currentPlotPage());
        const QString name = base + QStringLiteral(" - ") + suffix + QLatin1Char('.') + ext;
        const QString documentPath = w->resource().resource;
        if (documentPath.isEmpty())
            return name;
        const QString directory = QFileInfo(documentPath).absolutePath();
        return directory.isEmpty() ? name : QDir(directory).filePath(name);
    };

    // 三个保存类命令的共同形态：填默认名 → 弹框 → 取消静默 → 执行 → 把成败回状态栏。
    // defaultUri 是 VSCode ISaveDialogOptions 的字段，壳的保存 handler 用它填初始文件名。
    auto runExport = [dialogs, statusbar](PlotEditorWidget *w, const QString &title,
                                          const QList<dialogs::FileFilter> &filters, const QString &defaultPath,
                                          const QString &successText, const QString &failureText,
                                          const std::function<bool(PlotEditorWidget *, const QString &)> &save) {
        if (!dialogs)
            return;
        dialogs::ISaveDialogOptions options;
        options.title = title;
        options.filters = filters;
        options.defaultUri = foundation::URI::file(defaultPath);
        const std::optional<foundation::URI> picked = dialogs->showSaveDialog(options);
        if (!picked || picked->path().isEmpty())
            return; // 取消：基准也是静默返回
        const QString path = picked->path();
        const QString name = QFileInfo(path).fileName();
        const bool saved = save(w, path);
        if (statusbar)
            statusbar->flash((saved ? successText : failureText).arg(name));
    };

    static const PlotAction kActions[] = {
        // 页面组
        {"plot.page.new", "新建页", "ribbon.group.plot.figure", "newpage", 0, true, false, nullptr,
         [](PlotEditorWidget *w) { w->newPage(); }, true},
        {"plot.page.close", "删除页", "ribbon.group.plot.figure", "page_close", 1, true, false, nullptr,
         [](PlotEditorWidget *w) { w->closeCurrentPage(); }},
        // 撤销：文档级动作，不排在「页面」组（用户裁定挪到开始页「常用」组）。
        // 无活动绘图时不自动新建文档（撤销一个不存在的文档没有语义）。
        {"plot.document.undo", "撤销", "ribbon.group.home.data", "undo", 3, false, false, nullptr,
         [](PlotEditorWidget *w) { w->undoDocument(); }, false, false},
        // 布局组：多格入口只留「划分网格…」（对整张 figure 划分 m×n）。
        // label 带对象名：命令面板里「添加/删除/网格」与显示组的「网格」同名会从标题上无法区分，
        // 分别补上「子图」「网格线」限定，点击行为与命令 id 不变。
        {"plot.layout.add", "添加子图", "ribbon.group.plot.layout", "axes_add", 0, false, false, nullptr,
         [](PlotEditorWidget *w) { w->addAxes(); }},
        {"plot.layout.remove", "删除子图", "ribbon.group.plot.layout", "axes_remove", 1, false, false, nullptr,
         [](PlotEditorWidget *w) { w->removeAxes(); }},
        {"plot.layout.pickGrid", "划分网格…", "ribbon.group.plot.layout", "grid_pick", 2, false, false, nullptr,
         [](PlotEditorWidget *w) { w->pickGridLayout(); }},
        // 显示组：三个开关都是切换态，命令只翻"真实状态"，按钮勾选态由壳按状态回写。
        {"plot.display.grid", "显示网格线", "ribbon.group.plot.display", "grid_lines", 0, false, true, nullptr,
         [](PlotEditorWidget *w) { w->setGridVisible(!w->gridVisible()); }},
        {"plot.display.box", "边框", "ribbon.group.plot.display", "box", 1, false, true, nullptr,
         [](PlotEditorWidget *w) { w->setBoxVisible(!w->boxVisible()); }},
        {"plot.display.legend", "图例", "ribbon.group.plot.display", "legend", 2, false, true, nullptr,
         [](PlotEditorWidget *w) { w->setLegendVisible(!w->legendVisible()); }},
        {"plot.display.autoscale", "重绘", "ribbon.group.plot.display", "plot_refresh", 3, true, false, nullptr,
         [](PlotEditorWidget *w) { w->autoScale(); }},
        // 交互组：三态工具 + 恢复 + A/B + 书签（对齐老 plot.tool/ab/bookmark）
        {"plot.bookmark.add", "标记", "ribbon.group.plot.tool", "marker", 0, false, false, nullptr,
         [](PlotEditorWidget *w) { w->addBookmark(); }},
        {"plot.ab.toggle", "AB", "ribbon.group.plot.tool", "ruler", 1, false, true, nullptr,
         [](PlotEditorWidget *w) { w->toggleAB(); }},
        {"plot.tool.pan", "移动", "ribbon.group.plot.tool", "hand", 2, false, true, nullptr,
         [](PlotEditorWidget *w) { w->setTool(QStringLiteral("pan")); }},
        {"plot.tool.zoomInMode", "放大", "ribbon.group.plot.tool", "zoom_in", 3, false, true, nullptr,
         [](PlotEditorWidget *w) { w->setTool(QStringLiteral("zoomIn")); }},
        {"plot.tool.zoomOutMode", "缩小", "ribbon.group.plot.tool", "zoom_out", 4, false, true, nullptr,
         [](PlotEditorWidget *w) { w->setTool(QStringLiteral("zoomOut")); }},
        {"plot.tool.reset", "恢复", "ribbon.group.plot.tool", "fit", 5, false, false, nullptr,
         [](PlotEditorWidget *w) { w->resetView(); }},
        {"plot.view.undo", "撤销视图", "ribbon.group.plot.tool", "undo_view", 6, false, false, nullptr,
         [](PlotEditorWidget *w) { w->undoViewState(); }},
        // 播放组（会话级时间游标，迁入的老 GUI 能力）
        {"plot.play.toggle", "播放/暂停", "ribbon.group.plot.playback", "play", 0, false, false, nullptr,
         [](PlotEditorWidget *w) { w->togglePlay(); }},
        {"plot.play.replay", "回到起点", "ribbon.group.plot.playback", "replay", 1, false, false, nullptr,
         [](PlotEditorWidget *w) { w->setCurrentTime(0.0); }},
        {"plot.play.step", "单步", "ribbon.group.plot.playback", "step_fwd", 2, false, false, nullptr,
         [](PlotEditorWidget *w) { w->stepForward(); }},
        {"plot.play.loop", "循环", "ribbon.group.plot.playback", "loop", 3, false, true, nullptr,
         [](PlotEditorWidget *w) { w->setLooping(!w->isLooping()); }},
        // 导出组（文件页）：截图组是「整个窗口」按钮 + 下拉，下拉项「当前画布」抓当前画布原样
        // （含悬停读数/A-B 浮层）。PNG 才是清干净导出的那张，与本组语义不同。
        {"plot.screenshot", "当前画布", "ribbon.group.file.screenshot", "screenshot_plot", 1, false, false, nullptr,
         [exportDefaultPath, runExport](PlotEditorWidget *w) {
             runExport(w, QStringLiteral("截图"),
                       QList<dialogs::FileFilter>{{{QStringLiteral("*.png")}, QStringLiteral("PNG 图片")}},
                       exportDefaultPath(w, QStringLiteral("截图"), QStringLiteral("png")),
                       QStringLiteral("已保存截图：%1"), QStringLiteral("截图保存失败：%1"),
                       [](PlotEditorWidget *editor, const QString &path) { return editor->screenshot(path); });
         },
         false, true, "file.screenshot"},
        {"plot.export.png", "导出 PNG", "ribbon.group.file.export", "export", 2, false, false, nullptr,
         [exportDefaultPath, runExport](PlotEditorWidget *w) {
             runExport(w, QStringLiteral("导出 PNG"),
                       QList<dialogs::FileFilter>{{{QStringLiteral("*.png")}, QStringLiteral("PNG 图片")}},
                       exportDefaultPath(w, QStringLiteral("图表"), QStringLiteral("png")),
                       QStringLiteral("已导出 PNG：%1"), QStringLiteral("导出 PNG 失败：%1"),
                       [](PlotEditorWidget *editor, const QString &path) { return editor->exportPng(path); });
         }},
        {"plot.export.csv", "导出 CSV", "ribbon.group.file.export", "export_data", 3, false, false, nullptr,
         [exportDefaultPath, runExport](PlotEditorWidget *w) {
             runExport(w, QStringLiteral("导出 CSV"),
                       QList<dialogs::FileFilter>{{{QStringLiteral("*.csv")}, QStringLiteral("CSV 数据")}},
                       exportDefaultPath(w, QStringLiteral("数据"), QStringLiteral("csv")),
                       QStringLiteral("已导出 CSV：%1"), QStringLiteral("导出 CSV 失败：%1"),
                       [](PlotEditorWidget *editor, const QString &path) { return editor->exportCsv(path); });
         }},
    };

    // 图表类型组（12 种，进 gallery；每项带专属图标，图标+标签由 SARibbon 渲染）。
    static const PlotChartType kChartTypes[] = {
        {"timeseries", "时间序列", 0, "chart_timeseries"},
        {"xy", "XY 曲线", 1, "chart_xy"},
        {"scatter", "散点图", 2, "chart_scatter"},
        {"traj3d", "3D 轨迹", 3, "chart_traj3d"},
        {"map", "GPS 地图", 4, "chart_map"},
        {"bar", "柱状图", 10, "chart_bar"},
        {"histogram", "直方图", 11, "chart_histogram"},
        {"fft", "频谱 FFT", 12, "chart_fft"},
        {"surface3d", "3D 曲面", 20, "chart_surface3d"},
        {"horizon", "地平仪", 30, "chart_horizon"},
        {"compass", "罗盘", 31, "chart_compass"},
        {"gauge", "仪表盘", 32, "chart_gauge"},
    };

    // 组 → 页：绘图页只收绘图语义组；播放组挂数据页；文件组（截图/导出）挂文件页。
    // 组归属是数据面事实（RibbonMenuItem.group），页只是挂载点，故按组前缀判页。
    auto pageOfGroup = [](const QString &group) -> QString {
        if (group.startsWith(QLatin1String("ribbon.group.file.")))
            return QString::fromLatin1(kFileRibbonPage);
        if (group.startsWith(QLatin1String("ribbon.group.home.")))
            return QString::fromLatin1(kHomeRibbonPage);
        if (group == QLatin1String("ribbon.group.plot.playback"))
            return QString::fromLatin1(kDataRibbonPage);
        return QString::fromLatin1(kRibbonPage);
    };

    // 切换态按钮的真实状态来源（对位 VSCode 菜单项 checked 由上下文求值）：
    // 状态存在绘图控件里，命令层只回答"现在是什么"，壳据此回写按钮勾选态。
    // 工具三态用 tool() 求值，互斥由真实状态自然给出，不靠按钮自己排他。
    auto checkedStateOf = [provider](const QString &id) -> std::function<bool()> {
        static const QSet<QString> kStateful = {
            QStringLiteral("plot.display.grid"),     QStringLiteral("plot.display.box"),
            QStringLiteral("plot.display.legend"),   QStringLiteral("plot.ab.toggle"),
            QStringLiteral("plot.tool.pan"),         QStringLiteral("plot.tool.zoomInMode"),
            QStringLiteral("plot.tool.zoomOutMode"), QStringLiteral("plot.play.loop"),
            QStringLiteral("plot.play.toggle"),
        };
        if (!provider || !kStateful.contains(id))
            return {};
        return [provider, id]() -> bool {
            PlotEditorWidget *w = provider->activeEditor();
            if (!w)
                return false;
            if (id == QLatin1String("plot.display.grid"))
                return w->gridVisible();
            if (id == QLatin1String("plot.display.box"))
                return w->boxVisible();
            if (id == QLatin1String("plot.display.legend"))
                return w->legendVisible();
            if (id == QLatin1String("plot.ab.toggle"))
                return w->abEnabled();
            if (id == QLatin1String("plot.tool.pan"))
                return w->tool() == QLatin1String("pan");
            if (id == QLatin1String("plot.tool.zoomInMode"))
                return w->tool() == QLatin1String("zoomIn");
            if (id == QLatin1String("plot.tool.zoomOutMode"))
                return w->tool() == QLatin1String("zoomOut");
            if (id == QLatin1String("plot.play.loop"))
                return w->isLooping();
            if (id == QLatin1String("plot.play.toggle"))
                return w->isPlaying();
            return false;
        };
    };

    // 前置不满足时按钮保持可点、点击给原因（VSCode 的 when/禁用态在 SARibbon 上只换
    // tooltip、按钮外观不变，用户看到的是"点了没反应"；这里改为可点 + 说明原因，
    // 与"每个按钮点下去都有可感知反馈"同一条口径）。
    auto registerOne = [&](const QString &id, const QString &label, const QString &group, const QString &icon,
                           int order, bool large, bool checkable, const QString &gallery,
                           std::function<void(PlotEditorWidget *)> handler, bool createdDocumentSatisfies = false,
                           bool autoCreate = true, const QString &submenuHost = QString()) {
        // 命令元数据（供 Ribbon 取标题/图标 + 命令面板）。
        CommandPresentation meta;
        meta.id = id;
        meta.title = label;
        meta.category = QStringLiteral("绘图");
        meta.icon = icon;
        meta.provider = owner;
        meta.checkable = checkable;
        meta.checkedState = checkedStateOf(id);
        commands.addCommandPresentation(meta);
        // 命令 handler：执行时经 accessor 现取 provider → 当前激活页（不捕获构造期裸指针）。
        // 不允许自动建文档的命令传 nullptr：active() 只会取当前激活页，不会凭空造文档。
        auto reg = commands.registerCommand(
            id, [active, handler, autoCreated, createdDocumentSatisfies, autoCreate, id, guardReasonOf, hintOf,
                 statusbar](const instantiation::ServicesAccessor &services, const QVariantMap &) {
                workbench::IEditorService *editors =
                    autoCreate ? services.get(workbench::Extensions::EditorService) : nullptr;
                if (PlotEditorWidget *w = active(editors))
                {
                    // 自动新建的那份空绘图本身已有一页，不必再追加。
                    if (!(createdDocumentSatisfies && *autoCreated))
                    {
                        // 前置不满足：不静默吞掉点击，闪示原因。
                        if (const QString reason = guardReasonOf(id, w); !reason.isEmpty())
                        {
                            if (statusbar)
                                statusbar->flash(reason);
                            return QVariant(true);
                        }
                        handler(w);
                        if (statusbar)
                        {
                            if (const QString hint = hintOf(id, w); !hint.isEmpty())
                                statusbar->flash(hint);
                        }
                    }
                }
                return QVariant(true);
            });
        if (reg)
            tokens.push_back(std::move(reg));
        // 菜单项：menubar/<page> / group / commandId。page 由组归属推出。
        auto item = menus.appendMenuItem(workbench::MenuId::menubar(pageOfGroup(group)),
                                         workbench::RibbonMenuItem(id, group, QString(), QVariant(), order, owner,
                                                                   label, icon, id, checkable, large, gallery,
                                                                   QString(), false, submenuHost));
        if (item)
            tokens.push_back(std::move(item));
        // 命令面板贡献（对位基准 registerAction2 的 f1=true → appendMenuItem(MenuId.CommandPalette)）：
        // 命令面板的候选只从该贡献点取，不贡献则 Ctrl+Shift+P 搜不到任何绘图命令。
        if (auto paletteItem = menus.appendMenuItem(
                workbench::MenuId::commandPalette(),
                workbench::RibbonMenuItem(id, QString(), QString(), QVariant(), 0, owner, label, icon, id)))
            tokens.push_back(std::move(paletteItem));
    };

    for (const PlotAction &a : kActions)
        registerOne(QString::fromLatin1(a.id), QString::fromUtf8(a.label), QString::fromLatin1(a.group),
                    QString::fromLatin1(a.icon), a.order, a.large, a.checkable,
                    a.gallery ? QString::fromLatin1(a.gallery) : QString(), a.handler, a.createdDocumentSatisfies,
                    a.autoCreate, a.submenuHost ? QString::fromLatin1(a.submenuHost) : QString());
    for (const PlotChartType &t : kChartTypes)
    {
        const QString kind = QString::fromLatin1(t.kind);
        registerOne(QStringLiteral("plot.type.") + kind, QString::fromUtf8(t.label),
                    QStringLiteral("ribbon.group.plot.type"), QString::fromLatin1(t.icon), t.order, false, false,
                    QStringLiteral("常用图表"), [kind](PlotEditorWidget *w) { w->setChartType(kind); });
    }

    // 编辑器页签条右侧的 ＋（[W23b]）：壳只负责按钮，开新文档由贡献实现。这里无条件新开
    // 一份空绘图（不看当前激活页——"新建"语义就是再要一个文档，与 VSCode 标签栏 ＋ 同）。
    if (auto reg = commands.registerCommand(
            QStringLiteral("workbench.action.files.newUntitledFile"),
            [untitledSequence](const instantiation::ServicesAccessor &services, const QVariantMap &) {
                if (auto *editors = services.get(workbench::Extensions::EditorService))
                {
                    const int index = ++(*untitledSequence);
                    workbench::IResourceEditorInput ref;
                    // 对位基准 untitled 输入的写法：scheme + 名字，不造"目录 + 纯数字文件名"
                    // 的假路径（"untitled:/1.psplot" 会被当成磁盘路径渲染出来）。
                    ref.resource = QStringLiteral("untitled:新绘图 %1.psplot").arg(index);
                    ref.mime = QStringLiteral("application/x-psplot");
                    ref.label = QStringLiteral("新绘图 %1").arg(index);
                    (void)editors->openEditor(QString::fromLatin1(kViewType), ref);
                }
                return QVariant(true);
            }))
        tokens.push_back(std::move(reg));

    // 数据集 → 绘图 的数据通道（[W49]）：跨模块只经命令 id + QVariantMap 契约，
    // 绘图侧不认识 dataset 门面、不 include dataload 头文件（见 plotting/CMakeLists.txt）。
    // 入参：datasetOrigin（来源标识，file:... / stream:... / 数字 datasetId）、
    //       channels（QStringList，"table.column"）、title（页标题，可空）。
    // 出参：新建一份 untitled 绘图并把初始文档交给 provider，由 createEditor 装载。
    if (auto reg = commands.registerCommand(
            QStringLiteral("plot.document.fromData"),
            [provider, untitledSequence](const instantiation::ServicesAccessor &services, const QVariantMap &args) {
                auto *editors = services.get(workbench::Extensions::EditorService);
                if (!editors || !provider)
                    return QVariant(false);
                const QString origin = args.value(QStringLiteral("datasetOrigin")).toString();
                QStringList channels;
                const QVariant rawChannels = args.value(QStringLiteral("channels"));
                if (rawChannels.canConvert<QStringList>())
                    channels = rawChannels.toStringList();
                else
                    for (const QVariant &one : rawChannels.toList())
                        if (!one.toString().isEmpty())
                            channels.append(one.toString());
                // 没有来源或没有通道时不造假文档：交给调用方去闪提示。
                if (origin.isEmpty() || channels.isEmpty())
                    return QVariant(false);

                const QString title = args.value(QStringLiteral("title")).toString();
                QJsonArray channelArray;
                for (const QString &channel : channels)
                    channelArray.append(channel);

                QJsonObject canvas;
                canvas.insert(QStringLiteral("id"), QStringLiteral("c1"));
                canvas.insert(QStringLiteral("viewType"), QStringLiteral("timeseries"));
                canvas.insert(QStringLiteral("title"), title.isEmpty() ? QStringLiteral("数据曲线") : title);
                canvas.insert(QStringLiteral("datasetOrigin"), origin);
                canvas.insert(QStringLiteral("channels"), channelArray);

                QJsonObject root;
                root.insert(QStringLiteral("kind"), QStringLiteral("canvas"));
                root.insert(QStringLiteral("canvas"), canvas);

                QJsonObject page;
                page.insert(QStringLiteral("id"), QStringLiteral("p1"));
                page.insert(QStringLiteral("title"), QStringLiteral("页 1"));
                page.insert(QStringLiteral("root"), root);
                QJsonArray pages;
                pages.append(page);

                QJsonObject document;
                document.insert(QStringLiteral("version"), 1);
                document.insert(QStringLiteral("name"), title.isEmpty() ? QStringLiteral("数据绘图") : title);
                document.insert(QStringLiteral("pages"), pages);

                const int index = ++(*untitledSequence);
                workbench::IResourceEditorInput ref;
                ref.resource = QStringLiteral("untitled:新绘图 %1.psplot").arg(index);
                ref.mime = QStringLiteral("application/x-psplot");
                ref.label = QStringLiteral("新绘图 %1").arg(index);
                provider->setInitialDocument(ref.resource, document);
                (void)editors->openEditor(QString::fromLatin1(kViewType), ref);
                return QVariant(true);
            }))
        tokens.push_back(std::move(reg));

    // 命令面板不挂这条：它是"带参契约"，从面板裸执行时没有 datasetOrigin/channels，
    // 只会静默失败。用户可见入口在「数据」页（选中数据集 → 绘图打开）。

    return tokens;
}

} // namespace nextpilot::plotscope::plot

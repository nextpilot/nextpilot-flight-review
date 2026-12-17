#pragma once

#include "workbench/common/editor/editorInput.h"
#include "base/common/actions.h" // base::IAction（右键菜单项，对位基准 IAction[]）
#include "fastplot/PlotData.h"

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QVector>
#include <QWidget>

#include <QMetaObject>

#include <deque>
#include <functional>
#include <vector>

class QEvent;
class QPoint;
class QFocusEvent;
class QContextMenuEvent;
class QLabel;
class QTabWidget;

namespace nextpilot::plotscope::fastplot {
class Figure;
class Axes;
class ArrayData;
class Zoomer;
class Panner;
class Picker;
class Instrument;
} // namespace nextpilot::plotscope::fastplot

namespace nextpilot::plotscope::workbench {
class IThemeService;
}
namespace nextpilot::plotscope::plot {
class PlaybackEngine;
class TimelineWidget;
class ViewState;
}

namespace nextpilot::plotscope::plot {

// 绘图页控件：内容区是 fastplot 绘图页签（一页一套 Figure），文档数据内存持有。
// .psplot 只作为 customEditor 资源被读取/写回，不把原始 JSON 摊成文本编辑区。
// 纯视图 + 直接解析文档 JSON 调 fastplot，不经过意图注册、数据集门面或命令表。
class PlotEditorWidget final : public QWidget
{
    Q_OBJECT
public:
    PlotEditorWidget(nextpilot::plotscope::workbench::IThemeService *theme,
                     const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent = nullptr);
    ~PlotEditorWidget() override;

    bool save();
    bool saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref);
    bool dirty() const;
    void setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }
    const nextpilot::plotscope::workbench::IResourceEditorInput &resource() const { return m_ref; }

    // 文档内绘图页签：一页 = 一套 Figure，页签数即 pages 数（供 Ribbon 命令操作）。
    int plotPageCount() const;
    QString plotPageTitle(int index) const;
    void setCurrentPlotPage(int index);
    int currentPlotPage() const;

    // 焦点回调：widget 获得焦点时通知 provider 记为本会话的激活绘图页，
    // Ribbon 命令据此定位作用对象（不经过工作台的 Intent/命令总线）。
    void setFocusCallback(std::function<void(PlotEditorWidget *)> callback) { m_focusCallback = std::move(callback); }
    // 游标时间回调：悬停读数变化时上报当前 t（供状态栏 plot.axes.cursor 项显示）。
    void setCursorTimeCallback(std::function<void(double)> callback) { m_cursorTimeCallback = std::move(callback); }
    // 右键菜单（全 UI 统一机制）：注入 handler，经 IContextMenuService 弹菜单。
    // 传入菜单项（IAction[]），由 handler 构造 IContextMenuDelegate（基准 showContextMenu 的自定义 delegate 形态）。
    void setContextMenuHandler(std::function<void(const QPoint &screenPos, std::vector<base::IAction> actions)> handler)
    {
        m_contextMenuHandler = std::move(handler);
    }

    // 数据注入点（VSCode 契约内）：宿主按 datasetOrigin + table.column 提供通道数据。
    // 这是非拥有视图——返回的数组必须活得比本次渲染久（由调用方持有）；
    // 未注入时回落到内置 demo 采样，保证绘图页独立可用。
    // 用它替代老 ChannelView/DatasetId/AppContext 门面，不引入任何老架构依赖。
    struct ChannelData
    {
        QVector<double> time;
        QVector<double> value;
        bool valid() const { return !time.isEmpty() && time.size() == value.size(); }
    };
    using DataProvider = std::function<ChannelData(const QString &origin, const QString &table, const QString &column)>;
    void setDataProvider(DataProvider provider) { m_dataProvider = std::move(provider); }

    // ---- Ribbon「绘图」页交互命令（作用于当前页 Figure/Axes）----
    // 显示组
    void setGridVisible(bool visible);
    void setBoxVisible(bool visible);
    void setLegendVisible(bool visible);
    // 显示开关的真实状态：ribbon 按钮的勾选态由这里回写（命令不自己记状态）。
    bool gridVisible() const;
    bool boxVisible() const;
    bool legendVisible() const;
    void autoScale();
    // 交互组（视口导航）——按钮式 + 库组件鼠标式（Zoomer/Panner/Picker）双入口
    void zoomIn();
    void zoomOut();
    void resetView();
    void setTool(const QString &tool); // pan / zoomIn / zoomOut 三态工具（老 plot.tool 对齐）
    QString tool() const { return m_tool; }
    // A/B 双游标测量（Ctrl+左键 / Ribbon 按钮），作用于当前 Axes
    void toggleAB();
    bool abEnabled() const;
    // 时间书签（Shift+左键 / Ribbon 按钮），作用于当前 Axes
    void addBookmark();
    int bookmarkCount() const;
    // 页面组
    void newPage();
    void closeCurrentPage();
    // 布局组
    void addAxes();
    void removeAxes();
    void setGridLayout(int rows, int cols);
    // 布局组只维护文档里的空坐标系数（page.layout.extraAxes），整页重渲染生效。
    void setExtraAxesForPage(int pageIndex, int extraAxes);
    void splitHorizontal();
    void splitVertical();
    int axesCount() const;
    // 图表类型组
    void setChartType(const QString &kind);
    // 当前页正在显示的视图部件：坐标系类为 nullptr，仪表类为对应 fastplot::Instrument。
    // 供命令/测试查询真实渲染状态（不依赖 findChild 遍历）。
    QWidget *currentPrimaryView() const;
    // 当前页第一条曲线的点数（demo 固定 64；注入真实通道后为通道长度）。
    int currentSampleCount() const;
    // 数据晚到（如 ulg 打开/摄取完成）后重渲染当前文档；不改文档内容、不入撤销栈。
    void reloadDocument();
    // 以给定文档 JSON 装载本视图（新建未落盘文档时由 provider 注入初始内容，
    // 不经磁盘）。语义等同 loadFrom 的解析结果：整页重渲染并清脏态。
    void loadDocument(const QJsonObject &document);
    // 加载错误态：借条 onDidReject 的生产落点。显示错误诊断文本，空串清除。
    // 错误态与通道数据并存——旧数据仍可见，横幅只提示本次取数失败原因。
    void setLoadError(const QString &message);
    QString loadError() const { return m_loadError; }
    // 播放组：会话级时间游标 + 播放/暂停/循环/速率/步进（迁入的老 GUI 能力）。
    void setPlaybackRange(double lo, double hi);
    void play();
    void pause();
    void togglePlay();
    void setCurrentTime(double t);
    void stepForward(); // 按当前 step 前进一帧
    void setLooping(bool looping);
    void setPlaybackRate(double rate);
    bool isPlaying() const;
    bool isLooping() const;
    QObject *playbackEngine() const;
    // 播放范围按样本 X 首末接线；样本不足两点时置无效范围（时间条隐藏、播放头熄灭）。
    void syncPlaybackRange();
    bool hasPlaybackRange() const;
    // 当前页播放头的真实落点（无有效范围或无坐标系时为 false）。
    bool playheadActive() const;
    double playheadTime() const;
    // 视图撤销：视图范围状态的前进/回退（迁入的 ViewState 能力）。
    void recordViewState();
    // 指定坐标系进历史：交互缩放/平移可能发生在非活动坐标系上，按实际被改的那一格记。
    void recordViewState(fastplot::Axes *axes);
    bool undoViewState();
    bool canUndoView() const;
    // 工作区撤销：文档快照栈（页面增删/布局/图型切换的整步回退，纯契约内实现）。
    void pushDocumentUndo();
    bool undoDocument();
    bool canUndoDocument() const;
    // 网格选择弹窗：交互选 r×c 后套用当前页布局。
    void pickGridLayout();
    // 导出组
    bool exportPng(const QString &path);
    bool exportCsv(const QString &path);
    bool screenshot(const QString &path);

private slots:
    void applyTheme();

protected:
    void focusInEvent(QFocusEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void markDirty(bool dirty);
    bool writeTo(const QString &path);
    void loadFrom(const QString &path);
    void renderDocument(const QJsonObject &doc);
    void renderCanvas(nextpilot::plotscope::fastplot::Axes *axes, const QJsonObject &canvas, int index);
    // 解析 canvas 的采样数据：有 datasetOrigin+channels 且注入了 provider 时用真实通道，
    // 否则回落 demo 采样。一个 canvas 声明多条通道时逐条返回（一条通道 = 一条曲线）。
    // 返回的指针指向 m_realData / m_sampleX / m_sampleY（本次渲染期有效）。
    struct SampleRef
    {
        const double *x = nullptr;
        const double *y = nullptr;
        qsizetype n = 0;
        QString name; // 曲线名：真实通道取 "table.column"，demo 取 "曲线 1"
    };
    QVector<SampleRef> resolveSamples(const QJsonObject &canvas);
    // 按 viewType 把一个 canvas 渲染成坐标系曲线或仪表视图：
    //   timeseries/xy/scatter → Axes+Line（走 renderCanvas）；
    //   horizon/compass/gauge/bar/histogram/fft/traj3d/map/surface3d → fastplot Instrument。
    // 返回的部件挂在 figure 上，非拥有；数据由 m_curveData / m_instrumentData 持有。
    // gridRows/gridCols/cell：坐标系类画布在页内的格子位置（多画布布局），
    // 1×1 时直接复用 Figure 自带的首个 Axes。
    void renderView(nextpilot::plotscope::fastplot::Figure *figure, const QJsonObject &canvas, int index, int gridRows,
                    int gridCols, int cell);
    // 判定某 viewType 是否为仪表类（非坐标系）。
    static bool isInstrumentType(const QString &viewType);
    // 给一个 Axes 挂上库自带的交互三件套（滚轮/框选缩放、拖拽平移、十字光标读数）。
    // 事件过滤器随 Axes 析构自动释放；不引入老架构的 Interaction/AxesView。
    void attachInteractions(nextpilot::plotscope::fastplot::Axes *axes);
    // 把主题里的 charts.* 语义色解析成实色推给一个 Axes（未登记 token 时不注入，
    // overlay 用自身历史兜底色）——对位老 AxesView::pushSemanticColors。
    void pushSemanticColors(nextpilot::plotscope::fastplot::Axes *axes);
    // 对一个 Figure 里的**全部**坐标系刷主题（背景 + 语义色）。单页多子图/额外空坐标系
    // 也是 Axes，必须一起刷，否则主题切换后只有主坐标系变、其余保持 Axes 默认深色。
    void applyThemeToFigure(nextpilot::plotscope::fastplot::Figure *figure);
    // 把一个 Axes 里已有曲线刷成当前主题前景色。fastplot 只提供 fromData/fromLod 与
    // Line 样式 setter、没有"就地换色"入口，所以按原序重建同数据曲线（数据指针不拷贝）。
    void applyCurveInk(nextpilot::plotscope::fastplot::Axes *axes, const QColor &ink);
    // 悬停读数：从曲线最近样本构造逐曲线读数行，喂给 Axes 的 CursorReadoutOverlay。
    void refreshReadout(nextpilot::plotscope::fastplot::Axes *axes, double x);
    // A/B 测量：按首条可见曲线在 [a,b] 上采样，填 Δy/斜率读数 + 直角三角形。
    void applyAB(nextpilot::plotscope::fastplot::Axes *axes, double a, double b, bool hasB);
    // 当前页 Figure / 主 Axes（页签为空时返回 nullptr，命令优雅降级）。
    nextpilot::plotscope::fastplot::Figure *currentFigure() const;
    nextpilot::plotscope::fastplot::Axes *currentAxes() const;
    // 把引擎当前时间写成各页的播放头（无有效范围时全部熄灭）。
    void applyPlayheadToPages();

    nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    QMetaObject::Connection m_themeConnection;
    nextpilot::plotscope::workbench::IResourceEditorInput m_ref;
    QJsonObject m_document; // 内存持有的绘图文档，来源/写回 .psplot，但不作为文本显示
    QTabWidget *m_plotTabs = nullptr;
    // 播放控制：会话级引擎 + 底部时间条（迁入的老 GUI 能力，纯 Widgets）。
    PlaybackEngine *m_playback = nullptr;
    TimelineWidget *m_timeline = nullptr;
    // 视图状态撤销：按页记录视口范围（迁入的 ViewState 能力）。
    QVector<ViewState *> m_viewStates;
    // 工作区快照撤销栈：只存"变更前"的 QJsonObject（文档全部结构），上限 64 步。
    QVector<QJsonObject> m_documentUndo;
    // 一页一个 Figure，与 JSON 的 pages[] 一一对应；页签切换即换 Figure。
    QVector<nextpilot::plotscope::fastplot::Figure *> m_pages;
    QVector<double> m_sampleX;
    QVector<double> m_sampleY;
    // ArrayData 是非拥有视图：曲线只持裸指针，数据必须活得和 Figure 一样久。
    // 用 deque：尾部 push_back 不会使已有元素的引用失效，页数不受预留容量限制。
    std::deque<nextpilot::plotscope::fastplot::ArrayData> m_curveData;
    // 仪表视图同理：Instrument 里的 Histogram/Spectrum/Bar/Track/Trajectory3D/Waterfall
    // 只持 ArrayData 裸指针；用 deque 尾部追加保证引用稳定，活到下次 renderDocument。
    std::deque<nextpilot::plotscope::fastplot::ArrayData> m_instrumentData;
    // 仪表演示数据的真实持有者：traj3d/map/waterfall 的 z/lat/row 等是栈上临时数组，
    // ArrayData 只存裸指针，必须复制进成员 deque 持有到下次 renderDocument，否则悬空。
    // deque 尾部追加不搬动已有元素，constData() 指针稳定。
    std::deque<QVector<double>> m_instrumentVectors;
    // 注入的真实通道数据：deque 尾部追加不搬动已有元素，QVector::constData() 指针稳定。
    std::deque<ChannelData> m_realData;
    DataProvider m_dataProvider;
    // 交互三件套按 Axes 持有（QObject 父子由 Axes 托管，析构随 Figure 一起走）。
    // 用裸指针仅作状态记录，不负责释放。
    struct InteractionSet
    {
        nextpilot::plotscope::fastplot::Zoomer *zoomer = nullptr;
        nextpilot::plotscope::fastplot::Panner *panner = nullptr;
        nextpilot::plotscope::fastplot::Picker *picker = nullptr;
    };
    QVector<InteractionSet> m_interactions;
    QLabel *m_loadErrorLabel = nullptr; // 加载失败横幅（懒创建，位于 root 顶部）
    QString m_loadError;                // 当前错误文本（空=无错误），供查询与去重
    QString m_tool = QStringLiteral("pan");
    struct ABState
    {
        bool enabled = false;
        double a = 0.0;
        double b = 0.0;
    };
    QVector<ABState> m_abStates;            // 与 m_pages 一一对应（每页一套 A/B）
    QVector<QVector<QVariant>> m_bookmarks; // 每页一组时间书签（VariantMap: t/label/selected）
    bool m_dirty = false;
    // 重建期间为 true：拆除旧页会触发 Qt 隐藏子 Axes → eventFilter 若此时调用
    // currentAxes() 会碰到正在析构的 Figure。重建期间一律放行事件。
    bool m_rebuilding = false;
    std::function<void(bool)> m_dirtyCallback;
    std::function<void(PlotEditorWidget *)> m_focusCallback;
    std::function<void(double)> m_cursorTimeCallback;
    std::function<void(const QPoint &, std::vector<base::IAction>)> m_contextMenuHandler;
};

} // namespace nextpilot::plotscope::plot

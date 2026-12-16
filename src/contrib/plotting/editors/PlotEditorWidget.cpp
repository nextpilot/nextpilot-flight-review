#include "PlotEditorWidget.h"

#include "PlaybackEngine.h"
#include "TimelineWidget.h"
#include "ViewState.h"
#include "GridPickPopup.h"
#include "fastplot/Axes.h"
#include "fastplot/Axis.h"
#include "fastplot/Figure.h"
#include "fastplot/SemanticColors.h"
#include "fastplot/Line.h"
#include "fastplot/Panner.h"
#include "fastplot/Picker.h"
#include "fastplot/PlotData.h"
#include "fastplot/Viewport.h"
#include "fastplot/Zoomer.h"
#include "fastplot/AttitudeIndicator.h"
#include "fastplot/CompassRose.h"
#include "fastplot/DialGauge.h"
#include "fastplot/Bar.h"
#include "fastplot/Histogram.h"
#include "fastplot/Spectrum.h"
#include "fastplot/TrackPlot.h"
#include "fastplot/Trajectory3D.h"
#include "fastplot/WaterfallPlot.h"
#include "fastplot/Instrument.h"
#include "platform/theme/common/themeService.h"

#include <QContextMenuEvent>
#include <QEvent>
#include <QFile>
#include <QFocusEvent>
#include <QCursor>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPalette>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QtMath>

#include <limits>

namespace nextpilot::plotscope::plot {
namespace {

QJsonObject defaultDocument()
{
    QJsonObject canvas;
    canvas.insert(QStringLiteral("id"), QStringLiteral("c1"));
    canvas.insert(QStringLiteral("viewType"), QStringLiteral("timeseries"));
    canvas.insert(QStringLiteral("title"), QStringLiteral("示例曲线"));
    QJsonArray channels;
    channels.append(QStringLiteral("demo.t"));
    channels.append(QStringLiteral("demo.y"));
    canvas.insert(QStringLiteral("channels"), channels);

    QJsonObject root;
    root.insert(QStringLiteral("kind"), QStringLiteral("canvas"));
    root.insert(QStringLiteral("canvas"), canvas);

    QJsonObject page;
    page.insert(QStringLiteral("id"), QStringLiteral("p1"));
    page.insert(QStringLiteral("title"), QStringLiteral("页 1"));
    page.insert(QStringLiteral("root"), root);

    QJsonArray pages;
    pages.append(page);

    QJsonObject doc;
    doc.insert(QStringLiteral("version"), 1);
    doc.insert(QStringLiteral("name"), QStringLiteral("新绘图"));
    doc.insert(QStringLiteral("pages"), pages);
    return doc;
}

} // namespace

PlotEditorWidget::PlotEditorWidget(nextpilot::plotscope::workbench::IThemeService *theme,
                                   const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent)
    : QWidget(parent), m_theme(theme), m_ref(ref)
{
    // 自定义编辑器也是"编辑器内焦点"：绘图页要能吃掉键盘焦点，否则编辑器的 when 上下文
    // （editorTextFocus）永远为假，Ctrl+S 之类的编辑器命令在绘图页上按不动
    // （对位基准：webview/custom editor 同样进 editorTextFocus）。
    setFocusPolicy(Qt::StrongFocus);
    auto *root = new QVBoxLayout(this);

    // 加载错误横幅：懒创建，默认隐藏；reject 路径填入诊断文本（见 setLoadError）。
    // 放在最顶部，不参与页签/播放条的布局，错误态与已渲染数据并存。
    m_loadErrorLabel = new QLabel(this);
    m_loadErrorLabel->setObjectName(QStringLiteral("plotLoadErrorBanner"));
    m_loadErrorLabel->setWordWrap(true);
    m_loadErrorLabel->setVisible(false);
    root->addWidget(m_loadErrorLabel, 0);

    // 文档内绘图页签：一页 = 一套 Figure。documentMode 让页签融入编辑器内容，
    // 与工作台顶层的 editor tab 分层；scroll buttons 支撑很多页时横向滚动。
    // .psplot 只作资源被读写，原始 JSON 不摊成文本编辑区；新建/打开/保存/校验/预览
    // 这类文本编辑器动作也不进绘图页——打开走工作台编辑器，保存走 provider 的
    // customEditor 语义，内容区只留绘图页签本身。
    m_plotTabs = new QTabWidget(this);
    m_plotTabs->setDocumentMode(true);
    m_plotTabs->setUsesScrollButtons(true);
    m_plotTabs->tabBar()->setExpanding(false);
    m_plotTabs->tabBar()->setElideMode(Qt::ElideRight);
    root->addWidget(m_plotTabs, 1);

    // 播放控制：会话级时间游标 + 底部时间条。有数据时亮出（老 GUI 能力迁入）。
    m_playback = new PlaybackEngine(this);
    m_timeline = new TimelineWidget(m_playback, this);
    m_timeline->setVisible(false);
    root->addWidget(m_timeline, 0);
    // 游标一动就把播放头写到各页；范围由 syncPlaybackRange() 按样本接线（见下）。
    connect(m_playback, &PlaybackEngine::currentTimeChanged, this, [this](double) { applyPlayheadToPages(); });

    m_sampleX.resize(64);
    m_sampleY.resize(64);
    for (int i = 0; i < 64; ++i)
    {
        const double x = i / 63.0 * 10.0;
        m_sampleX[i] = x;
        m_sampleY[i] = qSin(x);
    }

    applyTheme();
    if (m_theme)
        m_themeConnection = m_theme->onDidChangeTheme([this](const QString &) { applyTheme(); });

    loadFrom(m_ref.resource);
}

PlotEditorWidget::~PlotEditorWidget()
{
    // 析构期 QObject 子树会逐个删除 Figure/Axes；屏蔽事件过滤器对 currentAxes() 的
    // 访问，避免 m_pages 里指向正在析构对象的裸指针被 eventFilter 解引用。
    m_rebuilding = true;
    disconnect(m_themeConnection);
}

void PlotEditorWidget::applyTheme()
{
    if (!m_theme)
        return;
    const QColor grid = m_theme->color(QStringLiteral("tree.indentGuidesStroke"));

    m_plotTabs->setStyleSheet(QStringLiteral("QTabWidget::pane{border:1px solid %1;}").arg(grid.name()));
    // 错误横幅用前景色描边；主题色 token 缺失时回退到 palette 的 WindowText。
    const QColor errorInk = m_theme->color(QStringLiteral("errorForeground"));
    const QColor ink = errorInk.isValid() && errorInk != QColor(QStringLiteral("#FF00FF"))
                           ? errorInk
                           : palette().color(QPalette::WindowText);
    m_loadErrorLabel->setStyleSheet(QStringLiteral("color:%1; padding:2px 4px;").arg(ink.name()));
    for (fastplot::Figure *page : m_pages)
        applyThemeToFigure(page); // 全量坐标系，不只 page->axes()：子图/空坐标系同样跟主题
}

void PlotEditorWidget::applyThemeToFigure(fastplot::Figure *figure)
{
    if (!figure)
        return;
    const QColor background = m_theme ? m_theme->color(QStringLiteral("editor.background")) : QColor(0x10, 0x16, 0x1c);
    for (int i = 0; i < figure->axesCount(); ++i)
        if (fastplot::Axes *axes = figure->axesAt(i))
        {
            axes->setBackground(background);
            pushSemanticColors(axes); // 主题切换后重推语义色，游标/A-B/网格随主题走
            // 曲线色由宿主决定（fastplot 只给默认值与 setter）：切换主题时一并刷，
            // 否则深色下画的 #CCCCCC 曲线会在白底上几乎看不见。
            const QColor ink = m_theme ? m_theme->color(QStringLiteral("charts.foreground")) : QColor(0x4f, 0xc3, 0xff);
            if (ink.isValid() && ink != QColor(QStringLiteral("#FF00FF")))
                applyCurveInk(axes, ink);
        }
}

void PlotEditorWidget::applyCurveInk(fastplot::Axes *axes, const QColor &ink)
{
    if (!axes || !ink.isValid())
        return;
    const int count = axes->curveCount();
    if (count <= 0)
        return;

    // 全部已经是目标色就跳过：避免每次主题事件都重建曲线、丢掉 LOD 缓存。
    bool needsRecolor = false;
    for (int i = 0; i < count; ++i)
        if (axes->curveAt(i).ink() != ink)
        {
            needsRecolor = true;
            break;
        }
    if (!needsRecolor)
        return;

    // 先整批重建再替换：不能在遍历 curveAt 的同时 clearCurves。
    // 曲线只持数据指针/三元组，这里沿用原指针，不复制采样数组。
    QVector<fastplot::Line> rebuilt;
    rebuilt.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        const fastplot::Line &src = axes->curveAt(i);
        fastplot::Line dst = src.isLod() ? fastplot::Line::fromLod(src.lod(), ink, src.lineWidth())
                                         : fastplot::Line::fromData(src.data(), ink, src.lineWidth());
        dst.setName(src.name());
        dst.setVisible(src.isVisible());
        dst.setScatter(src.scatter());
        dst.setSymbol(src.symbol());
        dst.setSymbolSize(src.symbolSize());
        dst.setYAxis(src.yAxis());
        rebuilt.push_back(dst);
    }

    axes->clearCurves();
    for (fastplot::Line &curve : rebuilt)
        axes->plot(curve);
    axes->replot();
}

void PlotEditorWidget::pushSemanticColors(fastplot::Axes *axes)
{
    if (!axes || !m_theme)
        return;
    const QColor sentinel(QStringLiteral("#FF00FF")); // IThemeService::color 对未登记 token 的哨兵
    fastplot::SemanticColors colors;
    // 两个 id 与 PlotEditorContribution::registerColors 注册的 charts.* token 对齐
    // （游标/A-B 测量线，官方 charts.* 没有这两个）。
    for (const char *id : {"charts.cursor", "charts.abMeasure"})
    {
        const QColor c = m_theme->color(QString::fromLatin1(id));
        if (c.isValid() && c != sentinel)
            colors.set(QString::fromLatin1(id), c);
    }
    axes->setSemanticColors(colors);
    // 网格线走 VSCode 官方 charts.lines（半透明前景，比 charts.foreground 曲线淡一档），
    // 与数据直线天然区分、不撞色；不注册 charts.grid。老 AxesView 注释写 plot.grid 实际
    // 取 charts.lines，这里把注释与实现统一。
    const QColor gridInk = m_theme->color(QStringLiteral("charts.lines"));
    if (gridInk.isValid() && gridInk != sentinel)
        for (int side = 0; side < 4; ++side)
            axes->axis(static_cast<fastplot::AxisSide>(side)).setGridInk(gridInk);
    // 轴标签色与图例标题色走同一 token（charts.foreground = foreground，
    // VSCode dark #CCCCCC / light #616161），与上面网格线同一套注入机制。
    // 此前 Axis::m_labelColor 固定浅灰，深色主题可读、浅色主题近白底几乎看不清。
    const QColor labelInk = m_theme->color(QStringLiteral("charts.foreground"));
    if (labelInk.isValid() && labelInk != sentinel)
        for (int side = 0; side < 4; ++side)
            axes->axis(static_cast<fastplot::AxisSide>(side)).setLabelColor(labelInk);
}

void PlotEditorWidget::markDirty(bool dirty)
{
    if (m_dirty == dirty)
        return;
    m_dirty = dirty;
    if (m_dirtyCallback)
        m_dirtyCallback(dirty);
}

void PlotEditorWidget::renderDocument(const QJsonObject &doc)
{
    // 拆除旧页期间屏蔽事件过滤器对 currentAxes() 的访问（见 m_rebuilding 注释）。
    struct RebuildGuard
    {
        bool &flag;
        explicit RebuildGuard(bool &f) : flag(f) { flag = true; }
        ~RebuildGuard() { flag = false; }
    } guard(m_rebuilding);

    // 重建文档内页签：ArrayData 是非拥有视图，曲线只存裸指针。
    // 顺序要紧——先拆掉旧 Figure（曲线随之析构），再清 m_curveData，
    // 最后逐页造新 Figure 并把新数据 push_back 进 deque（尾部追加不搬动旧元素）。
    // QTabWidget::clear() 只移除页签、不删除 widget——必须显式 delete 每一页，
    // 否则每次重渲染都泄漏一整套 Figure/Instrument（曲线/仪表还持着旧数据指针）。
    while (m_plotTabs->count() > 0)
    {
        QWidget *old = m_plotTabs->widget(0);
        m_plotTabs->removeTab(0);
        delete old;
    }
    m_pages.clear();
    m_curveData.clear();
    m_instrumentData.clear();
    m_instrumentVectors.clear(); // ArrayData 的 x/y 裸指针来源，须晚于 m_instrumentData 析构
    m_realData.clear();
    m_interactions.clear();
    m_abStates.clear();
    m_bookmarks.clear();
    qDeleteAll(m_viewStates);
    m_viewStates.clear();

    const QJsonArray pages = doc.value(QStringLiteral("pages")).toArray();
    int pageIndex = 0;
    for (const QJsonValue &value : pages)
    {
        const QJsonObject page = value.toObject();
        const QJsonObject root = page.value(QStringLiteral("root")).toObject();

        auto *figure = new fastplot::Figure(m_plotTabs);
        // 页内布局树：root 是 canvas 就一个 Axes；否则把 child canvas 铺成多个 Axes。
        QVector<QJsonObject> canvases;
        if (root.value(QStringLiteral("kind")).toString() == QStringLiteral("canvas"))
            canvases.append(root.value(QStringLiteral("canvas")).toObject());
        else
            for (const QJsonValue &child : root.value(QStringLiteral("children")).toArray())
            {
                const QJsonObject node = child.toObject();
                if (node.value(QStringLiteral("kind")).toString() == QStringLiteral("canvas"))
                    canvases.append(node.value(QStringLiteral("canvas")).toObject());
            }
        if (canvases.isEmpty())
            canvases.append(QJsonObject()); // 空布局也显示一个空坐标系

        // 页内格子：单画布 1×1；2 个横排；3 个以上按 2 列分两行（对位多绘图区直觉）。
        // 布局组新增的空坐标系记在 page.layout.extraAxes，跟着文档落盘；
        // 格子总数 = 数据画布数 + 额外空坐标系。
        const int extraAxes =
            qMax(0, page.value(QStringLiteral("layout")).toObject().value(QStringLiteral("extraAxes")).toInt(0));
        const int cells = canvases.size() + extraAxes;
        const int gridRows = cells <= 2 ? 1 : (cells + 1) / 2;
        const int gridCols = cells <= 1 ? 1 : 2;
        for (int ci = 0; ci < canvases.size(); ++ci)
            renderView(figure, canvases.at(ci), pageIndex * 100 + ci, gridRows, gridCols, ci);
        for (int ai = canvases.size(); ai < cells; ++ai)
        {
            figure->subplot(gridRows, gridCols, ai);
            if (fastplot::Axes *added = figure->axesAt(ai))
            {
                pushSemanticColors(added);
                added->setTitle(QStringLiteral("绘图区 %1").arg(ai + 1));
            }
        }
        for (int ai = 0; ai < figure->axesCount(); ++ai)
            figure->axesAt(ai)->replot();
        // 页面刚建好的坐标系（数据画布与额外空坐标系）统一按当前主题刷一遍：
        // 主题切换只会重刷已存在的页，新建/恢复的页必须在这里拿色。
        applyThemeToFigure(figure);

        const QString title = page.value(QStringLiteral("title")).toString();
        m_plotTabs->addTab(figure, title.isEmpty() ? QStringLiteral("页 %1").arg(pageIndex + 1) : title);
        m_pages.append(figure);
        m_abStates.append(ABState{});
        m_bookmarks.append(QVector<QVariant>());
        auto *viewState = new ViewState(this);
        if (fastplot::Axes *axes = figure->axes())
            viewState->resetBaseline({axes->viewport().xLower(), axes->viewport().xUpper(), axes->viewport().yLower(),
                                      axes->viewport().yUpper()});
        m_viewStates.append(viewState);
        ++pageIndex;
    }
    // 页重建后游标范围随数据走：新样本决定时间条与播放头的可见性。
    syncPlaybackRange();
}

int PlotEditorWidget::plotPageCount() const { return m_pages.size(); }

QString PlotEditorWidget::plotPageTitle(int index) const { return m_plotTabs ? m_plotTabs->tabText(index) : QString(); }

void PlotEditorWidget::setCurrentPlotPage(int index)
{
    if (m_plotTabs)
        m_plotTabs->setCurrentIndex(index);
}

int PlotEditorWidget::currentPlotPage() const { return m_plotTabs ? m_plotTabs->currentIndex() : -1; }

void PlotEditorWidget::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
    if (m_focusCallback)
        m_focusCallback(this);
}

fastplot::Figure *PlotEditorWidget::currentFigure() const
{
    const int i = currentPlotPage();
    if (i < 0 || i >= m_pages.size())
        return nullptr;
    return m_pages.at(i);
}

fastplot::Axes *PlotEditorWidget::currentAxes() const
{
    fastplot::Figure *figure = currentFigure();
    return figure ? figure->axes() : nullptr;
}

QWidget *PlotEditorWidget::currentPrimaryView() const
{
    fastplot::Figure *figure = currentFigure();
    return figure ? figure->primaryView() : nullptr;
}

int PlotEditorWidget::currentSampleCount() const
{
    fastplot::Axes *axes = currentAxes();
    return axes && axes->curveCount() > 0 && axes->curveAt(0).data() ? static_cast<int>(axes->curveAt(0).data()->size())
                                                                     : 0;
}

void PlotEditorWidget::reloadDocument() { renderDocument(m_document); }

void PlotEditorWidget::loadDocument(const QJsonObject &document)
{
    // 未落盘文档（untitled:）没有磁盘内容，初始文档由 provider 注入；语义与 loadFrom
    // 读到合法 JSON 后一致：接管内容、整页重渲染、清脏态。
    m_document = document;
    renderDocument(m_document);
    markDirty(false);
}

void PlotEditorWidget::setLoadError(const QString &message)
{
    m_loadError = message;
    if (!m_loadErrorLabel)
        return;
    m_loadErrorLabel->setText(message);
    m_loadErrorLabel->setVisible(!message.isEmpty());
}

// ---- 播放组：会话级时间游标（迁入的老 GUI 能力，纯逻辑无老门面）----
void PlotEditorWidget::setPlaybackRange(double lo, double hi)
{
    m_playback->setRange(lo, hi);
    m_timeline->setVisible(hi > lo);
}
void PlotEditorWidget::play() { m_playback->play(); }
void PlotEditorWidget::pause() { m_playback->pause(); }
void PlotEditorWidget::togglePlay() { m_playback->togglePlay(); }
void PlotEditorWidget::setCurrentTime(double t) { m_playback->setCurrentTime(t); }
void PlotEditorWidget::stepForward() { m_playback->setCurrentTime(m_playback->currentTime() + m_playback->step()); }
void PlotEditorWidget::setLooping(bool looping) { m_playback->setLooping(looping); }
void PlotEditorWidget::setPlaybackRate(double rate) { m_playback->setRate(rate); }
bool PlotEditorWidget::isPlaying() const { return m_playback->isPlaying(); }
bool PlotEditorWidget::isLooping() const { return m_playback->isLooping(); }

// 播放范围按当前样本的 X 首末接线：范围不来自数据，"播放"就没有可扫过的时间轴。
// 样本不足两点（空页/仪表页）时置零宽范围——时间条隐藏，播放头熄灭，命令层据此给原因。
void PlotEditorWidget::syncPlaybackRange()
{
    if (!m_playback)
        return;
    if (m_sampleX.size() < 2)
    {
        m_playback->setRangeAndCurrentTime(0.0, 0.0, 0.0);
    }
    else
    {
        m_playback->setRangeAndCurrentTime(m_sampleX.first(), m_sampleX.last(), m_sampleX.first());
    }
    if (m_timeline)
        m_timeline->setVisible(hasPlaybackRange());
    applyPlayheadToPages();
}

bool PlotEditorWidget::hasPlaybackRange() const
{
    return m_playback && m_playback->rangeMax() > m_playback->rangeMin();
}

void PlotEditorWidget::applyPlayheadToPages()
{
    const double t = m_playback ? m_playback->currentTime() : 0.0;
    const bool active = hasPlaybackRange();
    for (fastplot::Figure *figure : m_pages)
    {
        if (!figure)
            continue;
        for (int i = 0; i < figure->axesCount(); ++i)
        {
            if (fastplot::Axes *axes = figure->axesAt(i))
            {
                axes->setPlayhead(t, active);
                axes->replot();
            }
        }
    }
}

QObject *PlotEditorWidget::playbackEngine() const { return m_playback; }

bool PlotEditorWidget::playheadActive() const
{
    fastplot::Axes *axes = currentAxes();
    return axes && axes->playheadActive();
}

double PlotEditorWidget::playheadTime() const
{
    fastplot::Axes *axes = currentAxes();
    return axes ? axes->playheadX() : 0.0;
}

// ---- 视图撤销（迁入的 ViewState 能力，按页维护视口范围历史）----
void PlotEditorWidget::recordViewState() { recordViewState(currentAxes()); }

void PlotEditorWidget::recordViewState(fastplot::Axes *axes)
{
    const int cur = currentPlotPage();
    if (cur < 0 || cur >= m_viewStates.size() || !axes)
        return;
    ViewState::Range r{axes->viewport().xLower(), axes->viewport().xUpper(), axes->viewport().yLower(),
                       axes->viewport().yUpper()};
    m_viewStates[cur]->record(r);
}

bool PlotEditorWidget::canUndoView() const
{
    const int cur = currentPlotPage();
    return cur >= 0 && cur < m_viewStates.size() && m_viewStates.at(cur)->canUndo();
}

bool PlotEditorWidget::undoViewState()
{
    const int cur = currentPlotPage();
    fastplot::Axes *axes = currentAxes();
    if (cur < 0 || cur >= m_viewStates.size() || !axes)
        return false;
    ViewState::Range r;
    if (!m_viewStates[cur]->takeUndo(&r))
        return false;
    axes->setXRange(r.xLo, r.xHi);
    axes->setYRange(r.yLo, r.yHi);
    axes->replot();
    return true;
}

// ---- 工作区快照撤销：整文档 QJsonObject 栈（对位老 WorkspaceHistory，纯契约内）----
void PlotEditorWidget::pushDocumentUndo()
{
    if (m_documentUndo.size() >= 64)
        m_documentUndo.removeFirst();
    m_documentUndo.append(m_document); // QJsonObject 隐式共享，浅拷贝安全
}

bool PlotEditorWidget::canUndoDocument() const { return !m_documentUndo.isEmpty(); }

bool PlotEditorWidget::undoDocument()
{
    if (m_documentUndo.isEmpty())
        return false;
    m_document = m_documentUndo.takeLast();
    const auto cur = qBound(0, currentPlotPage(), m_document.value(QStringLiteral("pages")).toArray().size() - 1);
    renderDocument(m_document); // 内部 guard 屏蔽重建期事件过滤器
    setCurrentPlotPage(cur);
    markDirty(true);
    return true;
}

// ---- 网格选择弹窗（迁入的 GridPickPopup 能力）----
void PlotEditorWidget::pickGridLayout()
{
    int rows = 1, cols = 1;
    // 从当前页 axes 数反推一个近似规格作为弹窗初值。
    if (fastplot::Figure *figure = currentFigure())
    {
        const int n = figure->axesCount();
        cols = qMax(1, static_cast<int>(qCeil(qSqrt(static_cast<double>(n)))));
        rows = qMax(1, (n + cols - 1) / cols);
    }
    if (execGridPick(m_theme, this, QCursor::pos(), rows, cols, &rows, &cols))
        setGridLayout(rows, cols);
}

// ---- 交互三件套：直接用库组件，parent=Axes 随页析构，不碰老 Interaction ----
void PlotEditorWidget::attachInteractions(fastplot::Axes *axes)
{
    if (!axes)
        return;
    auto *zoomer = new fastplot::Zoomer(axes, axes); // 滚轮缩放 / 右键框选 / 键盘 + - 0 方向键
    auto *panner = new fastplot::Panner(axes, axes); // 左键拖拽平移
    auto *picker = new fastplot::Picker(axes, axes); // 悬停十字光标
    // 本 widget 也过滤 Axes 事件：Ctrl+左键=A/B、Shift+左键=书签、Esc=清 A/B。
    // 后装先跑，修饰键事件先被这里拦下，普通拖拽仍落到 panner/zoomer。
    axes->installEventFilter(this);
    // 三态工具默认值：pan 模式——左键平移，滚轮缩放；放大/缩小工具切到 Zoomer 左键框选。
    panner->setEnabled(m_tool == QStringLiteral("pan"));
    zoomer->setLeftBand(m_tool == QStringLiteral("zoomIn") || m_tool == QStringLiteral("zoomOut"));
    zoomer->setBandZoomOut(m_tool == QStringLiteral("zoomOut"));
    // 悬停读数：Picker 只发数据坐标，格式化/采样在本视图层做。
    QObject::connect(picker, &fastplot::Picker::hovered, this, [this, axes](double x, double, bool valid) {
        refreshReadout(axes, x);
        if (!valid)
            axes->setCursorReadout(0.0, false, false, QString(), {});
        axes->update();
    });
    // 交互式缩放/平移也必须进视图历史：这两个信号在范围已改之后发出，
    // ViewState::record 压的是"变化前"的基线，撤销视图因此能回到拖框前的范围。
    QObject::connect(zoomer, &fastplot::Zoomer::zoomed, this, [this, axes]() { recordViewState(axes); });
    QObject::connect(panner, &fastplot::Panner::panned, this, [this, axes]() { recordViewState(axes); });
    m_interactions.append(InteractionSet{zoomer, panner, picker});
}

bool PlotEditorWidget::eventFilter(QObject *watched, QEvent *event)
{
    // 重建期间旧 Figure 正在析构，currentAxes() 可能指向失效对象，一律放行。
    if (m_rebuilding)
        return QWidget::eventFilter(watched, event);
    // Ctrl+左键：A/B；Shift+左键：时间书签；Esc：清 A/B。
    // 只转给当前 Axes，其它事件交回库组件（Zoomer/Panner/Picker）。
    auto *axes = qobject_cast<fastplot::Axes *>(watched);
    if (!axes || axes != currentAxes())
        return QWidget::eventFilter(watched, event);
    if (event->type() == QEvent::MouseButtonPress)
    {
        auto *m = static_cast<QMouseEvent *>(event);
        if (m->button() == Qt::LeftButton && axes->plotRect().contains(m->pos()))
        {
            if (m->modifiers() & Qt::ControlModifier)
            {
                toggleAB();
                return true;
            }
            if (m->modifiers() & Qt::ShiftModifier)
            {
                addBookmark();
                return true;
            }
        }
    }
    else if (event->type() == QEvent::KeyPress)
    {
        auto *k = static_cast<QKeyEvent *>(event);
        if (k->key() == Qt::Key_Escape && abEnabled())
        {
            toggleAB(); // 已开启则清除
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

// 右键上下文菜单（全 UI 统一机制）：菜单项是视图内部行为（对位老架构 AxesView），
// 组装成 base::IAction[] 交给组合根注入的 handler，经 IContextMenuService 弹
// ContextView widget + ActionBar（基准 getActions() 自定义 delegate 形态），不再各自 QMenu::exec。
void PlotEditorWidget::contextMenuEvent(QContextMenuEvent *event)
{
    if (m_rebuilding)
        return;
    if (!m_contextMenuHandler)
        return; // 未注入 handler 时不弹菜单（由组合根统一装配）

    std::vector<base::IAction> actions;
    auto add = [&actions](const QString &label, std::function<void()> slot, const QString &id) {
        base::IAction a;
        a.id = id;
        a.text = label;
        a.trigger = std::move(slot);
        actions.push_back(std::move(a));
    };
    add(QStringLiteral("A/B 测量"), [this] { toggleAB(); }, QStringLiteral("plot.toggleAB"));
    add(QStringLiteral("时间书签"), [this] { addBookmark(); }, QStringLiteral("plot.addBookmark"));
    add(QStringLiteral("放大"), [this] { zoomIn(); }, QStringLiteral("plot.zoomIn"));
    add(QStringLiteral("缩小"), [this] { zoomOut(); }, QStringLiteral("plot.zoomOut"));
    add(QStringLiteral("自适应"), [this] { autoScale(); }, QStringLiteral("plot.autoScale"));
    add(QStringLiteral("撤销视图"), [this] { undoViewState(); }, QStringLiteral("plot.undoViewState"));
    add(QStringLiteral("网格布局…"), [this] { pickGridLayout(); }, QStringLiteral("plot.pickGridLayout"));
    add(QStringLiteral("左右拆分"), [this] { splitHorizontal(); }, QStringLiteral("plot.splitHorizontal"));
    add(QStringLiteral("上下拆分"), [this] { splitVertical(); }, QStringLiteral("plot.splitVertical"));
    add(QStringLiteral("新建页"), [this] { newPage(); }, QStringLiteral("plot.newPage"));
    add(QStringLiteral("删除页"), [this] { closeCurrentPage(); }, QStringLiteral("plot.closeCurrentPage"));
    m_contextMenuHandler(event->globalPos(), std::move(actions));
}

void PlotEditorWidget::refreshReadout(fastplot::Axes *axes, double x)
{
    if (!axes || axes->curveCount() == 0)
        return;
    QVector<fastplot::Axes::ReadoutRow> rows;
    for (int i = 0; i < axes->curveCount() && rows.size() < 8; ++i)
    {
        const fastplot::Line &line = axes->curveAt(i);
        if (!line.isVisible() || !line.data())
            continue;
        const fastplot::IPlotData *data = line.data();
        qsizetype best = 0;
        auto bestDx = std::numeric_limits<double>::max();
        for (qsizetype j = 0; j < data->size(); ++j)
        {
            const auto dx = std::fabs(data->xAt(j) - x);
            if (dx < bestDx)
            {
                bestDx = dx;
                best = j;
            }
        }
        rows.append({QStringLiteral("曲线 %1").arg(i + 1), QString::number(data->yAt(best), 'g', 6), line.ink()});
    }
    const QString header = QStringLiteral("t = %1 s").arg(x, 0, 'f', 3);
    axes->setCursorReadout(x, true, false, header, rows);
    if (m_cursorTimeCallback)
        m_cursorTimeCallback(x);
}

void PlotEditorWidget::applyAB(fastplot::Axes *axes, double a, double b, bool hasB)
{
    if (!axes)
        return;
    QVector<fastplot::Axes::ReadoutRow> rows;
    bool triangle = false;
    double ayPix = 0.0, byPix = 0.0;
    const double dt = b - a;
    auto sample = [](const fastplot::IPlotData *data, double t, double *out) {
        if (!data || data->size() == 0)
            return false;
        qsizetype best = 0;
        auto bestDx = std::numeric_limits<double>::max();
        for (qsizetype i = 0; i < data->size(); ++i)
        {
            const auto dx = std::fabs(data->xAt(i) - t);
            if (dx < bestDx)
            {
                bestDx = dx;
                best = i;
            }
        }
        *out = data->yAt(best);
        return true;
    };
    for (int i = 0; i < axes->curveCount() && rows.size() < 6; ++i)
    {
        const fastplot::Line &line = axes->curveAt(i);
        if (!line.isVisible() || !line.data())
            continue;
        double va = 0.0, vb = 0.0;
        const bool oka = sample(line.data(), a, &va);
        const bool okb = hasB && sample(line.data(), b, &vb);
        const QString dy = (oka && okb) ? QString::number(vb - va, 'g', 6) : QStringLiteral("--");
        const QString k = (oka && okb && std::fabs(dt) > 1e-12)
                              ? QString::number((vb - va) / dt, 'g', 5) + QStringLiteral("/s")
                              : QStringLiteral("--");
        rows.append({QStringLiteral("曲线 %1").arg(i + 1), QStringLiteral("Δy %1  k %2").arg(dy, k), line.ink()});
        if (!triangle && oka && okb && line.yAxis() == fastplot::AxisSide::Left)
        {
            const QRectF plot = axes->plotRect();
            const double lo = axes->viewport().yLower();
            const double hi = axes->viewport().yUpper();
            if (hi > lo)
            {
                ayPix = plot.bottom() - plot.height() * (va - lo) / (hi - lo);
                byPix = plot.bottom() - plot.height() * (vb - lo) / (hi - lo);
                triangle = true;
            }
        }
    }
    const QString header =
        hasB ? QStringLiteral("Δx = %1 s（时间轴）").arg(dt, 0, 'f', 4) : QStringLiteral("A = %1 s").arg(a, 0, 'f', 4);
    axes->setAB(true, a, b, hasB, header, rows, triangle, ayPix, byPix, 0.0);
}

// ---- 显示组 ----
void PlotEditorWidget::setGridVisible(bool visible)
{
    if (fastplot::Axes *axes = currentAxes())
    {
        axes->setGridVisible(visible);
        axes->replot();
    }
}

void PlotEditorWidget::setBoxVisible(bool visible)
{
    if (fastplot::Axes *axes = currentAxes())
    {
        axes->setBoxVisible(visible);
        axes->replot();
    }
}

void PlotEditorWidget::setLegendVisible(bool visible)
{
    if (fastplot::Axes *axes = currentAxes())
    {
        axes->setLegendVisible(visible);
        axes->replot();
    }
}

// 读回当前 Axes 的真实开关状态：没有活动 Axes 时一律 false（按钮就显示为未勾选）。
bool PlotEditorWidget::gridVisible() const
{
    const fastplot::Axes *axes = currentAxes();
    return axes ? axes->gridVisible() : false;
}

bool PlotEditorWidget::boxVisible() const
{
    const fastplot::Axes *axes = currentAxes();
    return axes ? axes->boxVisible() : false;
}

bool PlotEditorWidget::legendVisible() const
{
    const fastplot::Axes *axes = currentAxes();
    return axes ? axes->legendVisible() : false;
}

void PlotEditorWidget::autoScale()
{
    if (fastplot::Axes *axes = currentAxes())
    {
        axes->autoScale();
        axes->replot();
    }
}

// ---- 交互组：视口导航用 setXRange/setYRange 实现 zoom/pan ----
void PlotEditorWidget::zoomIn()
{
    if (fastplot::Axes *axes = currentAxes())
    {
        const double xc = (axes->viewport().xLower() + axes->viewport().xUpper()) / 2.0;
        const double yc = (axes->viewport().yLower() + axes->viewport().yUpper()) / 2.0;
        const double xr = (axes->viewport().xUpper() - axes->viewport().xLower()) * 0.4;
        const double yr = (axes->viewport().yUpper() - axes->viewport().yLower()) * 0.4;
        axes->setXRange(xc - xr, xc + xr);
        axes->setYRange(yc - yr, yc + yr);
        axes->replot();
        recordViewState(axes); // 范围改完再记：ViewState 压的是"改之前"的基线
    }
}

void PlotEditorWidget::zoomOut()
{
    if (fastplot::Axes *axes = currentAxes())
    {
        const double xc = (axes->viewport().xLower() + axes->viewport().xUpper()) / 2.0;
        const double yc = (axes->viewport().yLower() + axes->viewport().yUpper()) / 2.0;
        const double xr = (axes->viewport().xUpper() - axes->viewport().xLower()) * 0.6;
        const double yr = (axes->viewport().yUpper() - axes->viewport().yLower()) * 0.6;
        axes->setXRange(xc - xr, xc + xr);
        axes->setYRange(yc - yr, yc + yr);
        axes->replot();
        recordViewState(axes);
    }
}

void PlotEditorWidget::resetView()
{
    fastplot::Axes *axes = currentAxes();
    autoScale();
    recordViewState(axes); // 恢复也是一次视图变化，撤销视图可回退到恢复前的范围
}

// ---- 三态工具：pan 走 Panner 左键拖动；zoomIn/zoomOut 交给 Zoomer 左键框选 ----
void PlotEditorWidget::setTool(const QString &tool)
{
    m_tool = tool;
    const bool pan = tool == QStringLiteral("pan");
    const bool zoomOut = tool == QStringLiteral("zoomOut");
    const bool band = tool == QStringLiteral("zoomIn") || zoomOut;
    for (const InteractionSet &set : m_interactions)
    {
        if (set.panner)
            set.panner->setEnabled(pan);
        if (set.zoomer)
        {
            set.zoomer->setLeftBand(band);
            set.zoomer->setBandZoomOut(zoomOut);
        }
    }
}

void PlotEditorWidget::toggleAB()
{
    const int cur = currentPlotPage();
    if (cur < 0 || cur >= m_abStates.size())
        return;
    fastplot::Axes *axes = currentAxes();
    if (!axes)
        return;
    ABState &state = m_abStates[cur];
    if (state.enabled)
    {
        axes->setAB(false, 0, 0, false, QString(), {}, false, 0, 0, 0.0);
        state.enabled = false;
        axes->update();
        return;
    }
    // 以视口中点为中心生成一组 A/B，间距约视窗 10%（对齐老 Ctrl+左键行为）。
    const double lo = axes->viewport().xLower();
    const double hi = axes->viewport().xUpper();
    const double center = axes->cursorReadoutActive() ? axes->cursorReadoutX() : lo;
    const double span = qMax(1e-9, hi - lo) * 0.10;
    state.a = center - span * 0.5;
    state.b = center + span * 0.5;
    state.enabled = true;
    applyAB(axes, state.a, state.b, true);
}

bool PlotEditorWidget::abEnabled() const
{
    const int cur = currentPlotPage();
    return cur >= 0 && cur < m_abStates.size() && m_abStates.at(cur).enabled;
}

void PlotEditorWidget::addBookmark()
{
    const int cur = currentPlotPage();
    fastplot::Axes *axes = currentAxes();
    if (cur < 0 || cur >= m_bookmarks.size() || !axes)
        return;
    double t = axes->cursorReadoutActive() ? axes->cursorReadoutX() : axes->viewport().xLower();
    m_bookmarks[cur].append(QVariantMap{{QStringLiteral("t"), t},
                                        {QStringLiteral("label"), QStringLiteral("t=%1").arg(t, 0, 'f', 3)},
                                        {QStringLiteral("selected"), false}});
    QVector<fastplot::Axes::BookmarkMark> marks;
    for (const QVariant &v : m_bookmarks.at(cur))
    {
        const QVariantMap m = v.toMap();
        marks.append({m.value(QStringLiteral("label")).toString(), m.value(QStringLiteral("t")).toDouble(),
                      m.value(QStringLiteral("label")).toString(), m.value(QStringLiteral("selected")).toBool()});
    }
    axes->setBookmarks(marks);
}

int PlotEditorWidget::bookmarkCount() const
{
    const int cur = currentPlotPage();
    return cur >= 0 && cur < m_bookmarks.size() ? m_bookmarks.at(cur).size() : 0;
}

// ---- 页面组：操作文档 pages[] 后重渲染，脏标记置位 ----
void PlotEditorWidget::newPage()
{
    pushDocumentUndo();
    QJsonArray pages = m_document.value(QStringLiteral("pages")).toArray();
    QJsonObject canvas;
    canvas.insert(QStringLiteral("id"), QStringLiteral("c"));
    canvas.insert(QStringLiteral("viewType"), QStringLiteral("timeseries"));
    canvas.insert(QStringLiteral("title"), QStringLiteral("新画布"));
    QJsonObject root;
    root.insert(QStringLiteral("kind"), QStringLiteral("canvas"));
    root.insert(QStringLiteral("canvas"), canvas);
    QJsonObject page;
    page.insert(QStringLiteral("id"), QStringLiteral("p"));
    page.insert(QStringLiteral("title"), QStringLiteral("页 %1").arg(pages.size() + 1));
    page.insert(QStringLiteral("root"), root);
    pages.append(page);
    m_document.insert(QStringLiteral("pages"), pages);
    renderDocument(m_document);
    setCurrentPlotPage(pages.size() - 1);
    markDirty(true);
}

void PlotEditorWidget::closeCurrentPage()
{
    pushDocumentUndo();
    const int cur = currentPlotPage();
    QJsonArray pages = m_document.value(QStringLiteral("pages")).toArray();
    if (cur < 0 || cur >= pages.size() || pages.size() <= 1)
        return; // 至少保留一页
    pages.removeAt(cur);
    m_document.insert(QStringLiteral("pages"), pages);
    renderDocument(m_document);
    setCurrentPlotPage(qMin(cur, pages.size() - 1));
    markDirty(true);
}

// 布局组改的是文档里的空坐标系数（page.layout.extraAxes），不直接动 Figure：
// Figure 没有删除接口，只有把文档改了再整页重渲染，增删才落盘、重开还在。
static int pageCanvasCountOf(const QJsonObject &doc, int pageIndex)
{
    const QJsonArray pages = doc.value(QStringLiteral("pages")).toArray();
    if (pageIndex < 0 || pageIndex >= pages.size())
        return 0;
    const QJsonObject root = pages.at(pageIndex).toObject().value(QStringLiteral("root")).toObject();
    if (root.value(QStringLiteral("kind")).toString() == QStringLiteral("canvas"))
        return 1;
    int count = 0;
    for (const QJsonValue &child : root.value(QStringLiteral("children")).toArray())
        if (child.toObject().value(QStringLiteral("kind")).toString() == QStringLiteral("canvas"))
            ++count;
    return count;
}

// 写回当前页的 extraAxes；clamp 到 0 以上（数据画布自己已占格子）。
void PlotEditorWidget::setExtraAxesForPage(int pageIndex, int extraAxes)
{
    QJsonArray pages = m_document.value(QStringLiteral("pages")).toArray();
    if (pageIndex < 0 || pageIndex >= pages.size())
        return;
    QJsonObject page = pages.at(pageIndex).toObject();
    QJsonObject layout = page.value(QStringLiteral("layout")).toObject();
    const int next = qMax(0, extraAxes);
    if (layout.value(QStringLiteral("extraAxes")).toInt(0) == next)
        return;
    pushDocumentUndo();
    layout.insert(QStringLiteral("extraAxes"), next);
    page.insert(QStringLiteral("layout"), layout);
    pages.replace(pageIndex, page);
    m_document.insert(QStringLiteral("pages"), pages);
    renderDocument(m_document);
    setCurrentPlotPage(pageIndex);
    markDirty(true);
}

void PlotEditorWidget::addAxes()
{
    const int cur = currentPlotPage();
    if (cur < 0)
        return;
    const int extra = m_document.value(QStringLiteral("pages"))
                          .toArray()
                          .at(cur)
                          .toObject()
                          .value(QStringLiteral("layout"))
                          .toObject()
                          .value(QStringLiteral("extraAxes"))
                          .toInt(0);
    setExtraAxesForPage(cur, qMax(0, extra) + 1);
}

void PlotEditorWidget::removeAxes()
{
    const int cur = currentPlotPage();
    if (cur < 0)
        return;
    const int extra = m_document.value(QStringLiteral("pages"))
                          .toArray()
                          .at(cur)
                          .toObject()
                          .value(QStringLiteral("layout"))
                          .toObject()
                          .value(QStringLiteral("extraAxes"))
                          .toInt(0);
    if (extra <= 0)
        return; // 数据画布占的格子不由布局组删除
    setExtraAxesForPage(cur, extra - 1);
}

void PlotEditorWidget::setGridLayout(int rows, int cols)
{
    const int cur = currentPlotPage();
    if (cur < 0)
        return;
    // 整页划分成 rows×cols：数据画布先占格，差额由 extraAxes 补。
    setExtraAxesForPage(cur, rows * cols - pageCanvasCountOf(m_document, cur));
}

int PlotEditorWidget::axesCount() const
{
    fastplot::Figure *figure = currentFigure();
    return figure ? figure->axesCount() : 0;
}

void PlotEditorWidget::splitHorizontal()
{
    // 左右拆分：把当前页补到 2 列，每个坐标系占一列。
    setGridLayout(1, 2);
    markDirty(true);
}

void PlotEditorWidget::splitVertical()
{
    // 上下拆分：把当前页补到 2 行，每个坐标系占一行。
    setGridLayout(2, 1);
    markDirty(true);
}

// ---- 图表类型组：改当前页 canvas 的 viewType 并重渲染 ----
void PlotEditorWidget::setChartType(const QString &kind)
{
    pushDocumentUndo();
    const int cur = currentPlotPage();
    QJsonArray pages = m_document.value(QStringLiteral("pages")).toArray();
    if (cur < 0 || cur >= pages.size() || kind.isEmpty())
        return;
    QJsonObject page = pages.at(cur).toObject();
    QJsonObject root = page.value(QStringLiteral("root")).toObject();
    QJsonObject canvas = root.value(QStringLiteral("canvas")).toObject();
    canvas.insert(QStringLiteral("viewType"), kind);
    root.insert(QStringLiteral("canvas"), canvas);
    page.insert(QStringLiteral("root"), root);
    pages.replace(cur, page);
    m_document.insert(QStringLiteral("pages"), pages);
    renderDocument(m_document);
    setCurrentPlotPage(cur);
    markDirty(true);
}

// ---- 导出组：fastplot 原生导出 ----
bool PlotEditorWidget::exportPng(const QString &path)
{
    fastplot::Axes *axes = currentAxes();
    return axes && axes->exportPng(path);
}

bool PlotEditorWidget::exportCsv(const QString &path)
{
    fastplot::Axes *axes = currentAxes();
    return axes && axes->exportCsv(path);
}

bool PlotEditorWidget::screenshot(const QString &path)
{
    // 截图 = 原样抓当前画布（悬停读数、A-B 浮层等在画则拍下来）；
    // 要清干净出图用 exportPng，两者语义不同不共用实现。
    fastplot::Axes *axes = currentAxes();
    return axes && axes->grabImage().save(path);
}

bool PlotEditorWidget::isInstrumentType(const QString &viewType)
{
    static const QStringList kInstrumentTypes = {
        QStringLiteral("horizon"), QStringLiteral("attitude"),  QStringLiteral("compass"),
        QStringLiteral("gauge"),   QStringLiteral("bar"),       QStringLiteral("histogram"),
        QStringLiteral("fft"),     QStringLiteral("traj3d"),    QStringLiteral("map"),
        QStringLiteral("track"),   QStringLiteral("surface3d"), QStringLiteral("waterfall"),
    };
    return kInstrumentTypes.contains(viewType);
}

void PlotEditorWidget::renderView(fastplot::Figure *figure, const QJsonObject &canvas, int index, int gridRows,
                                  int gridCols, int cell)
{
    if (!figure)
        return;
    const QString viewType = canvas.value(QStringLiteral("viewType")).toString();
    const QString title = canvas.value(QStringLiteral("title")).toString();
    const QColor ink = m_theme ? m_theme->color(QStringLiteral("charts.foreground")) : QColor(0x4f, 0xc3, 0xff);
    const QColor bg = m_theme ? m_theme->color(QStringLiteral("editor.background")) : QColor(0x10, 0x16, 0x1c);

    if (!isInstrumentType(viewType))
    {
        // 坐标系类：timeseries / xy / scatter（都走 Axes+Line）。
        // 单格直接复用 Figure 构造时建好的那个 Axes；多格必须走 subplot 才会进网格布局。
        fastplot::Axes *axes = (gridRows * gridCols <= 1 && figure->primaryView() == nullptr && figure->axesCount() > 0)
                                   ? figure->axes()
                                   : figure->subplot(gridRows, gridCols, cell);
        figure->setPrimaryView(nullptr);
        renderCanvas(axes, canvas, index);
        attachInteractions(axes);
        return;
    }

    // 仪表类：优先用 resolveSamples 取真实/演示数据，装进对应 Instrument 组件。
    auto pushData = [this](const double *x, const double *y, qsizetype n) -> const fastplot::ArrayData * {
        m_instrumentData.push_back(fastplot::ArrayData(x, y, n, static_cast<quint64>(m_instrumentData.size()) + 1));
        return &m_instrumentData.back();
    };
    auto pushXY = [this, &pushData](const QVector<double> &x, const QVector<double> &y) {
        // ArrayData 只存裸指针。调用方的 y（如 traj3d 的 z、map 的 lat、waterfall 的 row）
        // 常是栈上临时数组，直接取 constData 会在 renderView 返回后悬空。复制到成员 deque
        // 持有到下次 renderDocument；deque 尾部追加不搬动已有元素，constData 指针稳定。
        m_instrumentVectors.push_back(x);
        m_instrumentVectors.push_back(y);
        const auto *xp = m_instrumentVectors[m_instrumentVectors.size() - 2].constData();
        const auto *yp = m_instrumentVectors.back().constData();
        return pushData(xp, yp, m_instrumentVectors[m_instrumentVectors.size() - 2].size());
    };
    // 仪表只吃一条序列：取首条通道（多通道画布下仪表不叠画，语义上就是"看一个量"）。
    const QVector<SampleRef> sampleList = resolveSamples(canvas);
    const SampleRef sample = sampleList.isEmpty() ? SampleRef{} : sampleList.first();
    const fastplot::ArrayData *curve = pushData(sample.x, sample.y, sample.n);

    fastplot::Instrument *instrument = nullptr;
    if (viewType == QStringLiteral("horizon") || viewType == QStringLiteral("attitude"))
    {
        auto *w = new fastplot::AttitudeIndicator(figure);
        w->setRollPitch(m_sampleY.last(), m_sampleY.first() * 5.0);
        instrument = w;
    }
    else if (viewType == QStringLiteral("compass"))
    {
        auto *w = new fastplot::CompassRose(figure);
        w->setHeading(qBound(0.0, m_sampleX.last() * 36.0, 360.0));
        instrument = w;
    }
    else if (viewType == QStringLiteral("gauge"))
    {
        auto *w = new fastplot::DialGauge(figure);
        w->setTitle(title.isEmpty() ? QStringLiteral("数值") : title);
        w->setRange(-1.0, 1.0);
        w->setValue(m_sampleY.last());
        instrument = w;
    }
    else if (viewType == QStringLiteral("bar"))
    {
        auto *w = new fastplot::Bar(figure);
        QStringList labels;
        QVector<double> values;
        for (qsizetype i = 0; i < 6; ++i)
        {
            labels << QStringLiteral("C%1").arg(i + 1);
            values << m_sampleY.at((i * 10) % m_sampleY.size());
        }
        w->setBars(labels, values);
        instrument = w;
    }
    else if (viewType == QStringLiteral("histogram"))
    {
        auto *w = new fastplot::Histogram(figure);
        w->setData(curve);
        w->setBins(12);
        instrument = w;
    }
    else if (viewType == QStringLiteral("fft"))
    {
        auto *w = new fastplot::Spectrum(figure);
        w->setSampleDt(m_sampleX.size() > 1 ? (m_sampleX.at(1) - m_sampleX.at(0)) : 1.0);
        w->setData(curve);
        instrument = w;
    }
    else if (viewType == QStringLiteral("traj3d"))
    {
        auto *w = new fastplot::Trajectory3D(figure);
        // x=时间、y=sin、z=cos，凑一条演示 3D 轨迹。
        QVector<double> z(m_sampleY.size());
        for (int i = 0; i < z.size(); ++i)
            z[i] = qCos(m_sampleX.at(i));
        const auto *zc = pushXY(m_sampleX, z);
        const auto *yc = pushXY(m_sampleX, m_sampleY);
        w->setTracks(yc, yc, zc);
        instrument = w;
    }
    else if (viewType == QStringLiteral("map") || viewType == QStringLiteral("track"))
    {
        auto *w = new fastplot::TrackPlot(figure);
        // 演示经纬度：用 sin/cos 画一个近似圆的轨迹。
        QVector<double> lat(m_sampleY.size());
        for (int i = 0; i < lat.size(); ++i)
            lat[i] = qCos(m_sampleX.at(i));
        const auto *latc = pushXY(m_sampleX, lat);
        const auto *lonc = pushXY(m_sampleX, m_sampleY);
        w->setTrack(lonc, latc);
        instrument = w;
    }
    else if (viewType == QStringLiteral("surface3d") || viewType == QStringLiteral("waterfall"))
    {
        auto *w = new fastplot::WaterfallPlot(figure);
        QVector<const fastplot::IPlotData *> series;
        QVector<QColor> colors;
        for (int k = 0; k < 4; ++k)
        {
            QVector<double> row(m_sampleY.size());
            for (int i = 0; i < row.size(); ++i)
                row[i] = qSin(m_sampleX.at(i) + k * 0.5);
            series.append(pushXY(m_sampleX, row));
            colors.append(QColor::fromHsvF(k / 4.0, 0.7, 0.9));
        }
        w->setSeries(series, colors);
        instrument = w;
    }

    if (instrument)
    {
        instrument->setBackground(bg);
        instrument->setInk(ink);
        figure->setPrimaryView(instrument);
    }
}

QVector<PlotEditorWidget::SampleRef> PlotEditorWidget::resolveSamples(const QJsonObject &canvas)
{
    // 契约内数据接入：canvas 声明 datasetOrigin + channels，宿主注入 provider 后取真实通道。
    // 每条通道一条曲线：多通道画布不再只画第一条。
    const QString origin = canvas.value(QStringLiteral("datasetOrigin")).toString();
    const QJsonArray channels = canvas.value(QStringLiteral("channels")).toArray();
    if (m_dataProvider && !origin.isEmpty() && !channels.isEmpty())
    {
        QVector<SampleRef> resolved;
        resolved.reserve(channels.size());
        for (const QJsonValue &channel : channels)
        {
            const QString qualified = channel.toString();
            if (qualified.isEmpty())
                continue;
            const int dot = qualified.indexOf(QLatin1Char('.'));
            const QString table = dot > 0 ? qualified.left(dot) : qualified;
            const QString column = dot > 0 ? qualified.mid(dot + 1) : QString();
            ChannelData data = m_dataProvider(origin, table, column);
            if (!data.valid())
                continue;
            m_realData.push_back(std::move(data));
            const ChannelData &held = m_realData.back();
            resolved.push_back({held.time.constData(), held.value.constData(), held.time.size(), qualified});
        }
        if (!resolved.isEmpty())
            return resolved;
    }
    return {{m_sampleX.constData(), m_sampleY.constData(), m_sampleX.size(), QStringLiteral("曲线 1")}};
}

void PlotEditorWidget::renderCanvas(fastplot::Axes *axes, const QJsonObject &canvas, int index)
{
    if (!axes)
        return;
    const QString title = canvas.value(QStringLiteral("title")).toString();
    axes->setTitle(title.isEmpty() ? QStringLiteral("画布 %1").arg(index + 1) : title);
    axes->setGridVisible(true);
    axes->setBoxVisible(true);
    pushSemanticColors(axes); // 新建 Axes 也要注入（构造期 applyTheme 早于 loadFrom）

    axes->clearCurves();
    const QColor ink = m_theme ? m_theme->color(QStringLiteral("charts.foreground")) : QColor(0x4f, 0xc3, 0xff);
    const QVector<SampleRef> samples = resolveSamples(canvas);
    // 一个 canvas 可以声明多条通道：逐条建曲线，名字取通道限定名（图例按 name 出块）。
    for (int curveIndex = 0; curveIndex < samples.size(); ++curveIndex)
    {
        const SampleRef &s = samples.at(curveIndex);
        m_curveData.push_back(fastplot::ArrayData(
            s.x, s.y, s.n, static_cast<quint64>(index) * 1000ULL + static_cast<quint64>(curveIndex)));
        // 取回引用而非下标：deque 尾部追加不搬动已有元素，引用在整个文档生命周期稳定。
        // 曲线必须带名字：Legend 只画 name 非空的 artist，空名曲线会让"图例"开关
        // 只翻状态、画布上不出图例块。
        fastplot::Line line = fastplot::Line::fromData(&m_curveData.back(), ink, 1.6);
        line.setName(s.name.isEmpty() ? QStringLiteral("曲线 %1").arg(curveIndex + 1) : s.name);
        axes->plot(line);
    }
    axes->autoScale();
}

bool PlotEditorWidget::dirty() const { return m_dirty; }

bool PlotEditorWidget::save() { return writeTo(m_ref.resource); }

bool PlotEditorWidget::saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    if (!writeTo(ref.resource))
        return false;
    m_ref = ref;
    markDirty(false);
    return true;
}

bool PlotEditorWidget::writeTo(const QString &path)
{
    // 只写真实文件资源。untitled:/N.psplot 这类 scheme 资源没有磁盘位置（对位基准
    // Schemas.untitled 不能就地保存，必须先另存为），拦住它，不把假路径当文件写。
    if (path.isEmpty() || path.startsWith(QStringLiteral("untitled:")))
        return false;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    file.write(QJsonDocument(m_document).toJson(QJsonDocument::Indented));
    markDirty(false);
    return true;
}

void PlotEditorWidget::loadFrom(const QString &path)
{
    QFile file(path);
    QByteArray content;
    if (file.open(QIODevice::ReadOnly))
        content = file.readAll();
    if (content.isEmpty())
        m_document = defaultDocument();
    else
    {
        QJsonParseError parseError;
        const QJsonDocument parsed = QJsonDocument::fromJson(content, &parseError);
        if (parseError.error == QJsonParseError::NoError && parsed.isObject())
            m_document = parsed.object();
        else
            m_document = defaultDocument(); // 损坏文件回落到默认文档，不让绘图页崩掉
    }
    renderDocument(m_document);
    markDirty(false);
}

} // namespace nextpilot::plotscope::plot

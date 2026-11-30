#include "fastplot/Zoomer.h"

#include "fastplot/Axes.h"
#include "fastplot/Viewport.h"

#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPointer>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <limits>

namespace nextpilot::plotscope::fastplot {
namespace {
// 深缩放 X 轴下限（对标 PJ4 ulpAwareMinTimeXWidthSec + 折叠边 nudge）。
// 我们的时间真值是相对首帧的整数 ns（Dataset::TimeNs），绘图副本是相对秒；
// 1ns = 1e-9s 是语义最小可分辨宽度，另按中心值的 double ULP 兜底（相对秒
// 值域小、ULP≈0.002ns，通常不触发，但保留 PJ4 的 ULP 语义以防值域增大）。
// 当 hi-lo 小于下限：以 center 为中心撑开；完全相等时两边各 nudge 半格。
void clampMinTimeXWidth(double &lo, double &hi)
{
    const double center = (lo + hi) * 0.5;
    const double ulp =
        std::nextafter(std::fabs(center) + 1.0, std::numeric_limits<double>::infinity()) - (std::fabs(center) + 1.0);
    const double minWidth = std::max(1e-9, ulp * 2.0); // 1ns 或 2 ULP，取大者
    if (hi > lo && (hi - lo) >= minWidth)
        return;
    const double half = minWidth * 0.5;
    lo = center - half;
    hi = center + half;
}

// 应用级 X/Y 键监听（对标 PJ4 PlotMagnifier::AxisZoomKeys，第3仗 3c / E-3）：
// 键盘焦点与悬浮画布可能不一致，按住的单轴缩放键必须归属应用而非某个画布。
// X 或 Y 无修饰键按下时，滚轮缩放只作用于该轴；两键同按/都没按走修饰键回落。
// 每个应用一份，随事件循环自动消亡（QPointer 防重入）；过滤返回 false，
// 文本输入与快捷键照常收到按键。
class AxisZoomKeys : public QObject
{
public:
    explicit AxisZoomKeys(QObject *parent) : QObject(parent) {}

    bool xDown() const { return m_xDown; }
    bool yDown() const { return m_yDown; }

protected:
    bool eventFilter(QObject *, QEvent *event) override
    {
        if (event->type() == QEvent::ApplicationDeactivate)
        {
            m_xDown = m_yDown = false;
        }
        else if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)
        {
            const auto *key = static_cast<QKeyEvent *>(event);
            if (!key->isAutoRepeat())
            {
                const bool down = event->type() == QEvent::KeyPress && key->modifiers() == Qt::NoModifier;
                if (key->key() == Qt::Key_X)
                    m_xDown = down;
                else if (key->key() == Qt::Key_Y)
                    m_yDown = down;
            }
        }
        return false;
    }

private:
    bool m_xDown = false;
    bool m_yDown = false;
};

AxisZoomKeys &axisZoomKeys()
{
    static QPointer<AxisZoomKeys> keys;
    if (keys.isNull())
    {
        auto *app = QCoreApplication::instance();
        keys = new AxisZoomKeys(app);
        if (app)
            app->installEventFilter(keys);
    }
    return *keys;
}
} // namespace

Zoomer::Zoomer(Axes *plot, QObject *parent) : QObject(parent), m_plot(plot)
{
    if (m_plot)
    {
        m_plot->setFocusPolicy(Qt::StrongFocus);
        m_plot->installEventFilter(this);
        // 应用级 X/Y 键监听在此确保安装（对齐 PJ4）：滚轮处理时才装会漏掉
        // 先于首个滚轮到来的按键（安装顺序"后装先跑"，晚装的也在先按键之后）。
        axisZoomKeys();
        // 复位基准 = 接手时的视口（"回到全量视图"）。
        const Viewport &vp = m_plot->viewport();
        m_home = QRectF(QPointF(vp.xLower(), vp.yLower()), QPointF(vp.xUpper(), vp.yUpper()));
    }
}

void Zoomer::setHomeRange(const QRectF &dataRange) { m_home = dataRange; }

void Zoomer::resetZoom()
{
    if (!m_plot || m_home.isNull())
        return;
    m_plot->setXRange(m_home.left(), m_home.right());
    m_plot->setYRange(m_home.top(), m_home.bottom());
    Q_EMIT zoomed();
}

void Zoomer::zoomBy(double factor, const QPointF &anchorPixel) { zoomBy(factor, factor, anchorPixel); }

void Zoomer::zoomBy(double factorX, double factorY, const QPointF &anchorPixel)
{
    if (!m_plot)
        return;
    const Viewport &vp = m_plot->viewport();
    const double ax = vp.pixelToX(anchorPixel.x());
    const double ay = vp.pixelToY(anchorPixel.y());

    // 锚点不动：缩放前后 anchor 的数据坐标与像素位置都不变。
    double nx0 = ax - (ax - vp.xLower()) * factorX;
    double nx1 = ax + (vp.xUpper() - ax) * factorX;
    clampMinTimeXWidth(nx0, nx1);
    m_plot->setXRange(nx0, nx1);
    m_plot->setYRange(ay - (ay - vp.yLower()) * factorY, ay + (vp.yUpper() - ay) * factorY);
    Q_EMIT zoomed();
}

void Zoomer::zoomToPixels(const QRect &pixels)
{
    if (!m_plot)
        return;
    const QRect r = pixels.normalized();
    if (r.width() < 4 || r.height() < 4)
        return;
    const Viewport &vp = m_plot->viewport();
    const double x0 = vp.pixelToX(r.left());
    const double x1 = vp.pixelToX(r.right());
    // y 向上：顶边是上限，底边是下限。
    const double y0 = vp.pixelToY(r.bottom());
    const double y1 = vp.pixelToY(r.top());
    m_plot->setRubberBand(QRect());
    double cx0 = x0, cx1 = x1;
    clampMinTimeXWidth(cx0, cx1);
    m_plot->setXRange(cx0, cx1);
    m_plot->setYRange(y0, y1);
    Q_EMIT zoomed();
}

bool Zoomer::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_plot || !m_plot)
        return QObject::eventFilter(watched, event);

    switch (event->type())
    {
        case QEvent::Wheel: {
            auto *w = static_cast<QWheelEvent *>(event);
            // Alt+滚轮保留给图例字号，吞掉但不做视图缩放。
            if (w->modifiers() & Qt::AltModifier)
                return true;
            // 滚轮一格 120；上滚放大。优先级：应用级 X/Y 键（E-3）> Shift/Ctrl 修饰键。
            const double factor = std::pow(1.2, -w->angleDelta().y() / 120.0);
            bool xOnly = w->modifiers() & Qt::ShiftModifier;
            bool yOnly = w->modifiers() & Qt::ControlModifier;
            {
                const AxisZoomKeys &keys = axisZoomKeys();
                if (keys.xDown() != keys.yDown()) // 两键同按 = 双轴，回落修饰键语义
                {
                    xOnly = keys.xDown();
                    yOnly = keys.yDown();
                }
            }
            if (xOnly)
                zoomBy(factor, 1.0, w->position());
            else if (yOnly)
                zoomBy(1.0, factor, w->position());
            else
                zoomBy(factor, w->position());
            return true;
        }
        case QEvent::MouseButtonPress: {
            auto *m = static_cast<QMouseEvent *>(event);
            // 右键 / 中键框选；左键在「放大/缩小工具」模式下也框选（m_leftBand）。
            const bool bandButton = m->button() == Qt::RightButton || m->button() == Qt::MiddleButton ||
                                    (m_leftBand && m->button() == Qt::LeftButton);
            if (bandButton)
            {
                if (!m_plot->plotRect().contains(m->pos()))
                    return false;
                m_banding = true;
                m_press = m->pos();
                m_plot->setRubberBand(QRect(m_press, m_press));
                return true;
            }
            return false;
        }
        case QEvent::MouseMove: {
            auto *m = static_cast<QMouseEvent *>(event);
            if (!m_banding)
                return false;
            m_plot->setRubberBand(QRect(m_press, m->pos()).normalized());
            return true;
        }
        case QEvent::MouseButtonRelease: {
            auto *m = static_cast<QMouseEvent *>(event);
            if (!m_banding)
                return false;
            m_banding = false;
            const QRect band(m_press, m->pos());
            m_plot->setRubberBand(QRect());
            if (m_bandZoomOut)
            {
                // 缩小工具：以框选中心为锚点缩小固定倍数（框越大缩得越多）。
                const QRect r = band.normalized();
                const double span = qMax(r.width(), 1);
                const double factor = qBound(1.2, 1.0 + span / 120.0, 4.0);
                const QPointF center = r.center();
                zoomBy(factor, center);
            }
            else
            {
                zoomToPixels(band);
            }
            return true;
        }
        case QEvent::KeyPress: {
            auto *k = static_cast<QKeyEvent *>(event);
            const QPointF center(m_plot->plotRect().center());
            const double panStep = 0.1;
            const Viewport &vp = m_plot->viewport();
            const double dx = (vp.xUpper() - vp.xLower()) * panStep;
            const double dy = (vp.yUpper() - vp.yLower()) * panStep;
            switch (k->key())
            {
                case Qt::Key_Plus:
                case Qt::Key_Equal: zoomBy(1.0 / 1.25, center); return true;
                case Qt::Key_Minus: zoomBy(1.25, center); return true;
                case Qt::Key_0:
                case Qt::Key_Home: resetZoom(); return true;
                case Qt::Key_Left:
                    m_plot->setXRange(vp.xLower() - dx, vp.xUpper() - dx);
                    Q_EMIT zoomed();
                    return true;
                case Qt::Key_Right:
                    m_plot->setXRange(vp.xLower() + dx, vp.xUpper() + dx);
                    Q_EMIT zoomed();
                    return true;
                case Qt::Key_Up:
                    m_plot->setYRange(vp.yLower() + dy, vp.yUpper() + dy);
                    Q_EMIT zoomed();
                    return true;
                case Qt::Key_Down:
                    m_plot->setYRange(vp.yLower() - dy, vp.yUpper() - dy);
                    Q_EMIT zoomed();
                    return true;
                default: return false;
            }
        }
        default: break;
    }
    return QObject::eventFilter(watched, event);
}

} // namespace nextpilot::plotscope::fastplot

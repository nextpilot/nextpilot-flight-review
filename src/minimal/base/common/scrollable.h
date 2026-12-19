#pragma once

// 对位 VSCode `src/vs/base/common/scrollable.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `ScrollbarVisibility`（:9）、`ScrollEvent`（:15）、`ScrollState`（:46）、
// `IScrollDimensions`/`INewScrollDimensions`/`IScrollPosition`/`ISmoothScrollPosition`/
// `INewScrollPosition`（:193-230）、`IScrollableOptions`（:232）、`Scrollable`（:250）、
// `SmoothScrollingUpdate`（:399）、`SmoothScrollingOperation`（:416）、`easeInCubic`/`easeOutCubic`（:492）。
//
// 语言映射：
//   - `readonly width: number` 这类公开只读属性 → 同名无参方法（`width()`），仓库既定承载口径；
//     `interface` 里的同名字段 → 纯虚访问器，`ScrollState` 一次 override 同时满足三个接口的同名方法。
//   - `_scrollStateBrand` / `_scrollableBrand` 是 TS 名义类型标记（运行期无值）→ 不承载，头注记录。
//   - `number | undefined` → `std::optional<double>`；`number | null` → `std::unique_ptr`。
//   - `IAnimation = (completion: number) => number` → `std::function<double(double)>`，不新增命名类型。
//   - `_register(...)` → `Disposable::registerDisposable(...)`；`Emitter.event` → `Emitter::event()`。
//   - `Date.now()` → `QDateTime::currentMSecsSinceEpoch()`（毫秒，与基准同单位）。

#include "base/common/event.h"
#include "base/common/lifecycle.h"

#include <QDateTime>

#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位 scrollable.ts:9 ScrollbarVisibility（基准 const enum，数值内联保留）。
enum class ScrollbarVisibility
{
    Auto = 1,
    Hidden = 2,
    Visible = 3
};

// 对位 scrollable.ts:15 ScrollEvent：一次滚动状态变化的完整快照。
struct ScrollEvent
{
    bool inSmoothScrolling = false;

    int oldWidth = 0;
    int oldScrollWidth = 0;
    int oldScrollLeft = 0;

    int width = 0;
    int scrollWidth = 0;
    int scrollLeft = 0;

    int oldHeight = 0;
    int oldScrollHeight = 0;
    int oldScrollTop = 0;

    int height = 0;
    int scrollHeight = 0;
    int scrollTop = 0;

    bool widthChanged = false;
    bool scrollWidthChanged = false;
    bool scrollLeftChanged = false;

    bool heightChanged = false;
    bool scrollHeightChanged = false;
    bool scrollTopChanged = false;
};

// 对位 scrollable.ts:181 IScrollDimensions。
struct IScrollDimensions
{
    virtual ~IScrollDimensions() = default;
    virtual int width() const = 0;
    virtual int scrollWidth() const = 0;
    virtual int height() const = 0;
    virtual int scrollHeight() const = 0;
};

// 对位 scrollable.ts:187 INewScrollDimensions：只带要更新的维度。
struct INewScrollDimensions
{
    std::optional<int> width;
    std::optional<int> scrollWidth;
    std::optional<int> height;
    std::optional<int> scrollHeight;
};

// 对位 scrollable.ts:194 IScrollPosition。
struct IScrollPosition
{
    virtual ~IScrollPosition() = default;
    virtual int scrollLeft() const = 0;
    virtual int scrollTop() const = 0;
};

// 对位 scrollable.ts:198 ISmoothScrollPosition：滚动位置 + 视口尺寸。
struct ISmoothScrollPosition
{
    virtual ~ISmoothScrollPosition() = default;
    virtual int scrollLeft() const = 0;
    virtual int scrollTop() const = 0;
    virtual int width() const = 0;
    virtual int height() const = 0;
};

// 对位 scrollable.ts:205 INewScrollPosition：只带要更新的位置。
struct INewScrollPosition
{
    std::optional<int> scrollLeft;
    std::optional<int> scrollTop;
};

// 对位 scrollable.ts:43 ScrollState：校验并夹紧后的滚动状态快照（不可变值对象）。
class ScrollState : public IScrollDimensions, public IScrollPosition, public ISmoothScrollPosition
{
public:
    ScrollState(bool forceIntegerValues, int width, int scrollWidth, int scrollLeft, int height, int scrollHeight,
                int scrollTop)
        : rawScrollLeft(scrollLeft), rawScrollTop(scrollTop), _forceIntegerValues(forceIntegerValues)
    {
        if (forceIntegerValues)
        {
            // 基准 `value | 0`：截断为 32 位整数
            width = static_cast<int>(width);
            scrollWidth = static_cast<int>(scrollWidth);
            scrollLeft = static_cast<int>(scrollLeft);
            height = static_cast<int>(height);
            scrollHeight = static_cast<int>(scrollHeight);
            scrollTop = static_cast<int>(scrollTop);
        }

        if (width < 0)
        {
            width = 0;
        }
        if (scrollLeft + width > scrollWidth)
        {
            scrollLeft = scrollWidth - width;
        }
        if (scrollLeft < 0)
        {
            scrollLeft = 0;
        }

        if (height < 0)
        {
            height = 0;
        }
        if (scrollTop + height > scrollHeight)
        {
            scrollTop = scrollHeight - height;
        }
        if (scrollTop < 0)
        {
            scrollTop = 0;
        }

        _width = width;
        _scrollWidth = scrollWidth;
        _scrollLeft = scrollLeft;
        _height = height;
        _scrollHeight = scrollHeight;
        _scrollTop = scrollTop;
    }

    // 校验前的原始值（基准 readonly；C++ 为保证 ScrollState 可赋值不加 const）。
    int rawScrollLeft;
    int rawScrollTop;

    int width() const override { return _width; }
    int scrollWidth() const override { return _scrollWidth; }
    int scrollLeft() const override { return _scrollLeft; }
    int height() const override { return _height; }
    int scrollHeight() const override { return _scrollHeight; }
    int scrollTop() const override { return _scrollTop; }

    bool equals(const ScrollState &other) const
    {
        return rawScrollLeft == other.rawScrollLeft && rawScrollTop == other.rawScrollTop && _width == other._width &&
               _scrollWidth == other._scrollWidth && _scrollLeft == other._scrollLeft && _height == other._height &&
               _scrollHeight == other._scrollHeight && _scrollTop == other._scrollTop;
    }

    ScrollState withScrollDimensions(const INewScrollDimensions &update, bool useRawScrollPositions) const
    {
        return ScrollState(
            _forceIntegerValues, update.width.value_or(_width), update.scrollWidth.value_or(_scrollWidth),
            useRawScrollPositions ? rawScrollLeft : _scrollLeft, update.height.value_or(_height),
            update.scrollHeight.value_or(_scrollHeight), useRawScrollPositions ? rawScrollTop : _scrollTop);
    }

    ScrollState withScrollPosition(const INewScrollPosition &update) const
    {
        return ScrollState(_forceIntegerValues, _width, _scrollWidth, update.scrollLeft.value_or(rawScrollLeft),
                           _height, _scrollHeight, update.scrollTop.value_or(rawScrollTop));
    }

    ScrollEvent createScrollEvent(const ScrollState &previous, bool inSmoothScrolling) const
    {
        const bool widthChanged = (_width != previous._width);
        const bool scrollWidthChanged = (_scrollWidth != previous._scrollWidth);
        const bool scrollLeftChanged = (_scrollLeft != previous._scrollLeft);

        const bool heightChanged = (_height != previous._height);
        const bool scrollHeightChanged = (_scrollHeight != previous._scrollHeight);
        const bool scrollTopChanged = (_scrollTop != previous._scrollTop);

        ScrollEvent event;
        event.inSmoothScrolling = inSmoothScrolling;
        event.oldWidth = previous._width;
        event.oldScrollWidth = previous._scrollWidth;
        event.oldScrollLeft = previous._scrollLeft;

        event.width = _width;
        event.scrollWidth = _scrollWidth;
        event.scrollLeft = _scrollLeft;

        event.oldHeight = previous._height;
        event.oldScrollHeight = previous._scrollHeight;
        event.oldScrollTop = previous._scrollTop;

        event.height = _height;
        event.scrollHeight = _scrollHeight;
        event.scrollTop = _scrollTop;

        event.widthChanged = widthChanged;
        event.scrollWidthChanged = scrollWidthChanged;
        event.scrollLeftChanged = scrollLeftChanged;

        event.heightChanged = heightChanged;
        event.scrollHeightChanged = scrollHeightChanged;
        event.scrollTopChanged = scrollTopChanged;
        return event;
    }

private:
    // 基准公开只读字段 width/scrollWidth/... 由同名访问器承载，存储落在这里。
    bool _forceIntegerValues;
    int _width = 0;
    int _scrollWidth = 0;
    int _scrollLeft = 0;
    int _height = 0;
    int _scrollHeight = 0;
    int _scrollTop = 0;
};

// 对位 scrollable.ts:399 SmoothScrollingUpdate：一次动画帧产出的位置与是否结束。
struct SmoothScrollingUpdate
{
    int scrollLeft = 0;
    int scrollTop = 0;
    bool isDone = false;

    SmoothScrollingUpdate(int scrollLeft, int scrollTop, bool isDone)
        : scrollLeft(scrollLeft), scrollTop(scrollTop), isDone(isDone)
    {
    }
};

// 基准 TS 函数声明提升，C++ 在同一匿名命名空间内先前置声明。
namespace {

inline double easeInCubic(double t);
inline double easeOutCubic(double t);
inline std::function<double(double)> createEaseOutCubic(double from, double to);
inline std::function<double(double)> createComposed(const std::function<double(double)> &a,
                                                    const std::function<double(double)> &b, double cut);

} // namespace

// 对位 scrollable.ts:431 SmoothScrollingOperation：平滑滚动的补间运算。
class SmoothScrollingOperation
{
public:
    const ScrollState from;
    ScrollState to;
    const double duration;
    const double startTime;
    std::unique_ptr<base::IDisposable> animationFrameDisposable;

    SmoothScrollingOperation(const ScrollState &from, const ScrollState &to, double startTime, double duration)
        : from(from), to(to), duration(duration), startTime(startTime)
    {
        _initAnimations();
    }

    void dispose()
    {
        if (animationFrameDisposable)
        {
            animationFrameDisposable->dispose();
            animationFrameDisposable.reset();
        }
    }

    void acceptScrollDimensions(const ScrollState &state)
    {
        to = state.withScrollPosition(
            INewScrollPosition{std::optional<int>(to.scrollLeft()), std::optional<int>(to.scrollTop())});
        _initAnimations();
    }

    SmoothScrollingUpdate tick() { return _tick(static_cast<double>(QDateTime::currentMSecsSinceEpoch())); }

    SmoothScrollingOperation combine(const ScrollState &from, const ScrollState &to, double duration) const
    {
        return SmoothScrollingOperation::start(from, to, duration);
    }

    static SmoothScrollingOperation start(const ScrollState &from, const ScrollState &to, double duration)
    {
        // +10 / -10：假装动画已开始，让滚动响应更快
        duration = duration + 10;
        const double startTime = static_cast<double>(QDateTime::currentMSecsSinceEpoch()) - 10;
        return SmoothScrollingOperation(from, to, startTime, duration);
    }

protected:
    SmoothScrollingUpdate _tick(double now)
    {
        const double completion = (now - startTime) / duration;

        if (completion < 1)
        {
            const int newScrollLeft = static_cast<int>(scrollLeftAnim(completion));
            const int newScrollTop = static_cast<int>(scrollTopAnim(completion));
            return SmoothScrollingUpdate(newScrollLeft, newScrollTop, false);
        }

        return SmoothScrollingUpdate(to.scrollLeft(), to.scrollTop(), true);
    }

private:
    // 对位 `IAnimation`：给定完成度返回坐标。
    using IAnimation = std::function<double(double)>;

    IAnimation scrollLeftAnim;
    IAnimation scrollTopAnim;

    void _initAnimations()
    {
        scrollLeftAnim = _initAnimation(from.scrollLeft(), to.scrollLeft(), to.width());
        scrollTopAnim = _initAnimation(from.scrollTop(), to.scrollTop(), to.height());
    }

    IAnimation _initAnimation(double from, double to, double viewportSize)
    {
        const double delta = std::abs(from - to);
        if (delta > 2.5 * viewportSize)
        {
            double stop1 = 0;
            double stop2 = 0;
            if (from < to)
            {
                // 先滚到视口 75% 处
                stop1 = from + 0.75 * viewportSize;
                stop2 = to - 0.75 * viewportSize;
            }
            else
            {
                stop1 = from - 0.75 * viewportSize;
                stop2 = to + 0.75 * viewportSize;
            }
            return createComposed(createEaseOutCubic(from, stop1), createEaseOutCubic(stop2, to), 0.33);
        }
        return createEaseOutCubic(from, to);
    }
};

// 对位 scrollable.ts:210 IScrollableOptions。
struct IScrollableOptions
{
    // 滚动值是否恒为整数
    bool forceIntegerValues = false;
    // 平滑滚动动画时长（ms）
    double smoothScrollDuration = 0;
    // 下一帧调度（用于平滑滚动动画）
    std::function<std::unique_ptr<base::IDisposable>(const std::function<void()> &)> scheduleAtNextAnimationFrame;
};

// 对位 scrollable.ts:225 Scrollable：滚动状态机 + 平滑滚动动画驱动。
class Scrollable : public base::Disposable
{
public:
    explicit Scrollable(const IScrollableOptions &options)
        : _smoothScrollDuration(options.smoothScrollDuration),
          _scheduleAtNextAnimationFrame(options.scheduleAtNextAnimationFrame),
          _state(options.forceIntegerValues, 0, 0, 0, 0, 0, 0)
    {
    }

    ~Scrollable() override
    {
        if (_smoothScrolling)
        {
            _smoothScrolling->dispose();
            _smoothScrolling.reset();
        }
    }

    // 对位 `onScroll: Event<ScrollEvent>`。
    Event<ScrollEvent> onScroll() const { return _onScroll.event(); }

    void setSmoothScrollDuration(double smoothScrollDuration) { _smoothScrollDuration = smoothScrollDuration; }

    ScrollState validateScrollPosition(const INewScrollPosition &scrollPosition) const
    {
        return _state.withScrollPosition(scrollPosition);
    }

    const ScrollState &getScrollDimensions() const { return _state; }

    void setScrollDimensions(const INewScrollDimensions &dimensions, bool useRawScrollPositions)
    {
        const ScrollState newState = _state.withScrollDimensions(dimensions, useRawScrollPositions);
        _setState(newState, _smoothScrolling != nullptr);

        // 校验进行中的动画目标
        if (_smoothScrolling)
        {
            _smoothScrolling->acceptScrollDimensions(_state);
        }
    }

    // 平滑滚动动画结束后的最终位置；无动画时为当前位置。
    ScrollState getFutureScrollPosition() const
    {
        if (_smoothScrolling)
        {
            return _smoothScrolling->to;
        }
        return _state;
    }

    // 当前位置（可能处于动画中间态）。
    const ScrollState &getCurrentScrollPosition() const { return _state; }

    void setScrollPositionNow(const INewScrollPosition &update)
    {
        // 不做平滑滚动
        const ScrollState newState = _state.withScrollPosition(update);

        // 终止进行中的平滑滚动
        if (_smoothScrolling)
        {
            _smoothScrolling->dispose();
            _smoothScrolling.reset();
        }

        _setState(newState, false);
    }

    void setScrollPositionSmooth(const INewScrollPosition &updateIn, std::optional<bool> reuseAnimation = std::nullopt)
    {
        if (_smoothScrollDuration == 0)
        {
            // 不支持平滑滚动
            return setScrollPositionNow(updateIn);
        }

        INewScrollPosition update = updateIn;
        if (_smoothScrolling)
        {
            // 与进行中的滚动目标合并
            update = INewScrollPosition{
                update.scrollLeft ? update.scrollLeft : std::optional<int>(_smoothScrolling->to.scrollLeft()),
                update.scrollTop ? update.scrollTop : std::optional<int>(_smoothScrolling->to.scrollTop())};

            const ScrollState validTarget = _state.withScrollPosition(update);

            if (_smoothScrolling->to.scrollLeft() == validTarget.scrollLeft() &&
                _smoothScrolling->to.scrollTop() == validTarget.scrollTop())
            {
                // 目标相同，无需打断或延长动画
                return;
            }
            std::unique_ptr<SmoothScrollingOperation> newSmoothScrolling;
            if (reuseAnimation.value_or(false))
            {
                newSmoothScrolling = std::make_unique<SmoothScrollingOperation>(
                    _smoothScrolling->from, validTarget, _smoothScrolling->startTime, _smoothScrolling->duration);
            }
            else
            {
                newSmoothScrolling = std::make_unique<SmoothScrollingOperation>(
                    _smoothScrolling->combine(_state, validTarget, _smoothScrollDuration));
            }
            _smoothScrolling->dispose();
            _smoothScrolling = std::move(newSmoothScrolling);
        }
        else
        {
            const ScrollState validTarget = _state.withScrollPosition(update);
            _smoothScrolling = std::make_unique<SmoothScrollingOperation>(
                SmoothScrollingOperation::start(_state, validTarget, _smoothScrollDuration));
        }

        // 启动平滑滚动动画
        _smoothScrolling->animationFrameDisposable = _scheduleAtNextAnimationFrame([this]() {
            if (!_smoothScrolling)
            {
                return;
            }
            _smoothScrolling->animationFrameDisposable.reset();
            _performSmoothScrolling();
        });
    }

    bool hasPendingScrollAnimation() const { return bool(_smoothScrolling); }

private:
    double _smoothScrollDuration;
    std::function<std::unique_ptr<base::IDisposable>(const std::function<void()> &)> _scheduleAtNextAnimationFrame;
    ScrollState _state;
    std::unique_ptr<SmoothScrollingOperation> _smoothScrolling;

    // 基准 `_register(new Emitter<ScrollEvent>())`：仓库 Emitter 不实现 IDisposable，以成员承载，析构时随 State 释放。
    Emitter<ScrollEvent> _onScroll;

    void _performSmoothScrolling()
    {
        if (!_smoothScrolling)
        {
            return;
        }
        const SmoothScrollingUpdate update = _smoothScrolling->tick();
        const ScrollState newState = _state.withScrollPosition(INewScrollPosition{update.scrollLeft, update.scrollTop});

        _setState(newState, true);

        if (!_smoothScrolling)
        {
            // 平滑滚动可能已被滚动事件处理器取消
            return;
        }

        if (update.isDone)
        {
            _smoothScrolling->dispose();
            _smoothScrolling.reset();
            return;
        }

        // 继续平滑滚动动画
        _smoothScrolling->animationFrameDisposable = _scheduleAtNextAnimationFrame([this]() {
            if (!_smoothScrolling)
            {
                return;
            }
            _smoothScrolling->animationFrameDisposable.reset();
            _performSmoothScrolling();
        });
    }

    void _setState(const ScrollState &newState, bool inSmoothScrolling)
    {
        const ScrollState oldState = _state;
        if (oldState.equals(newState))
        {
            // 无变化
            return;
        }
        _state = newState;
        _onScroll.fire(_state.createScrollEvent(oldState, inSmoothScrolling));
    }
};

namespace {

// 对位 scrollable.ts:516 easeInCubic(t)。
inline double easeInCubic(double t) { return std::pow(t, 3); }

// 对位 scrollable.ts:520 easeOutCubic(t)。
inline double easeOutCubic(double t) { return 1 - easeInCubic(1 - t); }

// 对位 scrollable.ts:415 createEaseOutCubic(from, to)。
inline std::function<double(double)> createEaseOutCubic(double from, double to)
{
    const double delta = to - from;
    return [from, delta](double completion) { return from + delta * easeOutCubic(completion); };
}

// 对位 scrollable.ts:422 createComposed(a, b, cut)。
inline std::function<double(double)> createComposed(const std::function<double(double)> &a,
                                                    const std::function<double(double)> &b, double cut)
{
    return [a, b, cut](double completion) {
        if (completion < cut)
        {
            return a(completion / cut);
        }
        return b((completion - cut) / (1 - cut));
    };
}

} // namespace

} // namespace nextpilot::plotscope::foundation

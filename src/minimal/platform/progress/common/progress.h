#pragma once

// 对位 VSCode platform/progress/common/progress.ts：IProgressService / IProgress / IProgressStep。
// C++ 承载：基准 withProgress(options, task: Promise<R>) → 同步 task(cb) -> R，cb 报进度；
// onDidCancel 保留为可选回调。方法/类型名逐字对齐基准，供 data.load 统一进度语义。

#include "base/common/cancellation.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace nextpilot::plotscope::progress {

// 对位基准 ProgressLocation（progress.ts enum）：本仓取 Window/Notification/Explorer。
enum class ProgressLocation
{
    Explorer = 1,
    Scm = 3,
    Extensions = 5,
    Window = 10,
    Notification = 15,
    Dialog = 20
};

// 对位基准 IProgressOptions（progress.ts:56）。
struct IProgressOptions
{
    ProgressLocation location = ProgressLocation::Window;
    std::string title;
    int total = 0; // 0 = 不定
    bool cancellable = false;
};

// 对位基准 progress.ts:69 IProgressNotificationOptions extends IProgressOptions。
struct IProgressNotificationOptions : IProgressOptions
{
    int delay = 0;      // 对位 delay：显示前延迟（ms）
    std::string type;   // 对位 type：'loading' | 'syncing'
    int priority = 0;   // 对位 priority（NotificationPriority，默认承载）
    std::string source; // 对位 source（string | INotificationSource）
};

// 对位基准 progress.ts:78 IProgressDialogOptions extends IProgressOptions。
struct IProgressDialogOptions : IProgressOptions
{
    int delay = 0;
    std::string detail; // 对位 detail
    bool sticky = false;
};

// 对位基准 progress.ts:84 IProgressWindowOptions extends IProgressOptions。
struct IProgressWindowOptions : IProgressOptions
{
    std::string command; // 对位 command
    std::string type;    // 对位 type：'loading' | 'syncing'
};

// 对位基准 progress.ts:90 IProgressCompositeOptions extends IProgressOptions。
struct IProgressCompositeOptions : IProgressOptions
{
    int delay = 0;
};

// 对位基准 IProgressStep（progress.ts:95）：一次进度增量。
struct IProgressStep
{
    int increment = 0;
    int total = 0;
    std::string message; // 对位 message：string | NotificationText（置于末尾以兼容既有 {increment,total} 聚合初始化）
};

// 对位基准 IProgressRunner（progress.ts:101）：total/worked/done。
// 三方法给空默认实现，使基准的 emptyProgressRunner 空对象可直接以本类型实例化
// （基准 Object.freeze<IProgressRunner>({total(){},worked(){},done(){}}) 空实现的字面承载）。
struct IProgressRunner
{
    virtual ~IProgressRunner() = default;
    virtual void total(int) {}
    virtual void worked(int) {}
    virtual void done() {}
};

// 对位基准 IProgress<T>（progress.ts:113）：report(item)。
// 本仓以 IProgressStep 为 T 的具化；保留 typename 形参使基准泛型面可延展。
// clang-format off
template <typename T = IProgressStep>
class IProgress
// clang-format on
{
public:
    virtual ~IProgress() = default;
    virtual void report(const T &step) = 0;
};

// 对位基准 Progress<T>（progress.ts:117）：带 value 的具体报告器 + None 空实例。
class Progress final : public IProgress<IProgressStep>
{
public:
    explicit Progress(std::function<void(const IProgressStep &)> callback = {}) : m_callback(std::move(callback)) {}
    void report(const IProgressStep &step) override
    {
        m_value = step;
        if (m_callback)
            m_callback(step);
    }
    std::optional<IProgressStep> value() const { return m_value; }

    // 对位基准 Progress.None：report 空实现。
    static IProgress<IProgressStep> &None()
    {
        static Progress none([](const IProgressStep &) {});
        return none;
    }

private:
    std::function<void(const IProgressStep &)> m_callback;
    std::optional<IProgressStep> m_value;
};

// 对位基准 IOperation（progress.ts:137）：id / isCurrent / token / stop。
struct IOperation
{
    int id = 0;
    std::function<bool()> isCurrent = [] { return false; };
    const foundation::CancellationToken *token = nullptr; // 对位 CancellationToken
    std::function<void()> stop = [] {};
};

// 对位基准 IProgressIndicator（progress.ts:32）：show/showWhile。
struct IProgressIndicator
{
    virtual ~IProgressIndicator() = default;
    virtual std::unique_ptr<IProgressRunner> show(bool infinite, int delay = 0) = 0;
    virtual std::unique_ptr<IProgressRunner> show(int total, int delay = 0) = 0;
    virtual void showWhile(const std::function<void()> &work, int delay = 0) = 0;
};

// 对位基准 IProgressService（progress.ts:21）；服务 id 对位
// `createDecorator<IProgressService>('progressService')`（progress.ts:16）。
// task 签名 (IProgress&)->R；onDidCancel 可选。C++ 同步返回 R（Promise→同步承载差异）。
//
// 1:1 要点：本仓把 IProgressService 做成真正可 DI 的服务接口（对位基准 @IProgressService
// 注入），注册进 ServiceCollection 后由 accessor.get(kProgressService) 取用。因 C++ 模板
// 成员不能虚，withProgress<R> 保留为非虚便利包装；创建进度报告器的职责下沉到纯虚
// createReporter()，使接口可被具体服务实现、可被服务定位器持有。
class IProgressService
{
public:
    virtual ~IProgressService() = default;

    template <typename R>
    R withProgress(const IProgressOptions &options, const std::function<R(IProgress<IProgressStep> &)> &task,
                   const std::function<void()> &onDidCancel = {})
    {
        std::unique_ptr<IProgress<IProgressStep>> reporter = createReporter(options);
        if (options.cancellable && onDidCancel)
            setCancellation(*reporter, onDidCancel);
        return task(*reporter);
    }

protected:
    // 对位基准 withProgress 内部创建 IProgress 报告器的职责；由具体服务实现。
    virtual std::unique_ptr<IProgress<IProgressStep>> createReporter(const IProgressOptions &options) = 0;
    virtual void setCancellation(IProgress<IProgressStep> &, const std::function<void()> &) {}

    // 最小报告器：聚合进度步骤；本仓 statusbar 消费者读取 total/current。
    class ProgressReporter final : public IProgress<IProgressStep>
    {
    public:
        explicit ProgressReporter(const IProgressOptions &options) : m_total(options.total) {}
        void report(const IProgressStep &step) override
        {
            if (step.total > 0)
                m_total = step.total;
            m_current += step.increment;
        }
        void setCancellationCallback(std::function<void()> cb) { m_onCancel = std::move(cb); }
        int total() const { return m_total; }
        int current() const { return m_current; }
        void cancel()
        {
            if (m_onCancel)
                m_onCancel();
        }

    private:
        int m_total = 0;
        int m_current = 0;
        std::function<void()> m_onCancel;
    };
};

// IProgressService 的最小实现：createReporter 产出本仓 ProgressReporter、setCancellation
// 接取消回调。基准的 @IProgressService 默认实现在
// workbench/services/progress/browser/progressService.ts:32（ProgressService），其内部按
// location 分派 notification/dialog/composite；本仓无工作台 UI，只承载报告器创建职责。
class ProgressService final : public IProgressService
{
protected:
    std::unique_ptr<IProgress<IProgressStep>> createReporter(const IProgressOptions &options) override
    {
        return std::make_unique<ProgressReporter>(options);
    }
    void setCancellation(IProgress<IProgressStep> &reporter, const std::function<void()> &onDidCancel) override
    {
        if (auto *r = dynamic_cast<ProgressReporter *>(&reporter))
            r->setCancellationCallback(onDidCancel);
    }
};

// 对位基准 progress.ts:107 emptyProgressRunner：Object.freeze 的三方法皆空 runner。
// 直接以基准具名接口 IProgressRunner 实例化，不引入任何基准不存在的自造类名。
inline const IProgressRunner emptyProgressRunner{};

// 对位基准 progress.ts:148 UnmanagedProgress extends Disposable：RAII 式进度报告器，
// dispose 时收束 withProgress 的延迟任务。
class UnmanagedProgress final : public base::Disposable
{
public:
    UnmanagedProgress(const IProgressOptions &options, IProgressService &progressService)
    {
        progressService.withProgress<void>(options, [this](IProgress<IProgressStep> &reporter) {
            m_reporter = &reporter;
            if (m_lastStep)
                reporter.report(*m_lastStep);
        });
        this->registerDisposable(base::toDisposable([this] { m_reporter = nullptr; }).release());
    }

    void report(const IProgressStep &step)
    {
        if (m_reporter)
            m_reporter->report(step);
        else
            m_lastStep = step;
    }

private:
    IProgress<IProgressStep> *m_reporter = nullptr;
    std::optional<IProgressStep> m_lastStep;
};

// 对位基准 progress.ts:179 LongRunningOperation extends Disposable：
// 只有最后一次 start 驱动进度，start(new) 隐式 stop(old)。
class LongRunningOperation final : public base::Disposable
{
public:
    explicit LongRunningOperation(IProgressIndicator &indicator) : m_indicator(indicator) {}

    IOperation start(int progressDelay);
    void stop() { doStop(m_currentOperationId); }

private:
    void doStop(int operationId)
    {
        if (m_currentOperationId == operationId)
            m_disposables.dispose();
    }

    IProgressIndicator &m_indicator;
    int m_currentOperationId = 0;
    base::DisposableStore m_disposables;
    std::shared_ptr<foundation::CancellationTokenSource> m_tokenSource; // 持有 token 直到下次 start
};

inline IOperation LongRunningOperation::start(int progressDelay)
{
    stop();
    const int newId = ++m_currentOperationId;
    m_tokenSource = std::make_shared<foundation::CancellationTokenSource>();
    foundation::CancellationToken *token = &m_tokenSource->token();
    m_disposables.add(base::toDisposable([this, newId] { doStop(newId); }).release());
    return IOperation{
        newId,
        [this, newId] { return m_currentOperationId == newId; },
        token,
        [this, newId] { doStop(newId); },
    };
}

// 对位基准 progress.ts:233 IEditorProgressService extends IProgressIndicator。
class IEditorProgressService : public IProgressIndicator
{
public:
    ~IEditorProgressService() override = default;
};

} // namespace nextpilot::plotscope::progress

// 服务标识：对位基准 createDecorator<IProgressService>('progressService')（progress.ts:16）。
namespace nextpilot::plotscope::instantiation {
inline constexpr ServiceIdentifier<progress::IProgressService> kProgressService{"progressService"};
} // namespace nextpilot::plotscope::instantiation

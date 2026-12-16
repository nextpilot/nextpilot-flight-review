#pragma once

// 对位 VSCode src/vs/base/common/actions.ts（1.148.0）：IAction / IActionRunner / ActionRunner /
// Separator / SubmenuAction / EmptySubmenuAction / toAction / getActionForAltMode。
// Qt 承载：icon / shortcut 不是基准字段，是把主题图标与快捷键挂到动作上的载体补充；
// 基准的 `class` 字段在 C++ 里叫 cssClass（class 是关键字）。

#include "base/common/event.h"
#include "base/common/lifecycle.h"

#include <QIcon>
#include <QString>
#include <QVariantMap>
#include <QtGlobal>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 actions.ts:11 ITelemetryData：遥测附加数据（from/target 具名字段 + 任意键）。
struct ITelemetryData
{
    QString from;
    QString target;
    QVariantMap extra;
};

// 对位 actions.ts:25 WorkbenchActionExecutedEvent：动作执行事件。
struct WorkbenchActionExecutedEvent
{
    QString id;
    QString from;
    std::optional<QString> detail;
};

// 对位 actions.ts:31 IAction：动作条目的数据描述。
// 基准字段顺序与类型一一对应；text/toolTip 两个旧称已按基准改为 label/tooltip。
struct IAction
{
    QString id;                   // actions.ts:32
    QString label;                // actions.ts:33
    QString tooltip;              // actions.ts:34
    QString cssClass;             // actions.ts:35 class（C++ 关键字，改称 cssClass）
    bool enabled = true;          // actions.ts:36
    std::optional<bool> checked;  // actions.ts:37
    std::shared_ptr<IAction> alt; // actions.ts:39 替代动作（alt/shift 修饰下使用）
    std::function<void()> run;    // actions.ts:40

    // 载体补充：基准无对应字段。
    QIcon icon;
    QString shortcut;
    // 对位 SubmenuAction.actions（actions.ts:282）：非空即 submenu。
    std::shared_ptr<std::vector<IAction>> actions;
};

// 对位 actions.ts:43 getActionForAltMode(action, modifiers)：alt（或 Windows/Linux 下 shift）
// 修饰且替代动作可用时返回替代动作，否则返回原动作。
inline IAction getActionForAltMode(const IAction &action, bool altKey, bool shiftKey)
{
#if defined(Q_OS_MACOS)
    constexpr bool platformUsesShift = false; // 对位 actions.ts:44 的 (isWindows || isLinux)
#else
    constexpr bool platformUsesShift = true;
#endif
    const bool useAlternative = altKey || (platformUsesShift && shiftKey);
    const bool altEnabled = action.alt && action.alt->enabled;
    return (useAlternative && action.enabled && altEnabled) ? *action.alt : action;
}

// 对位 actions.ts:176 IRunEvent：动作执行事件载荷。
struct IRunEvent
{
    IAction action;
    std::optional<std::string> error;
};

// 对位 actions.ts:55 IActionChangeEvent：动作属性变更事件载荷。
struct IActionChangeEvent
{
    std::optional<QString> label;
    std::optional<QString> tooltip;
    std::optional<QString> cssClass;
    std::optional<bool> enabled;
    std::optional<bool> checked;
};

// 对位 actions.ts:48 IActionRunner：动作执行器契约。
class IActionRunner
{
public:
    virtual ~IActionRunner() = default;

    virtual foundation::Event<IRunEvent> onDidRun() const = 0;
    virtual foundation::Event<IRunEvent> onWillRun() const = 0;
    virtual void run(const IAction &action) = 0;
};

// 对位 actions.ts:181 ActionRunner：先发 onWillRun，执行后发 onDidRun（异常收进 IRunEvent.error）。
// 载体差异：基准 async run → C++ 同步 run（Qt 主线程事件循环下无 Promise 语义）。
class ActionRunner final : public IActionRunner, public IDisposable
{
public:
    ActionRunner() = default;
    ~ActionRunner() override { dispose(); }

    foundation::Event<IRunEvent> onDidRun() const override { return m_onDidRun.event(); }
    foundation::Event<IRunEvent> onWillRun() const override { return m_onWillRun.event(); }

    void run(const IAction &action) override
    {
        if (!action.enabled)
        {
            return;
        }

        m_onWillRun.fire(IRunEvent{action, std::nullopt});

        std::optional<std::string> error;
        try
        {
            runAction(action);
        }
        catch (const std::exception &e)
        {
            error = std::string(e.what());
        }
        catch (...)
        {
            error = std::string("unknown error");
        }

        m_onDidRun.fire(IRunEvent{action, error});
    }

    void dispose() override
    {
        m_onWillRun.dispose();
        m_onDidRun.dispose();
    }

protected:
    virtual void runAction(const IAction &action)
    {
        if (action.run)
        {
            action.run();
        }
    }

private:
    foundation::Emitter<IRunEvent> m_onWillRun;
    foundation::Emitter<IRunEvent> m_onDidRun;
};

// 对位 actions.ts:218 Separator implements IAction：分组分隔条目。
// label 非空时，菜单按该 label 渲染分组标题。
class Separator final : public IAction
{
public:
    static const QString &ID()
    {
        static const QString id = QStringLiteral("vs.actions.separator");
        return id;
    }

    // actions.ts:223 join(...actionLists)：用分隔条目拼接多组非空动作列表。
    static std::vector<IAction> join(const std::vector<std::vector<IAction>> &actionLists)
    {
        std::vector<IAction> out;
        for (const std::vector<IAction> &list : actionLists)
        {
            if (list.empty())
            {
                continue;
            }
            if (!out.empty())
            {
                out.emplace_back(Separator());
                out.insert(out.end(), list.begin(), list.end());
            }
            else
            {
                out = list;
            }
        }
        return out;
    }

    // actions.ts:241 clean(actions)：就地去掉首尾分隔条目与连续重复分隔条目。
    static std::vector<IAction> clean(std::vector<IAction> actions)
    {
        while (!actions.empty() && actions.front().id == Separator::ID())
        {
            actions.erase(actions.begin());
        }
        while (!actions.empty() && actions.back().id == Separator::ID())
        {
            actions.pop_back();
        }
        for (int i = static_cast<int>(actions.size()) - 2; i >= 0; i--)
        {
            if (actions[i].id == Separator::ID() && actions[i + 1].id == Separator::ID())
            {
                actions.erase(actions.begin() + i + 1);
            }
        }
        return actions;
    }

    explicit Separator(const QString &label = QString())
    {
        id = Separator::ID();
        this->label = label;
        tooltip = QString();
        cssClass = QStringLiteral("separator");
        enabled = false;
        checked = std::nullopt;
    }
};

// 对位 actions.ts:273 SubmenuAction implements IAction：带子动作的菜单项。
// C++ 承载：基准是独立 class、靠 instanceof 判别；本仓做成派生类型 + isSubmenuAction 判别
// （IAction 无虚函数、值语义，不用 dynamic_cast，避免把整套容器改成指针）。
struct SubmenuAction : public IAction
{
    SubmenuAction(QString id_, QString label_, std::vector<IAction> children, QString cssClass_ = QString(),
                  std::optional<bool> checked_ = std::nullopt)
    {
        this->id = std::move(id_);
        this->label = std::move(label_);
        this->cssClass = std::move(cssClass_);
        this->checked = checked_;
        this->actions = std::make_shared<std::vector<IAction>>(std::move(children));
    }
};

// 对位 actions.ts:296 EmptySubmenuAction：无子项菜单的占位条目。
class EmptySubmenuAction final : public IAction
{
public:
    static const QString &ID()
    {
        static const QString id = QStringLiteral("vs.actions.empty");
        return id;
    }

    EmptySubmenuAction()
    {
        id = EmptySubmenuAction::ID();
        label = QStringLiteral("(empty)"); // 对位 actions.ts:301 nls.localize('submenu.empty', '(empty)')
        enabled = false;
    }
};

// 对位 actions.ts:305 toAction(props)：轻量动作构造（不建 Action 实例）。
// 基准 props 是匿名对象类型（id/label 必填，tooltip/enabled/checked/class/alt/run 可省），
// C++ 侧用 IAction 承载同一形状：tooltip 为空串视同未给（基准 `props.tooltip ?? props.label`），
// enabled 已由 IAction 默认 true。
inline IAction toAction(const IAction &props)
{
    IAction action = props;
    if (action.tooltip.isEmpty())
        action.tooltip = action.label;
    return action;
}

// 对位基准 `action instanceof SubmenuAction`（menuEntryActionViewItem.ts:147/671）：
// 判别一项是否为 submenu（基准靠子类 instanceof，本仓靠 actions 非空）。
inline bool isSubmenuAction(const IAction &action) { return action.actions && !action.actions->empty(); }

} // namespace nextpilot::plotscope::base

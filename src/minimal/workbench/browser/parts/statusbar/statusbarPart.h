#pragma once

#include "workbench/browser/part.h"
#include "workbench/services/statusbar/browser/statusbar.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <QHash>
#include <QLabel>
#include <QList>
#include <QObject>
#include <QRect>
#include <QSet>
#include <QString>

#include <functional>

class QMouseEvent;
class QPaintEvent;
class QStatusBar;
class QWidget;

namespace nextpilot::plotscope::workbench {
class StatusbarPart; // 下方定义；Service 的 focus 家族委托它

// 状态栏条目控件：对位 vs/workbench/browser/parts/statusbar/statusbarItem.ts:167-175 的 CLICK
// 监听——条目有 command 时显示手型光标并在鼠标释放时触发激活回调。无 command 的条目不接收
// 点击（基准 hover/click 只对有 command 者生效）。
class StatusbarEntryLabel : public QLabel
{
    Q_OBJECT
public:
    using Activation = std::function<void()>;
    explicit StatusbarEntryLabel(QWidget *parent = nullptr);

    void setActivation(Activation activation)
    {
        m_activation = std::move(activation);
        setCursor(m_activation ? Qt::PointingHandCursor : Qt::ArrowCursor);
    }

    // 对位 vs/workbench/browser/parts/statusbar/statusbarItem.ts:199-204 的 has-beak：
    // showBeak 时在条目顶部中央绘制一个向上小三角（statusbarpart.css:70 的 10x5 beak）。
    void setBeak(bool show)
    {
        m_showBeak = show;
        update();
    }

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    Activation m_activation;
    bool m_showBeak = false;
};

} // namespace nextpilot::plotscope::workbench

// === StatusbarService 实现（基准 statusbarPart.ts 同文件的 StatusbarService 类）===
namespace nextpilot::plotscope::statusbar {

class StatusbarService;

// 运行层动态条目（vscode.window.createStatusBarItem / StatusBarItem 对位）。
// 同时是 `IStatusbarEntryAccessor`（statusbar.ts:232）：update() 改内容、dispose() 撤销。
// 模块/扩展经 StatusbarService::addEntry 拿句柄：
// show() = 以 id/name/alignment/priority 登记声明 + 推文案；hide() = 撤显示（可再 show）；
// dispose() = 撤显示并作废（幂等，作废后 show 拒）。文案变更 setText → updateStatus。
class StatusBarItem : public QObject, public nextpilot::plotscope::workbench::IStatusbarEntryAccessor
{
    Q_OBJECT
public:
    const QString id; // 动态生成（"dynamic.N"），不与声明键冲突
    // 条目内容（基准 IStatusbarEntry 全字段），show() 时整体落入声明表。
    workbench::IStatusbarEntry content;
    // 下列字段是 content 的常用投影，保持 SetText/SetCommand 的既有调用习惯；
    // 与 content 同步：setText/setCommand/setTooltip 写两处，show/update 以 content 为准。
    QString &name = content.name;
    QString &text = content.text;
    QString &tooltip = content.tooltip;
    QString &command = content.command;
    workbench::StatusbarAlignment alignment = workbench::StatusbarAlignment::RIGHT;
    int priority = 0;

    bool visible() const { return m_visible; }
    bool disposed() const { return m_disposed; }

    void show();
    void hide();
    void dispose() override;             // 幂等（IStatusbarEntryAccessor）
    void setText(const QString &t);      // 显示中直接推 updateStatus
    void setTooltip(const QString &tip); // 声明期字段：显示中变更需 hide/show 生效
    void setCommand(const QString &cmd); // 同上
    // IStatusbarEntryAccessor.update(properties)（statusbar.ts:232）：内容整体替换。
    void update(const workbench::IStatusbarEntry &properties) override;

private:
    friend class StatusbarService;
    StatusBarItem(const QString &itemId, StatusbarService *service);
    StatusbarService *m_service = nullptr;
    bool m_visible = false;
    bool m_disposed = false;
};

class StatusbarService : public QObject, public nextpilot::plotscope::workbench::IStatusbarService
{
    Q_OBJECT
public:
    explicit StatusbarService(QObject *parent = nullptr);
    ~StatusbarService() override;

    // 登记一个声明槽位。同 id 先声明者优先（与 contributes 数据面同口径）。
    void registerSpec(const workbench::ContributedStatus &spec);

    // 基准 IStatusbarEntryContainer.addEntry(entry, id, alignment, priority)（statusbarPart.ts:59）。
    // 协变返回 StatusBarItem（实现 IStatusbarEntryAccessor，另带 show/hide）。
    StatusBarItem *addEntry(const workbench::IStatusbarEntry &entry, const QString &id,
                            workbench::StatusbarAlignment alignment = workbench::StatusbarAlignment::RIGHT,
                            int priority = 0) override;

    // --- IStatusbarEntryContainer（基准全契约）---
    bool isEntryVisible(const QString &id) const override;
    void updateEntryVisibility(const QString &id, bool visible) override;
    nextpilot::plotscope::base::IDisposable *overrideEntry(const QString &id,
                                                           const workbench::IStatusbarEntry &override) override;
    nextpilot::plotscope::base::IDisposable *overrideStyle(const workbench::IStatusbarStyleOverride &style) override;
    void focus(bool preserveEntryFocus = true) override;
    void focusNextEntry() override;
    void focusPreviousEntry() override;
    bool isEntryFocused() const override;

    // 撤销声明（hide/dispose 的底层）：未声明静默；文案一并撤。
    void unregisterSpec(const QString &id);
    // 按声明者整批撤（扩展卸载路径）。
    int unregisterSpecsByExtensionId(const QString &extensionId);

    // 已登记声明；alignment 过滤见 specsOf。同侧按 priority 升序、再按 id 稳定排序。
    QList<workbench::ContributedStatus> specs() const;
    QList<workbench::ContributedStatus> specsOf(workbench::StatusbarAlignment alignment) const;
    // 注意：返回内部存储指针，**同一次 registerSpec 之后即失效**（QHash 可能重排）。
    const workbench::ContributedStatus *spec(const QString &id) const;

    // 取应用 override 后的条目内容（对位基准 withEntryOverride，statusbarPart.ts:271）。
    workbench::IStatusbarEntry resolvedEntry(const QString &id) const;
    // 当前生效的 style override（priority 最小者，statusbarPart.ts:723）。
    workbench::IStatusbarStyleOverride resolvedStyle() const;

    // 推送常驻文案：未声明的 id 忽略；文本未变不发信号。
    void updateStatus(const QString &id, const QString &text);
    // 整体替换条目内容（text/tooltip/command/name）：StatusBarItem::update 用，
    // 确保 bell→bell-dot 等运行态 codicon 变化能传到渲染层。
    void updateEntryProperties(const QString &id, const workbench::IStatusbarEntry &entry);
    QString text(const QString &id) const;
    void flash(const QString &text, int durationMs = 3000);
    void clear();

    // IStatusbarService::dispose（基准 IStatusbarEntryContainer extends IDisposable）。
    void dispose() override;

    // --- workbench::IStatusbarService（写入面）---
    void updateEntry(const QString &id, const QString &text) override { updateStatus(id, text); }
    void flash(const QString &text) override { flash(text, 3000); }

    // UI 部件反向登记（focus 家族委托它；未 attach 时 no-op）。
    void setPart(workbench::StatusbarPart *part) { m_part = part; }

Q_SIGNALS:
    void statusChanged(const QString &id, const QString &text);
    void statusSpecDeclared(const nextpilot::plotscope::workbench::ContributedStatus &spec);
    void statusSpecRemoved(const QString &id);
    void statusFlashed(const QString &text);
    // statusbarPart.ts:85/110 override 变化触发重绘（本仓 Part 订阅后重取内容/样式）。
    void entryOverrideChanged(const QString &id);
    void styleOverrideChanged();

private:
    QHash<QString, workbench::ContributedStatus> m_specs;
    QHash<QString, QString> m_text;
    QSet<QString> m_hidden;                                     // updateEntryVisibility(false) 的 id
    QHash<QString, workbench::IStatusbarEntry> m_overrides;     // overrideEntry 表
    QList<workbench::IStatusbarStyleOverride> m_styleOverrides; // overrideStyle 表
    QList<StatusBarItem *> m_dynamicItems;                      // 本服务拥有
    int m_dynamicCounter = 0;
    workbench::StatusbarPart *m_part = nullptr; // 借用，Workbench 拥有
};

} // namespace nextpilot::plotscope::statusbar

namespace nextpilot::plotscope::workbench {

// Statusbar 部件（VSCode `src/vs/workbench/browser/parts/statusbar/statusbarPart.ts`）。
class StatusbarPart : public Part
{
public:
    StatusbarPart();

    void attach(QStatusBar *bar);
    QStatusBar *bar() const { return m_bar; }
    void watch(nextpilot::plotscope::statusbar::StatusbarService *service);
    using WhenEvaluator = std::function<bool(const QString &)>;
    void setWhenEvaluator(WhenEvaluator evaluator) { m_whenEvaluator = std::move(evaluator); }
    // 点击命令执行器（对位 VSCode statusbarItem.ts 注入 commandService.executeCommand）。
    // 由组合根注入；空回调时条目仍显示但不响应点击。
    using CommandExecutor = std::function<void(const QString &)>;
    void setCommandExecutor(CommandExecutor executor) { m_commandExecutor = std::move(executor); }
    void refreshVisibility();

    bool visible() const;
    QRect rectIn(QWidget *window) const;

    // --- IStatusbarService 的 UI 面（工作台内实现）---
    void showMessage(const QString &text, int timeoutMs = 0);
    void clearMessage();
    void addWidget(QWidget *widget, int stretch = 0);
    void addPermanentWidget(QWidget *widget, int stretch = 0);
    void removeWidget(QWidget *widget);

    // Service 的 focus 家族委托目标。
    void focusStatusBar(bool preserveEntryFocus);
    void focusNextEntry();
    void focusPreviousEntry();
    bool isEntryFocused() const;

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    void declareItem(const nextpilot::plotscope::workbench::ContributedStatus &spec);
    void removeItem(const QString &id);
    void relayout();
    bool specVisible(const nextpilot::plotscope::workbench::ContributedStatus &spec) const;
    // 条目内容同步（含 codicon text/tooltip/点击命令/beak），声明期与运行态共用。
    void syncItem(const QString &id);

    QStatusBar *m_bar = nullptr;
    nextpilot::plotscope::statusbar::StatusbarService *m_service = nullptr;
    QHash<QString, StatusbarEntryLabel *> m_labels;
    // 临时消息条目（基准 status.message）：参与 LEFT 排布，不用 QStatusBar::showMessage，
    // 后者把文本直接画在 item 之上，会和常驻项叠在一起。
    QLabel *m_messageLabel = nullptr;
    WhenEvaluator m_whenEvaluator;
    CommandExecutor m_commandExecutor;
};

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::statusbar::StatusbarService>
    StatusbarSpecs{"statusbar.specs"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

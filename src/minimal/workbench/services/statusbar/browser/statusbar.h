#pragma once

// 状态栏服务契约：对位 VSCode `vs/workbench/services/statusbar/browser/statusbar.ts:17`
// 的 `IStatusbarService extends IStatusbarEntryContainer`，以及容器接口
// `vs/workbench/browser/parts/statusbar/statusbarPart.ts:43` 的 `IStatusbarEntryContainer`。
// 方法集、参数、语义按基准照抄；DOM 专属概念（HTMLElement/AuxiliaryWindow）在本仓单
// QStatusBar 场景无对位实体，属"基准有本仓无"的内容裁剪。

#include <QString>

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope::workbench {

// statusbar.ts:38 `const enum StatusbarAlignment { LEFT, RIGHT }`。
enum class StatusbarAlignment
{
    LEFT,
    RIGHT
};

enum class StatusbarEntryKind
{
    Standard,
    Warning,
    Error,
    Prominent,
    Remote,
    Offline
};

// statusbar.ts:142 `IStatusbarEntry`：纯运行时内容（name/text/ariaLabel/tooltip/color/...），
// 不含 id/alignment/priority——这些定位元数据在基准里是 `addEntry` 的参数（statusbarPart.ts:59），
// 由 ContributedStatus 承载（见本文件末尾）。类型名与字段名逐字对齐基准。
struct IStatusbarEntry
{
    QString name; // name: 短名（如 "Language Indicator"）
    // text: 显示文本。图标按基准内嵌为 codicon 语法 `$(id)`（如 `$(bell)`），见
    // vs/workbench/services/statusbar/browser/statusbar.ts:147 IStatusbarEntry.text。
    // 渲染层（statusbarPart）把 `$(id)` 解析成 :/icons/<id>.svg（Qt 无 codicon 字体的平台特例）。
    QString text;
    QString ariaLabel;                                      // ariaLabel: 屏幕阅读器文本
    QString role;                                           // role?: 辅助技术的交互角色，默认 "button"
    QString tooltip;                                        // tooltip?: 悬浮提示
    QString color;                                          // color?: 前景色（字符串 or ThemeColor）
    QString backgroundColor;                                // backgroundColor?: 背景色
    QString command;                                        // command?: 点击命令 id（空=不可点击）
    StatusbarEntryKind kind = StatusbarEntryKind::Standard; // kind?: 着色语义
    bool showBeak = false;                                  // showBeak?: 是否显示指示箭头
    bool showProgress = false; // showProgress?: 进度动画（基准 bool|'loading'|'syncing'，C++ 取布尔形）
    QString extensionId;       // extensionId?: 提供该条目的扩展 identifier
};

// statusbar.ts:114 `IStatusbarStyleOverride`：priority 小者优先。
struct IStatusbarStyleOverride
{
    int priority = 0;
    QString foreground;
    QString background;
    QString border;
};

// statusbar.ts:232 `IStatusbarEntryAccessor`：addEntry 返回的更新句柄（只留 update，
// dispose 由 base::IDisposable 提供；本仓 StatusBarItem 同时实现两者）。
class IStatusbarEntryAccessor : public nextpilot::plotscope::base::IDisposable
{
public:
    ~IStatusbarEntryAccessor() override = default;
    virtual void update(const IStatusbarEntry &properties) = 0;
};

// statusbarPart.ts:43 `IStatusbarEntryContainer` + statusbar.ts:17 `IStatusbarService`。
class IStatusbarService : public nextpilot::plotscope::base::IDisposable
{
public:
    ~IStatusbarService() override = default;

    // --- IStatusbarEntryContainer（statusbarPart.ts:43-111）---

    // addEntry(entry, id, alignment, priority) → IStatusbarEntryAccessor（statusbarPart.ts:59）。
    virtual IStatusbarEntryAccessor *addEntry(const IStatusbarEntry &entry, const QString &id,
                                              StatusbarAlignment alignment, int priority = 0) = 0;

    // isEntryVisible(id)（statusbarPart.ts:75）。
    virtual bool isEntryVisible(const QString &id) const = 0;
    // updateEntryVisibility(id, visible)（statusbarPart.ts:80）。
    virtual void updateEntryVisibility(const QString &id, bool visible) = 0;
    // overrideEntry(id, override) → IDisposable（statusbarPart.ts:85/258）。
    virtual nextpilot::plotscope::base::IDisposable *overrideEntry(const QString &id,
                                                                   const IStatusbarEntry &override) = 0;
    // overrideStyle(style) → IDisposable（statusbarPart.ts:110/789）。
    virtual nextpilot::plotscope::base::IDisposable *overrideStyle(const IStatusbarStyleOverride &style) = 0;

    // focus 相关（statusbarPart.ts:90-105）：本仓单 QStatusBar，未 attach 时 no-op。
    virtual void focus(bool preserveEntryFocus = true) = 0;
    virtual void focusNextEntry() = 0;
    virtual void focusPreviousEntry() = 0;
    virtual bool isEntryFocused() const = 0;

    // --- 本仓写入面（推模式，保留既有消费者；基准 statusbar.ts 无独立 push 面）---
    // 条目文案（推模式，不节流——限频是生产方的事）。
    virtual void updateEntry(const QString &id, const QString &text) = 0;
    // 瞬时消息（对位 QStatusBar::showMessage 的短时提示）。
    virtual void flash(const QString &text) = 0;
};

// 状态栏项运行时槽位（非 manifest 声明点）——StatusbarService 内部存储，addEntry 登记后落此表。
// 定位元数据 id/alignment/priority 对位基准 addEntry(entry, id, alignment, priority) 的入参
// （statusbarPart.ts:59），内容与基准 IStatusbarEntry 同形。VSCode 无 contributes.statusbar：
// 状态栏项一律走运行时 createStatusBarItem/addEntry，故此结构不承载任何 manifest 字段。
struct ContributedStatus
{
    QString id;                                              // addEntry 的 id 参数
    StatusbarAlignment alignment = StatusbarAlignment::LEFT; // addEntry 的 alignment 参数
    int priority = 0;                                        // addEntry 的 priority 参数
    QString when;                                            // 可见性表达式（空=总是显示）
    QString icon;                                            // Qt 图标名（基准用 $(icon) 内联 text，形式差异）
    IStatusbarEntry entry;                                   // 基准内容契约
};

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::IStatusbarService>
    StatusbarService{"statusbarService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

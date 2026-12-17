#pragma once

// 对位 VSCode `src/vs/platform/keybinding/common/keybinding.ts`（VSCode 1.148.0）。
//
// 语言映射：
//   - `string | null` 之外的 `args?: any` → `QVariant`；`ContextKeyExpression` → `contextkey::ContextKeyExpression`。
//   - `Promise<void> | undefined` → `std::optional<std::future<void>>`（无法启用保持模式时为 nullopt）。
//   - `ResolvedKeybinding[]` → `std::vector<std::shared_ptr<const base::ResolvedKeybinding>>`，
//     单值 `ResolvedKeybinding | undefined` → `std::shared_ptr<const ...>`（空指针承载 undefined）。
//   - `Event<void>` → `foundation::Event<void>`（空函数对象即 None）。
//   - `IContextKeyService` / `IContextKeyServiceTarget` 在本仓落在 `commands` 命名空间（上下文键服务现状）。
//
// 未实现（如实标注）：`abstractKeybindingService.ts` 依赖 `IntervalTimer`/`TimeoutTimer`（本仓无 `base/common/async`）、
// `IME`、`INotificationService` 的 `IStatusHandle`、`ITelemetryService` 与命令派发宿主，本仓无对应面，不建空壳。

#include "base/common/event.h"
#include "base/common/jsonSchema.h"
#include "base/common/keyCodes.h"
#include "base/common/keybindings.h"
#include "base/common/lifecycle.h"
#include "platform/contextkey/common/contextkey.h"
#include "platform/keybinding/common/keybindingResolver.h"
#include "platform/keybinding/common/resolvedKeybindingItem.h"

#include <QString>

#include <future>
#include <memory>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::keybinding {

// 对位 keybinding.ts:16 IUserFriendlyKeybinding。
struct IUserFriendlyKeybinding
{
    QString key;
    QString command;
    QVariant args;
    std::optional<QString> when;
    /**
     * 为 true 时该键位注册为系统级（OS 全局）快捷键，即使本应用不在前台也会触发。
     * 仅桌面端；web/服务端忽略。只对用户 `keybindings.json` 条目生效（扩展贡献的键位不生效）。
     */
    std::optional<bool> systemWide;
};

// 对位 keybinding.ts:29 IKeyboardEvent。
struct IKeyboardEvent
{
    bool ctrlKey = false;
    bool shiftKey = false;
    bool altKey = false;
    bool metaKey = false;
    bool altGraphKey = false;
    base::KeyCode keyCode = base::KeyCode::Unknown;
    QString code;
};

// 对位 keybinding.ts:41 KeybindingsSchemaContribution。
class KeybindingsSchemaContribution
{
public:
    virtual ~KeybindingsSchemaContribution() = default;

    base::Event<void> onDidChange; // 可空

    virtual std::vector<base::IJSONSchema> getSchemaAdditions() const = 0;
};

// 对位 keybinding.ts:49 IKeybindingService。
class IKeybindingService
{
public:
    virtual ~IKeybindingService() = default;

    virtual bool inChordMode() const = 0;

    virtual base::Event<void> onDidUpdateKeybindings() const = 0;

    /**
     * 返回零个、一个或多个（取决于键盘布局）。
     */
    virtual std::vector<std::shared_ptr<const base::ResolvedKeybinding>>
    resolveKeybinding(const base::Keybinding &keybinding) = 0;

    virtual std::shared_ptr<const base::ResolvedKeybinding>
    resolveKeyboardEvent(const IKeyboardEvent &keyboardEvent) = 0;

    virtual std::vector<std::shared_ptr<const base::ResolvedKeybinding>>
    resolveUserBinding(const QString &userBinding) = 0;

    /**
     * 解析并派发 `keyboardEvent`，调用对应命令。
     */
    virtual bool dispatchEvent(const IKeyboardEvent &e, commands::IContextKeyServiceTarget &target) = 0;

    /**
     * 解析并派发 `keyboardEvent`，但不调用命令、不改变内部状态。
     */
    virtual ResolutionResult softDispatch(const IKeyboardEvent &keyboardEvent,
                                          commands::IContextKeyServiceTarget &target) = 0;

    /**
     * 为该命令启用保持模式：仅当命令正在派发中（即在其 keydown 之后、keyup 之前）可行。
     *
     * 返回的 future 在保持结束时就绪；无法启用保持模式时返回 nullopt。
     */
    virtual std::optional<std::future<void>> enableKeybindingHoldMode(const QString &commandId) = 0;

    virtual void dispatchByUserSettingsLabel(const QString &userSettingsLabel,
                                             commands::IContextKeyServiceTarget &target) = 0;

    /**
     * 查命令的键位。要取「首选」键位用 `lookupKeybinding`。
     */
    virtual std::vector<std::shared_ptr<const base::ResolvedKeybinding>>
    lookupKeybindings(const QString &commandId) = 0;

    /**
     * 查命令的首选（最后定义）键位；命令未绑定时返回空指针。
     */
    virtual std::shared_ptr<const base::ResolvedKeybinding>
    lookupKeybinding(const QString &commandId, const commands::IContextKeyService *context = nullptr,
                     bool enforceContextCheck = false) = 0;

    virtual QString getDefaultKeybindingsContent() = 0;

    virtual std::vector<ResolvedKeybindingItem> getDefaultKeybindings() = 0;

    virtual std::vector<ResolvedKeybindingItem> getKeybindings() = 0;

    virtual int customKeybindingsCount() = 0;

    /**
     * 该按键事件是否会产出屏幕上可见的字符（如文本框内）。注意结果可能不准。
     */
    virtual bool mightProducePrintableCharacter(const IKeyboardEvent &event) = 0;

    virtual std::unique_ptr<base::IDisposable>
    registerSchemaContribution(KeybindingsSchemaContribution &contribution) = 0;

    virtual bool toggleLogging() = 0;

    /**
     * 给定 UI 元素 label 与命令 id，若有键位就追加到 label 后：
     * 命令存在且有键位时返回 `label (键位标签)`，否则原样返回 `label`。
     */
    virtual QString appendKeybinding(const QString &label, const std::optional<QString> &commandId,
                                     const commands::IContextKeyService *context = nullptr,
                                     bool enforceContextCheck = false) = 0;

    virtual QString _dumpDebugInfo() = 0;
    virtual QString _dumpDebugInfoJSON() = 0;
};

} // namespace nextpilot::plotscope::keybinding

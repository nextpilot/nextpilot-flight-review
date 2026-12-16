#pragma once

// 对位 VSCode `vs/platform/theme/common/iconRegistry.ts`（IIconRegistry / IconRegistry /
// IconContribution）。图标注册表：扩展与业务在装配期按 id 注册图标，工作台只按 id 取。
//
// 与基准的形态差异（C++ / Qt 语言差异，仅豁免实现形式，功能结果一致）：
//  - 基准 `defaults` 为 `ThemeIcon | IconDefinition`（codicon 字体字符），本仓以 `QIcon`
//    承载图标图像；
//  - 基准的图标字体注册（registerIconFont 等）与 JSON schema 发布无 Qt 对应机制、且本仓
//    无消费者，按「文件内容按本仓需要可裁剪」不实现。
// 其余契约——registerIcon 签名与「先到者为准 + 补 description」语义、deregisterIcon、
// getIcons、getIcon、onDidChange 触发时机——逐条对位基准 iconRegistry.ts:94-147/191-240。

#include <QHash>
#include "base/common/event.h"
#include "base/common/uri.h"
#include <QIcon>
#include <QVariant>
#include <variant>
#include <QString>

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "base/common/lifecycle.h"
#include "base/common/themables.h"

namespace nextpilot::plotscope::workbench {

// 对位基准 vs/base/common/themables.ts `ThemeIcon`：数据模型已在 base/common 落下，
// 本文件只复用，不再自定义同义结构（避免与基准分裂成两个"ThemeIcon"）。
using base::ThemeIcon;

// === 以下逐项对位 iconRegistry.ts 具名契约 ===
// 对位基准 iconRegistry.ts:89 IconFontSource。
struct IconFontSource
{
    foundation::URI location;
    QString format;
};

// 对位基准 iconRegistry.ts:61 IconFontDefinition。
struct IconFontDefinition
{
    std::optional<QString> weight;
    std::optional<QString> style;
    QList<IconFontSource> src;
};

// 对位基准 iconRegistry.ts:56 IconFontContribution。
struct IconFontContribution
{
    QString id;
    IconFontDefinition definition;
};

// 对位基准 iconRegistry.ts:29 IconDefinition。
struct IconDefinition
{
    std::optional<IconFontContribution> font;
    QString fontCharacter;
};

// 对位基准 iconRegistry.ts:27 IconDefaults = ThemeIcon | IconDefinition。
using IconDefaults = std::variant<base::ThemeIcon, IconDefinition>;

// 对位基准 iconRegistry.ts:94 IIconRegistry。
class IIconRegistry
{
public:
    virtual ~IIconRegistry() = default;
    virtual foundation::Event<void> onDidChange() const = 0;
    virtual base::ThemeIcon registerIcon(const QString &id, const QVariant &defaults,
                                         const std::optional<QString> &description = std::nullopt) = 0;
    virtual QVariant getIcon(const QString &id) const = 0;
    virtual QList<QString> getIcons() const = 0;
};

// 对位基准 iconRegistry.ts:35 `IconContribution`。
struct IconContribution
{
    QString id;
    std::optional<QString> description; // description: string | undefined
    QIcon defaults;                     // 基准 defaults（Qt 形态：QIcon 承载图标图像）
};

// 对位基准 iconRegistry.ts:94 `IIconRegistry`。进程级唯一实例由 instance() 提供，
// 对位基准 iconRegistry.ts:302 的模块级 `iconRegistry` 常量。
class IconRegistry
{
public:
    static IconRegistry &instance();

    // 对位基准 iconRegistry.ts:104/191 `registerIcon(id, defaults, description?): ThemeIcon`。
    // 先到者为准：已有 id 不覆盖 defaults；仅当新到 description 非空而旧值为空时补写并 fire。
    ThemeIcon registerIcon(const QString &id, const QIcon &defaults, const QString &description = QString());

    // 对位基准 iconRegistry.ts:109/223 `deregisterIcon(id): void`。
    void deregisterIcon(const QString &id);

    // 对位基准 iconRegistry.ts:114/234 `getIcons(): IconContribution[]`。
    QList<IconContribution> getIcons() const;

    // 对位基准 iconRegistry.ts:119/238 `getIcon(id): IconContribution | undefined`。
    std::optional<IconContribution> getIcon(const QString &id) const;

    // 对位基准 iconRegistry.ts:96 `onDidChange: Event<void>`；返回 IDisposable 句柄
    // （对位基准订阅返回 IDisposable），dispose 即撤销本次订阅。
    std::unique_ptr<base::IDisposable> onDidChange(std::function<void()> listener);

    IconRegistry(const IconRegistry &) = delete;
    IconRegistry &operator=(const IconRegistry &) = delete;

private:
    IconRegistry() = default;

    // 对位基准 iconRegistry.ts:162/218 的 Emitter.fire()：通知所有订阅者。
    void fireDidChange();

    QHash<QString, IconContribution> m_icons;
    std::vector<std::pair<std::size_t, std::function<void()>>> m_listeners; // key 用于撤销
    std::size_t m_nextListenerId = 0;
};

} // namespace nextpilot::plotscope::workbench

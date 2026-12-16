#pragma once

// 对位 VSCode `platform/accessibility/common/accessibility.ts`：
// AccessibilitySupport 枚举 + CONTEXT_ACCESSIBILITY_MODE_ENABLED 上下文键 + IAccessibilityService 契约。
// 方法名、枚举值逐字对齐基准 1.148.0。
//
// C++ 承载差异（结构性，非缺契约）：
//   - Event<T> 用 foundation::Event<void>；
//   - `alwaysUnderlineAccessKeys(): Promise<boolean>` → 同步 bool（本仓无异步配置读取）；
//   - `alert/status` 对本仓日志/状态栏（浏览器 ARIA live region 无对位）。

#include "base/common/event.h"
#include "platform/instantiation/common/instantiation.h"

#include <QMap>
#include <QVariant>
#include <QString>

#include <optional>

namespace nextpilot::plotscope::accessibility {

// 对位基准 `const enum AccessibilitySupport`（accessibility.ts:29）。
enum class AccessibilitySupport
{
    Unknown = 0, // 未知是否有屏幕阅读器（浏览器默认）
    Disabled = 1,
    Enabled = 2,
};

// 对位基准 `CONTEXT_ACCESSIBILITY_MODE_ENABLED`（accessibility.ts:40）：上下文键名。
constexpr const char *kContextAccessibilityModeEnabled = "accessibilityModeEnabled";

// 对位基准 IAccessibilityInformation（accessibility.ts:42）：控件 aria 标签数据契约。
struct IAccessibilityInformation
{
    QString label;
    std::optional<QString> role; // 基准 role?: string
};

// 对位基准 isAccessibilityInformation(obj: unknown)（accessibility.ts:47）类型守卫。
// C++ 无 unknown，以 QVariant 承载任意值：含字符串 label、role 缺省或字符串即为合法信息。
inline bool isAccessibilityInformation(const QVariant &obj)
{
    if (!obj.canConvert<QVariantMap>())
        return false;
    const QVariantMap candidate = obj.toMap();
    const auto label = candidate.constFind(QStringLiteral("label"));
    if (label == candidate.constEnd() || !label->canConvert<QString>())
        return false;
    const auto role = candidate.constFind(QStringLiteral("role"));
    return role == candidate.constEnd() || role->canConvert<QString>();
}

// 对位基准 IAccessibilityService（accessibility.ts:12）。
class IAccessibilityService
{
public:
    virtual ~IAccessibilityService() = default;

    virtual foundation::Event<void> onDidChangeScreenReaderOptimized() const = 0;
    virtual foundation::Event<void> onDidChangeReducedMotion() const = 0;
    virtual foundation::Event<void> onDidChangeReducedTransparency() const = 0;
    virtual foundation::Event<void> onDidChangeLinkUnderlines() const = 0;

    virtual bool alwaysUnderlineAccessKeys() const = 0;
    virtual bool isScreenReaderOptimized() const = 0;
    virtual bool isMotionReduced() const = 0;
    virtual bool isTransparencyReduced() const = 0;
    virtual AccessibilitySupport getAccessibilitySupport() const = 0;
    virtual void setAccessibilitySupport(AccessibilitySupport support) = 0;

    // 对位基准 alert(message) / status(message)：屏幕阅读器播报 / 状态播报。
    virtual void alert(const QString &message) = 0;
    virtual void status(const QString &message) = 0;
};

} // namespace nextpilot::plotscope::accessibility

namespace nextpilot::plotscope::workbench {
namespace Extensions {
// 对位基准 accessibility.ts 中 IAccessibilityService 的服务标识（去 k 前缀）。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::accessibility::IAccessibilityService>
    AccessibilityService{"accessibilityService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

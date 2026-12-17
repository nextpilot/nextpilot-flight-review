#pragma once

// 对位 VSCode `platform/accessibility/browser/accessibilityService.ts`：AccessibilityService 完整实现。
// 配置驱动四个开关（editor.accessibilitySupport / workbench.reduceMotion /
// workbench.reduceTransparency / accessibility.underlineLinks），三个变更事件，
// setAccessibilitySupport / alert / status。逐条对齐基准逻辑：
//   - isScreenReaderOptimized = config==on || (config==auto && support==Enabled)
//   - isMotionReduced         = config==on || (config==auto && system)
//   - isTransparencyReduced   = 同上
// C++ 结构性差异：浏览器 matchMedia（prefers-reduced-motion/transparency）无对位，
// 系统值以成员承载（构造默认 false，setSystem* 供宿主注入）；alert/status 落日志。

#include "platform/accessibility/common/accessibility.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"
// onConfigChanged 的参数类型 IConfigurationChangeEvent 与 IConfigurationService 都需要完整定义。
// 注意本仓配置契约虽落在 platform/configuration 头，类型却在 workbench 命名空间。
#include "platform/configuration/common/configuration.h"

#include <memory>
#include <QString>

namespace nextpilot::plotscope::accessibility {

// 基准 accessibilityService.ts:12 直接 import IConfigurationService / IConfigurationChangeEvent
// （configuration.ts:153 / :69）。本仓这两个契约落在 workbench 命名空间，按基准名引入使用。
using ::nextpilot::plotscope::workbench::IConfigurationChangeEvent;
using ::nextpilot::plotscope::workbench::IConfigurationService;

class AccessibilityService final : public IAccessibilityService, public base::IDisposable
{
public:
    explicit AccessibilityService(IConfigurationService *config);
    ~AccessibilityService() override;

    // IAccessibilityService
    foundation::Event<void> onDidChangeScreenReaderOptimized() const override { return m_screenReader.event(); }
    foundation::Event<void> onDidChangeReducedMotion() const override { return m_motion.event(); }
    foundation::Event<void> onDidChangeReducedTransparency() const override { return m_transparency.event(); }
    foundation::Event<void> onDidChangeLinkUnderlines() const override { return m_underline.event(); }

    bool alwaysUnderlineAccessKeys() const override { return false; }
    bool isScreenReaderOptimized() const override;
    bool isMotionReduced() const override;
    bool isTransparencyReduced() const override;
    AccessibilitySupport getAccessibilitySupport() const override { return m_support; }
    void setAccessibilitySupport(AccessibilitySupport support) override;
    void alert(const QString &message) override;
    void status(const QString &message) override;

    // 宿主注入系统偏好（对位 matchMedia 的 matches；浏览器无对位 API）。
    void setSystemMotionReduced(bool value);
    void setSystemTransparencyReduced(bool value);

    // IDisposable
    void dispose() override;

private:
    void onConfigChanged(const IConfigurationChangeEvent &event);
    QString configValue(const QString &key, const QString &fallback) const;

    IConfigurationService *m_config = nullptr;
    std::unique_ptr<base::IDisposable> m_configSub;

    AccessibilitySupport m_support = AccessibilitySupport::Unknown;
    bool m_systemMotionReduced = false;
    bool m_systemTransparencyReduced = false;
    bool m_disposed = false;

    foundation::Emitter<void> m_screenReader;
    foundation::Emitter<void> m_motion;
    foundation::Emitter<void> m_transparency;
    foundation::Emitter<void> m_underline;
};

} // namespace nextpilot::plotscope::accessibility

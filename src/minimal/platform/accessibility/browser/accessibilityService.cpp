#include "accessibilityService.h"

#include "platform/configuration/common/configuration.h"

#include <QDebug>

namespace nextpilot::plotscope::accessibility {

namespace {
// QLatin1String 常量：QStringLiteral() 只接受字面量，不接受 char* 变量；这里直接用
// QLatin1String 承载 key，getValue/affectsConfiguration 收 QString 时隐式转换。
const QLatin1String kAccessibilitySupport("editor.accessibilitySupport");
const QLatin1String kReduceMotion("workbench.reduceMotion");
const QLatin1String kReduceTransparency("workbench.reduceTransparency");
const QLatin1String kUnderlineLinks("accessibility.underlineLinks");
} // namespace

AccessibilityService::AccessibilityService(IConfigurationService *config) : m_config(config)
{
    if (m_config)
        m_configSub =
            m_config->onDidChangeConfiguration([this](const IConfigurationChangeEvent &e) { onConfigChanged(e); });
}

AccessibilityService::~AccessibilityService() { dispose(); }

QString AccessibilityService::configValue(const QString &key, const QString &fallback) const
{
    if (!m_config)
        return fallback;
    const QJsonValue v = m_config->getValue(key);
    return v.isString() ? v.toString() : fallback;
}

bool AccessibilityService::isScreenReaderOptimized() const
{
    const QString config = configValue(kAccessibilitySupport, QStringLiteral("auto"));
    return config == QLatin1String("on") ||
           (config == QLatin1String("auto") && m_support == AccessibilitySupport::Enabled);
}

bool AccessibilityService::isMotionReduced() const
{
    const QString config = configValue(kReduceMotion, QStringLiteral("auto"));
    return config == QLatin1String("on") || (config == QLatin1String("auto") && m_systemMotionReduced);
}

bool AccessibilityService::isTransparencyReduced() const
{
    const QString config = configValue(kReduceTransparency, QStringLiteral("auto"));
    return config == QLatin1String("on") || (config == QLatin1String("auto") && m_systemTransparencyReduced);
}

void AccessibilityService::setAccessibilitySupport(AccessibilitySupport support)
{
    if (m_support == support)
        return; // 基准：无变化不发事件。
    m_support = support;
    m_screenReader.fire();
}

void AccessibilityService::setSystemMotionReduced(bool value)
{
    if (m_systemMotionReduced == value)
        return;
    m_systemMotionReduced = value;
    m_motion.fire();
}

void AccessibilityService::setSystemTransparencyReduced(bool value)
{
    if (m_systemTransparencyReduced == value)
        return;
    m_systemTransparencyReduced = value;
    m_transparency.fire();
}

void AccessibilityService::alert(const QString &message)
{
    // 对位基准 base/browser/ui/aria/alert：屏幕阅读器播报；本仓落日志（无 ARIA live region）。
    qInfo().noquote() << "[a11y:alert]" << message;
}

void AccessibilityService::status(const QString &message) { qInfo().noquote() << "[a11y:status]" << message; }

void AccessibilityService::onConfigChanged(const IConfigurationChangeEvent &event)
{
    if (event.affectsConfiguration(kAccessibilitySupport))
        m_screenReader.fire();
    if (event.affectsConfiguration(kReduceMotion))
        m_motion.fire();
    if (event.affectsConfiguration(kReduceTransparency))
        m_transparency.fire();
    if (event.affectsConfiguration(kUnderlineLinks))
        m_underline.fire();
}

void AccessibilityService::dispose()
{
    if (m_disposed)
        return;
    m_disposed = true;
    m_configSub.reset();
    m_screenReader.dispose();
    m_motion.dispose();
    m_transparency.dispose();
    m_underline.dispose();
}

} // namespace nextpilot::plotscope::accessibility

#include "accessibilityStatus.h"

#include "platform/accessibility/common/accessibility.h"
#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "workbench/services/statusbar/browser/statusbar.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts
#include "platform/instantiation/common/instantiation.h"

#include <memory>

namespace nextpilot::plotscope::workbench {

namespace {
const QLatin1String kName("Screen Reader Mode");
const QLatin1String kText("Screen Reader Optimized");
const QLatin1String kCommand("showEditorScreenReaderNotification");
} // namespace

AccessibilityStatusContribution::AccessibilityStatusContribution(const instantiation::ServicesAccessor &accessor)
    : m_statusbar(accessor.get(Extensions::StatusbarSpecs)),
      m_accessibility(accessor.get(Extensions::AccessibilityService))
{
    if (!m_statusbar || !m_accessibility)
        return;

    // 本仓 Event 范式：先取 Event<void>（可调用对象），再以 listener 调用返回订阅句柄。
    m_changeSub = m_accessibility->onDidChangeScreenReaderOptimized()([this]() { refresh(); });
    refresh();
}

AccessibilityStatusContribution::~AccessibilityStatusContribution() { dispose(); }

void AccessibilityStatusContribution::refresh()
{
    const bool visible = m_accessibility && m_accessibility->isScreenReaderOptimized();
    if (visible && !m_item)
    {
        workbench::IStatusbarEntry e;
        e.name = kName;
        e.text = kText;
        e.ariaLabel = kText;
        e.command = kCommand;
        e.kind = workbench::StatusbarEntryKind::Prominent;
        m_item =
            m_statusbar->addEntry(e, QStringLiteral("status.editor.screenReaderMode"), StatusbarAlignment::RIGHT, 1006);
    }
    else if (!visible && m_item)
    {
        m_item->dispose();
        m_item = nullptr;
    }
}

void AccessibilityStatusContribution::dispose()
{
    // 撤销动作在 dispose() 里，unique_ptr 析构只 delete 不退订；accessibility 服务长寿命，
    // 误留捕获裸 this 的 listener 会 UAF。
    if (m_changeSub)
        m_changeSub->dispose();
    m_changeSub.reset();
    if (m_item)
    {
        m_item->dispose();
        m_item = nullptr;
    }
}

namespace {
struct AccessibilityStatusRegistration
{
    AccessibilityStatusRegistration() noexcept
    {
        registerWorkbenchContribution2(
            QStringLiteral("workbench.contrib.accessibilityStatus"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<AccessibilityStatusContribution>(a).release();
            },
            WorkbenchPhase::AfterRestored);
    }
};
[[maybe_unused]] const AccessibilityStatusRegistration g_accessibilityStatusRegistration;
} // namespace

} // namespace nextpilot::plotscope::workbench

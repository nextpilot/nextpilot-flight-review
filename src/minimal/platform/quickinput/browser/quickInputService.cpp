#include "platform/quickinput/browser/quickInputService.h"

namespace nextpilot::plotscope::quickinput {

QuickInputService::QuickInputService(QuickInputController *controller) : m_controller(controller), m_quickAccess(this)
{
}

QuickInputService::~QuickInputService() = default;

// 对位基准 quickInputService.ts:172 —— 委托给 controller.createQuickPick(options)。
std::unique_ptr<IQuickPick> QuickInputService::createQuickPick(bool useSeparators)
{
    return m_controller ? m_controller->createQuickPick(useSeparators) : nullptr;
}

// 对位基准 quickInput.ts:967 IQuickInputService.quickAccess。
IQuickAccessController &QuickInputService::quickAccess() { return m_quickAccess; }

void QuickInputService::setCentered(bool on) { m_controller->setCentered(on); }

// 对位基准 quickInputService.ts:163 —— 委托给 controller.pick(picks, options)。
std::vector<IQuickPickItem> QuickInputService::pick(const std::vector<QuickPickInput> &picks,
                                                    const PickOptions &options)
{
    return m_controller ? m_controller->pick(picks, options) : std::vector<IQuickPickItem>{};
}

} // namespace nextpilot::plotscope::quickinput

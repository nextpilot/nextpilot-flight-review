#pragma once

// quickInputService.h —— 对位 VSCode src/vs/platform/quickinput/browser/quickInputService.ts。
// 实现 IQuickInputService：createQuickPick() 造 QuickPick（共享一个 QuickInputController 宿主），
// pick() 用单个 QuickPick + 事件回路同步返回结果。

#include "platform/quickinput/browser/quickAccess.h"
#include "platform/quickinput/browser/quickInputController.h"
#include "platform/quickinput/common/quickInput.h"

#include <memory>

class QWidget;

namespace nextpilot::plotscope::quickinput {

class QuickInputService final : public IQuickInputService
{
public:
    // controller 由装配层创建（持 Workbench 窗口作 overlay 父）；service 不拥有 QWidget 生命周期。
    explicit QuickInputService(QuickInputController *controller);
    ~QuickInputService() override;

    std::unique_ptr<IQuickPick> createQuickPick(bool useSeparators = false) override;
    // 对位基准 config.quickInput.alignment：转发 controller 的 overlay 位置。
    void setCentered(bool on) override;
    bool isCentered() const override { return m_controller->isCentered(); }
    std::vector<IQuickPickItem> pick(const std::vector<QuickPickInput> &picks, const PickOptions &options) override;
    std::vector<IQuickPickItem> pick(const std::vector<QuickPickInput> &picks) { return pick(picks, PickOptions{}); }

    // 对位基准 quickInput.ts:967：service 持有 quickAccess，由其在 picker 上调度 provider。
    IQuickAccessController &quickAccess() override;

private:
    QuickInputController *m_controller;
    QuickAccessController m_quickAccess;
};

} // namespace nextpilot::plotscope::quickinput

#pragma once

// VSCode `workbench/services/dialogs/common/dialogService.ts` 的 C++ 对位。
//
// 基准：DialogService extends Disposable implements IDialogService，持有 DialogsModel，
// confirm/prompt/input/info/warn/error/about 全部经 model.show() 出队结果；skipDialogs()
// 在扩展开发测试里直接返回默认。本仓 C++ 同步承载：
//   - Promise<T> → 同步值；
//   - model.show() 触发 onWillShow，UI handler（BrowserDialogHandler）同步渲染并经 close 写回；
//   - 无 handler（headless）时 state 未关闭，用安全默认结果兑现（confirm 默认 false，
//     保持本仓既有 headless 契约；与基准 skipDialogs 返回 true 的差异属 headless 安全策略，
//     已在 vscode-alignment.md 登记）。

#include "platform/dialogs/common/dialogs.h"
#include "workbench/common/dialogs.h"

namespace nextpilot::plotscope::dialogs {

class DialogService final : public IDialogService
{
public:
    DialogService();
    ~DialogService() override;

    // 对位基准 DialogService.model（readonly）。
    workbench::DialogsModel &model() { return m_model; }
    const workbench::DialogsModel &model() const { return m_model; }

    bool hasDialog() const override;
    std::unique_ptr<base::IDisposable> onWillShowDialog(DialogListener listener) override;
    std::unique_ptr<base::IDisposable> onDidShowDialog(DialogListener listener) override;

    using IDialogService::confirm; // 暴露 confirm(message,title) 便捷重载（否则被同名虚函数隐藏）
    IConfirmationResult confirm(const IConfirmation &confirmation) override;
    IPromptResult prompt(const IPrompt &prompt) override;
    IInputResult input(const IInput &input) override;
    void about() override;

private:
    // headless 安全默认：没有 UI handler 兑现时用。
    IDialogResult safeDefault(const IDialogArgs &args) const;

    workbench::DialogsModel m_model;
};

} // namespace nextpilot::plotscope::dialogs

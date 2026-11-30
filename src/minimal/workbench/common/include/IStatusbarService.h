#pragma once

// 状态栏写入面（VSCode 对位 `IStatusbarService.updateEntry`）：
// 模块按条目 id 推文案，工作台渲染；未声明的 id 由实现忽略。
// 声明（specs）走 contributes.statusbar，本接口只管"推"。

#include <QString>

namespace nextpilot::plotscope::workbench {

class IStatusbarService
{
public:
    virtual ~IStatusbarService() = default;

    // 条目文案（推模式，不节流——限频是生产方的事）。
    virtual void updateEntry(const QString &id, const QString &text) = 0;
    // 瞬时消息（对位 QStatusBar::showMessage 的短时提示）。
    virtual void flash(const QString &text) = 0;
    // 活动栏徽标（VSCode 由 activitybar 部件消费；工作台内落 ActivitybarPart）。
    virtual void setActivityBadge(const QString &activityId, int count) = 0;
};

} // namespace nextpilot::plotscope::workbench

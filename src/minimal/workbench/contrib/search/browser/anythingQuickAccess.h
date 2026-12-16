#pragma once

// 对位 VSCode src/vs/workbench/contrib/search/browser/anythingQuickAccess.ts（1.148.0）
// 的 AnythingQuickAccessProvider：默认前缀（空前缀），把快速切换候选与工作区文件候选
// 放进同一面板，过滤与排序由 provider 自己做（基类已关掉 picker 自带的匹配与排序）。

#include <QString>

#include "platform/quickinput/browser/pickerQuickAccess.h"

namespace nextpilot::plotscope::workbench {

class AnythingQuickAccessProvider final : public quickinput::PickerQuickAccessProvider
{
public:
    AnythingQuickAccessProvider(QString placeholder, quickinput::PickerPicksFn getPicks);

    QString placeholder() const override { return m_placeholder; }

protected:
    quickinput::Picks getPicks(const QString &filter,
                               const quickinput::IQuickAccessProviderRunOptions &runOptions) override;

private:
    QString m_placeholder;
    quickinput::PickerPicksFn m_getPicks;
};

} // namespace nextpilot::plotscope::workbench

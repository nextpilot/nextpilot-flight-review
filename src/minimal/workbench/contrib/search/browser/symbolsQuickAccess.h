#pragma once

// 对位 VSCode src/vs/workbench/contrib/search/browser/symbolsQuickAccess.ts（1.148.0）
// 的 SymbolsQuickAccessProvider：'#' 前缀，在工作区所有文件里按符号名搜索；
// 过滤与排序由 provider 自己做，候选取数由壳注入（对位基类的 WorkspaceSymbolItem 检索）。

#include <QString>

#include "platform/quickinput/browser/pickerQuickAccess.h"

namespace nextpilot::plotscope::workbench {

class SymbolsQuickAccessProvider final : public quickinput::PickerQuickAccessProvider
{
public:
    SymbolsQuickAccessProvider(QString placeholder, quickinput::PickerPicksFn getPicks);

    QString placeholder() const override { return m_placeholder; }

protected:
    quickinput::Picks getPicks(const QString &filter,
                               const quickinput::IQuickAccessProviderRunOptions &runOptions) override;

private:
    QString m_placeholder;
    quickinput::PickerPicksFn m_getPicks;
};

} // namespace nextpilot::plotscope::workbench

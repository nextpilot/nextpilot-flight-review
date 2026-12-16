#include "workbench/contrib/search/browser/symbolsQuickAccess.h"

#include <utility>

namespace nextpilot::plotscope::workbench {

using quickinput::IQuickAccessProviderRunOptions;
using quickinput::PickerPicksFn;
using quickinput::Picks;

SymbolsQuickAccessProvider::SymbolsQuickAccessProvider(QString placeholder, PickerPicksFn getPicks)
    : PickerQuickAccessProvider(QStringLiteral("#")), m_placeholder(std::move(placeholder)),
      m_getPicks(std::move(getPicks))
{
}

Picks SymbolsQuickAccessProvider::getPicks(const QString &filter, const IQuickAccessProviderRunOptions &runOptions)
{
    if (m_getPicks)
        return m_getPicks(filter, runOptions);
    return {};
}

} // namespace nextpilot::plotscope::workbench

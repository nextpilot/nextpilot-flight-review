#include "workbench/contrib/search/browser/anythingQuickAccess.h"

#include <utility>

namespace nextpilot::plotscope::workbench {

using quickinput::IQuickAccessProviderRunOptions;
using quickinput::PickerPicksFn;
using quickinput::Picks;

AnythingQuickAccessProvider::AnythingQuickAccessProvider(QString placeholder, PickerPicksFn getPicks)
    : PickerQuickAccessProvider(QString()), m_placeholder(std::move(placeholder)), m_getPicks(std::move(getPicks))
{
}

Picks AnythingQuickAccessProvider::getPicks(const QString &filter, const IQuickAccessProviderRunOptions &runOptions)
{
    if (m_getPicks)
        return m_getPicks(filter, runOptions);
    return {};
}

} // namespace nextpilot::plotscope::workbench

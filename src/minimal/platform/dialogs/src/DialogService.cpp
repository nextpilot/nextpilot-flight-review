#include "dialogs/DialogService.h"

namespace nextpilot::plotscope::dialogs {

bool DialogService::confirm(const QString &, const QString &) { return false; }

void DialogService::show(const QString &, DialogSeverity, const QString &) {}

} // namespace nextpilot::plotscope::dialogs

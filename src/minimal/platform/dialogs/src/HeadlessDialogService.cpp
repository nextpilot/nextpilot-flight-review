#include "dialogs/HeadlessDialogService.h"

namespace nextpilot::plotscope::dialogs {

bool HeadlessDialogService::confirm(const QString &, const QString &) { return false; }

void HeadlessDialogService::show(const QString &, DialogSeverity, const QString &) {}

} // namespace nextpilot::plotscope::dialogs

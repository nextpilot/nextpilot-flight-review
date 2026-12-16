#include "workbench/services/extensions/browser/extensionsScannerService.h"

namespace nextpilot::plotscope::workbench {

void NativeProviderContribution::dispose()
{
    // 库常驻契约：不释放 provider 实例、不卸载库。v1 无卸载槽，
    // provider 实例存活至进程结束，与扫描器里的常驻库注册表同生命周期。
}

} // namespace nextpilot::plotscope::workbench

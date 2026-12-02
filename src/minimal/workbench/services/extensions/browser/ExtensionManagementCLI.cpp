#include "ExtensionManagementCLI.h"

#include "ExtensionScanner.h"
#include "NativeExtensionLoader.h"

#include <cstdio>

namespace nextpilot::plotscope::workbench {

int ExtensionManagementCLI::ls(const QString &root)
{
    const NativeScanReport report = scanNativeExtensions(root);
    for (const QString &dir : report.scannedDirs)
        std::printf("scanned %s\n", qPrintable(dir));
    for (const ParseIssue &issue : report.issues)
        std::printf("issue %s: %s\n", qPrintable(issue.keyPath), qPrintable(issue.message));
    for (const NativeExtensionCandidate &cand : report.candidates)
    {
        if (!cand.hasNative)
        {
            std::printf("extension %s version=%s kind=declarative\n", qPrintable(cand.identifier),
                        qPrintable(cand.version));
            continue;
        }
        // 加载结果即为"能不能用"判据：role 全匹配且 probe 通过才打 role-ok。
        const NativeLoadResult loaded = loadNativeProvider(cand.mainFilePath, cand.native.providers);
        if (loaded.error.isEmpty())
        {
            for (const NativeProvider &p : loaded.providers)
                std::printf("extension %s version=%s kind=native provider=%s role-ok\n", qPrintable(cand.identifier),
                            qPrintable(cand.version), qPrintable(p.providerId));
        }
        else
        {
            std::printf("extension %s version=%s kind=native load-error: %s\n", qPrintable(cand.identifier),
                        qPrintable(cand.version), qPrintable(loaded.error));
        }
    }
    std::printf("extensions: %d candidates: %d issues: %d\n", static_cast<int>(report.scannedDirs.size()),
                static_cast<int>(report.candidates.size()), static_cast<int>(report.issues.size()));
    return 0;
}

} // namespace nextpilot::plotscope::workbench

#pragma once

// 扩展管理命令行，对位 VSCode `src/vs/platform/extensionManagement/node/extensionManagementCLI.ts`
// 的 `ExtensionManagementCLI.ls()`（A0-M7d 起 `--list-extensions` 的判据输出）。
//
// 位置说明：VSCode 按 browser/node 分区放该类；本仓没有 node 概念（单进程 GUI + 一个 headless
// 产品各有入口），因此落在扩展服务的 browser 分区，与 `NativeExtensionLoader` 同目录。
// 本文件只承担 `--list-extensions`：扫描/校验/加载结果逐行打印，供 CI 断言；不安装、不卸载、
// 不改磁盘——那些能力在本仓尚未实现，不在此处预留空壳。

#include <QString>

namespace nextpilot::plotscope::workbench {

// 对位 `ExtensionManagementCLI.ls()`：打印 scanned / issue / extension 三类明细与汇总行；恒返回 0。
// 单条 manifest 校验失败只影响该扩展（记 issue 并跳过），不中断整体输出。
class ExtensionManagementCLI
{
public:
    static int ls(const QString &root);
};

} // namespace nextpilot::plotscope::workbench

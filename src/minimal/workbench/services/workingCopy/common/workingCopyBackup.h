#pragma once

// 对位 VSCode workbench/services/workingCopy/common/workingCopyBackup.ts。
//
// 基准该文件承载备份层的两份契约：IWorkingCopyBackup（:37，按 identifier 读回备份）与
// IResolvedWorkingCopyBackup（:15，解析后的备份 = value + meta）。C++ 侧实现类见同目录
// workingCopyBackupService.h（对位 common/workingCopyBackupService.ts）。

#include <QByteArray>

namespace nextpilot::plotscope::workbench {

// 对位基准 IResolvedWorkingCopyBackup（workingCopyBackup.ts:15）：解析后的备份 = value + meta。
struct IResolvedWorkingCopyBackup
{
    QByteArray value;
    QByteArray meta; // 对位 JSON meta（含 typeId），C++ 以原始 JSON 字节承载
};

} // namespace nextpilot::plotscope::workbench

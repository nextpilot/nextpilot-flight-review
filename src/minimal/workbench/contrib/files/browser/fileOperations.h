// fileOperations.h —— 文件操作共享实现（对位 VSCode fileService.copy 的递归语义）。
// E3 从 fileActions.contribution.cpp 匿名命名空间上提为共享头：fileActions 命令与
// explorer 拖拽（外部导入 / Ctrl 复制 / 树内移动回退）共用同一实现，避免双份漂移。

#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace nextpilot::plotscope::workbench::files {

// 目录递归复制（QDir 不提供目录树复制；含隐藏文件与符号链接）。
inline bool copyDirRecursive(const QString &src, const QString &dest)
{
    if (!QDir().mkpath(dest))
        return false;
    const QDir srcDir(src);
    for (const QFileInfo &e : srcDir.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries | QDir::Hidden))
    {
        const QString destPath = QDir(dest).filePath(e.fileName());
        if (e.isSymLink())
        {
            if (!QFile::link(e.symLinkTarget(), destPath))
                return false;
        }
        else if (e.isDir())
        {
            if (!copyDirRecursive(e.absoluteFilePath(), destPath))
                return false;
        }
        else if (!QFile::copy(e.absoluteFilePath(), destPath))
        {
            return false;
        }
    }
    return true;
}

} // namespace nextpilot::plotscope::workbench::files

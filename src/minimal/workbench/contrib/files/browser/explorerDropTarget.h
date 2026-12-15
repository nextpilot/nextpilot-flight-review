// explorerDropTarget.h —— E3 拖拽目标判定纯函数（对位 VSCode
// workbench/contrib/files/browser/fileCommands.ts findValidPasteFileTarget 的
// drop 分支：落在文件上取其父目录，落在目录上取该目录，落在根/空处取树根）。
// 纯函数不摸 Qt 视图：输入以绝对路径承载，可单测（test_explorer_dragdrop）。

#pragma once

#include <QString>
#include <QStringList>
#include <QFileInfo>
#include <QDir>

namespace nextpilot::plotscope::workbench::files {

// 对位基准 findValidPasteFileTarget(target: ExplorerItem) 的目标目录裁决：
//   target 是目录   → 该目录
//   target 是文件   → 其所在目录（基准：落在文件上粘到同级）
//   target 无效/空  → 树根
// 返回空串表示无有效目标（rootPath 也无效）。
inline QString dropTargetDirFor(const QString &rootPath, const QString &targetPath)
{
    if (!targetPath.isEmpty())
    {
        const QFileInfo info(targetPath);
        if (info.isDir())
            return info.absoluteFilePath();
        if (info.isFile())
            return info.absolutePath();
    }
    return QFileInfo(rootPath).isDir() ? QFileInfo(rootPath).absoluteFilePath() : QString();
}

// 对位基准 fileCommands.ts:572 的自包含防护（moveIntoSelf 同口径）：拖入自身或
// 自身子树无效——目录拖到自己下面会递归复制自己。
inline bool dropWouldEnterOwnSubtree(const QString &sourceDir, const QString &targetDir)
{
    if (sourceDir.isEmpty() || targetDir.isEmpty())
        return false;
    const QString src = QFileInfo(sourceDir).absoluteFilePath();
    const QString dst = QFileInfo(targetDir).absoluteFilePath();
    return dst == src || dst.startsWith(src + QLatin1Char('/'));
}

// 一次 drop 的完整裁决：给出拖拽源（绝对路径集）、drop 命中的目标行路径与树根，
// 返回目标目录；含自包含防护（任何源是目录且目标在其子树内 → 空串拒绝）。
inline QString findValidDropTarget(const QString &rootPath, const QString &targetPath, const QStringList &sources)
{
    const QString targetDir = dropTargetDirFor(rootPath, targetPath);
    if (targetDir.isEmpty())
        return QString();
    for (const QString &src : sources)
    {
        const QFileInfo info(src);
        if (info.isDir() && dropWouldEnterOwnSubtree(info.absoluteFilePath(), targetDir))
            return QString();
    }
    return targetDir;
}

} // namespace nextpilot::plotscope::workbench::files

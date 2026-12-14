// copyRelativePath.h —— 对位 VSCode copyRelativeFilePath 语义：
//   fileCommands.ts 的 copyPath(relative=true) 取相对 workspace folder 的路径。
// 本仓无多根工作区，对位树根（explorerResourceRoot）作为基。

#pragma once

#include <QString>
#include <QDir>
#include <QFileInfo>

namespace nextpilot::plotscope::workbench::files {

// root 行返回根名；root 子树内返回相对路径（"/" 分隔，对位 explorer.copyRelativePathSeparator 默认）；
// root 之外回退绝对路径。
inline QString relativePathForCopy(const QString &absolutePath, const QString &root)
{
    const QFileInfo info(absolutePath);
    if (root.isEmpty())
        return info.absoluteFilePath();
    const QFileInfo rootInfo(root);
    if (info.absoluteFilePath() == rootInfo.absoluteFilePath())
        return rootInfo.fileName();
    const QString rel = QDir(rootInfo.absoluteFilePath()).relativeFilePath(info.absoluteFilePath());
    if (rel.isEmpty() || rel.startsWith(QLatin1String("..")))
        return info.absoluteFilePath();
    return rel;
}

} // namespace nextpilot::plotscope::workbench::files

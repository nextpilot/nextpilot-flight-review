#pragma once

// fileActions.h —— 对位 VSCode `workbench/contrib/files/browser/fileActions.ts`。
// 基准把这些函数都写在同一文件里（旁边还有 deleteFileHandler / copyFileHandler /
// moveFileToTrashHandler 等 handler），本仓把其中的纯函数与回收站实现集中在此；
// 原先分散的 copyRelativePath.h / pasteTargetName.h / explorerDropTarget.h / trashFile.{h,cpp}
// 基准均无同层同名文件，已并回本文件。

#include "base/common/lifecycle.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/dialogs/common/dialogs.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::workbench::files {

// 对位 fileActions.ts:64/66 的命令 id 常量（基准常量名逐字沿用）。
// 字面量只留在本文件（fileActions.cpp），消费点（菜单/命令面板/键位表）引用常量。
constexpr const char *NEW_FILE_COMMAND_ID = "explorer.newFile";
constexpr const char *NEW_FOLDER_COMMAND_ID = "explorer.newFolder";

// 对位 fileActions.contribution.ts:150 copyPathCommand 的 relative 分支
//（fileCommands.ts copyPath(relative = true)）：取相对 workspace folder 的路径。
// 本仓无多根工作区，对位树根（explorerResourceRoot）作为基。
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

// 对位 fileActions.ts:355 incrementFileName（simple 模式）。
// paste 目标名冲突时按 explorer.incrementalNaming 默认值（simple）生成 "name copy(.ext)" 序列。
// 文件：name(.txt) => name copy(.txt)；目录无扩展名概念，整名作为前缀。
// 已是 copy 序列的继续递增（对位基准注释的样例）：
//   name copy 5(.txt) => name copy 6(.txt)
//   name copy(.txt)   => name copy 2(.txt)
inline QString incrementFileName(const QString &name, bool isFolder)
{
    QString prefix = name;
    QString extSuffix;
    if (!isFolder)
    {
        // 对位 extname(name)：含点；dotfile（".env"）dot==0 视为无扩展名。
        const int dot = name.lastIndexOf(QLatin1Char('.'));
        if (dot > 0)
        {
            extSuffix = name.mid(dot);
            prefix = name.left(dot);
        }
    }
    // 对位基准 suffixRegex：/^(.+ copy)( \d+)?$/。
    static const QRegularExpression suffixRegex(QStringLiteral("^(.+ copy)(?: (\\d+))?$"));
    const auto m = suffixRegex.match(prefix);
    if (m.hasMatch())
    {
        const QString g1 = m.captured(1);
        bool ok = true;
        const int number = m.captured(2).isEmpty() ? 1 : m.captured(2).toInt(&ok);
        if (!ok || number <= 0)
            return g1 + extSuffix; // 对位基准 number === 0 分支：退回无序号名
        return QStringLiteral("%1 %2").arg(g1).arg(number + 1) + extSuffix;
    }
    return prefix + QStringLiteral(" copy") + extSuffix;
}

// 对位 fileActions.ts:321 findValidPasteFileTarget 的目标目录裁决：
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

// 对位 fileActions.ts:321 findValidPasteFileTarget 的自包含防护（moveIntoSelf 同口径）：拖入自身或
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

// 对位 fileActions.ts:1036 moveFileToTrashHandler → platform/files/common/fileService.ts 的
// delete(resource, { useTrash: true })：files.enableTrash 默认 true，移入系统回收站；
// 只有 Shift+Delete / 永久删除才真删。
// 系统回收站能力是否可用（Linux: gio trash；Windows: SHFileOperation；macOS: ~/.Trash）。
bool trashAvailable();

// 把路径移入系统回收站；失败返回 false（调用方降级为永久删除并确认）。
bool moveToTrash(const QString &path);

// 对位基准 dialogService.input({inputs:[{type:text,value}]})：构造单输入框。
// 由 New File/New Folder（本文件）与 rename（contribution）共用。
dialogs::IInputResult inputText(dialogs::IDialogService *svc, const QString &title, const QString &message,
                                const QString &defaultValue);

// 注册 explorer.newFile / explorer.newFolder / explorer.openToSide / explorer.openWith
// （对位 fileActions.ts:984/991 registerAction2(NewFileAction/NewFolderAction) 与
// fileCommands.ts:354 OPEN_WITH / OPEN_TO_SIDE handler）。
// 基准 handler 直接读 ExplorerView 与服务实例；本仓这些状态由 fileActions.contribution
// 持有，按显式注入的参数承载（不新造基准里没有的聚合类型，也不在 home 里反查全局）。
//   currentParent   当前父目录（上下文键 + 视图求值）
//   openFocused     explorer.openToSide（单组降级为普通打开）
//   openWithFocused explorer.openWith（选型后打开）
//   dialog          无活动视图时的输入框
std::vector<std::unique_ptr<base::IDisposable>> registerFileActions(commands::CommandsRegistry &commands,
                                                                    std::function<QString()> currentParent,
                                                                    std::function<void()> openFocused,
                                                                    std::function<void()> openWithFocused,
                                                                    dialogs::IDialogService *dialog);

} // namespace nextpilot::plotscope::workbench::files

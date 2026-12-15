// fileActions.cpp —— 对位 VSCode `workbench/contrib/files/browser/fileActions.ts` 的
// 回收站路径（moveFileToTrashHandler → fileService.delete(resource, { useTrash: true })）。
// 平台实现：
//   Linux  → gio trash（XDG Trash 规范，GNOME/KDE 桌面标配）；
//   Windows → SHFileOperationW(FOF_ALLOWUNDO)：走回收站且不弹系统确认（确认已由本仓对话框承担）；
//   macOS  → 移入 ~/.Trash（同名增量避开）。
// 任一路径不可用/失败均返回 false，由调用方降级。

#include "fileActions.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

namespace nextpilot::plotscope::workbench::files {

#ifdef Q_OS_LINUX

bool trashAvailable() { return !QStandardPaths::findExecutable(QStringLiteral("gio")).isEmpty(); }

bool moveToTrash(const QString &path)
{
    if (!trashAvailable() || !QFileInfo::exists(path))
        return false;
    QProcess proc;
    proc.start(QStandardPaths::findExecutable(QStringLiteral("gio")), {QStringLiteral("trash"), path});
    if (!proc.waitForStarted(3000) || !proc.waitForFinished(30000))
    {
        proc.kill();
        return false;
    }
    return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
}

#elif defined(Q_OS_WIN)

bool trashAvailable()
{
    return true; // Windows 平台 SHFileOperation + FOF_ALLOWUNDO 恒可用
}

bool moveToTrash(const QString &path)
{
    if (!QFileInfo::exists(path))
        return false;
    // SHFileOperation 的 pFrom 要求双 null 结尾。
    QString p = QDir::toNativeSeparators(path);
    p.append(QChar(0));
    p.append(QChar(0));
    SHFILEOPSTRUCTW op{};
    op.wFunc = FO_DELETE;
    op.pFrom = reinterpret_cast<LPCWSTR>(p.utf16());
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
}

#else // Q_OS_OSX

bool trashAvailable() { return QFileInfo::exists(QDir::homePath() + QStringLiteral("/.Trash")); }

bool moveToTrash(const QString &path)
{
    if (!trashAvailable() || !QFileInfo::exists(path))
        return false;
    const QDir trashDir(QDir::homePath() + QStringLiteral("/.Trash"));
    const QFileInfo info(path);
    QString dest = trashDir.filePath(info.fileName());
    int seq = 2;
    while (QFile::exists(dest))
        dest = trashDir.filePath(QStringLiteral("%1 %2%3")
                                     .arg(info.completeBaseName())
                                     .arg(seq++)
                                     .arg(info.suffix().isEmpty() ? QString() : QStringLiteral(".") + info.suffix()));
    return QFile::rename(path, dest);
}

#endif

} // namespace nextpilot::plotscope::workbench::files

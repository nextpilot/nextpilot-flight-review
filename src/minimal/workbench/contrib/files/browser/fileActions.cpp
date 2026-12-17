// fileActions.cpp —— 对位 VSCode `workbench/contrib/files/browser/fileActions.ts` 的
// 回收站路径（moveFileToTrashHandler → fileService.delete(resource, { useTrash: true })）。
// 平台实现：
//   Linux  → gio trash（XDG Trash 规范，GNOME/KDE 桌面标配）；
//   Windows → SHFileOperationW(FOF_ALLOWUNDO)：走回收站且不弹系统确认（确认已由本仓对话框承担）；
//   macOS  → 移入 ~/.Trash（同名增量避开）。
// 任一路径不可用/失败均返回 false，由调用方降级。

#include "fileActions.h"

#include "fileConstants.h"   // 命令 id 常量（对位 fileConstants.ts:11/12）
#include "explorerViewlet.h" // activeExplorerView（行内新建的视图读回面）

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

// ---- 命令注册（对位 fileActions.ts:984/991 的 NewFile/NewFolder Action2，
//      以及 fileCommands.ts 的 OPEN_WITH / OPEN_TO_SIDE handler）----

dialogs::IInputResult inputText(dialogs::IDialogService *svc, const QString &title, const QString &message,
                                const QString &defaultValue)
{
    dialogs::IInput in;
    in.title = title;
    in.message = message;
    dialogs::IInputElement el;
    el.type = dialogs::IInputElement::Type::Text;
    el.value = defaultValue;
    in.inputs.append(el);
    return svc->input(in);
}

std::vector<std::unique_ptr<base::IDisposable>> registerFileActions(commands::CommandsRegistry &commands,
                                                                    std::function<QString()> currentParent,
                                                                    std::function<void()> openFocused,
                                                                    std::function<void()> openWithFocused,
                                                                    dialogs::IDialogService *dialog)
{
    std::vector<std::unique_ptr<base::IDisposable>> registrations;

    // New File... / New Folder...（fileActions.ts:984/991）：有活动视图走行内输入
    // （对位基准 ExplorerView 的 New File 流程：Enter 创建 / Escape 取消）；无活动视图
    // （headless 命令直调）降级 dialog 输入。父目录由注入的 currentParent 求值。
    commands::ICommandHandler newFile = [currentParent, dialog](const instantiation::ServicesAccessor &,
                                                                const QVariantMap &) -> QVariant {
        const QString parent = currentParent ? currentParent() : QString();
        if (parent.isEmpty())
            return QVariant();
        if (auto *view = activeExplorerView(); view && !view->isEmptyState())
        {
            view->startInlineCreateFile(parent);
            return QVariant();
        }
        const auto r =
            inputText(dialog, QStringLiteral("新建文件"), QStringLiteral("文件名"), QStringLiteral("新文件.txt"));
        if (!r.confirmed || r.values.isEmpty() || r.values.first().isEmpty())
            return QVariant();
        QFile f(QDir(parent).filePath(r.values.first()));
        if (f.open(QIODevice::WriteOnly))
        {
            f.close();
            return QVariant(parent);
        }
        return QVariant();
    };
    registrations.push_back(commands.registerCommand(QString::fromLatin1(NEW_FILE_COMMAND_ID), newFile));

    commands::ICommandHandler newFolder = [currentParent, dialog](const instantiation::ServicesAccessor &,
                                                                  const QVariantMap &) -> QVariant {
        const QString parent = currentParent ? currentParent() : QString();
        if (parent.isEmpty())
            return QVariant();
        if (auto *view = activeExplorerView(); view && !view->isEmptyState())
        {
            view->startInlineCreateFolder(parent);
            return QVariant();
        }
        const auto r =
            inputText(dialog, QStringLiteral("新建文件夹"), QStringLiteral("文件夹名"), QStringLiteral("新建文件夹"));
        if (!r.confirmed || r.values.isEmpty() || r.values.first().isEmpty())
            return QVariant();
        if (QDir(parent).mkdir(r.values.first()))
            return QVariant(parent);
        return QVariant();
    };
    registrations.push_back(commands.registerCommand(QString::fromLatin1(NEW_FOLDER_COMMAND_ID), newFolder));

    // Open With...（fileCommands.ts:354-370）：选编辑器后以该编辑器打开，不改关联。
    commands::ICommandHandler openWith = [openWithFocused](const instantiation::ServicesAccessor &,
                                                           const QVariantMap &) -> QVariant {
        if (openWithFocused)
            openWithFocused();
        return QVariant();
    };
    registrations.push_back(commands.registerCommand(QString::fromLatin1(OPEN_WITH_EXPLORER_COMMAND_ID), openWith));

    // Open to the Side：基准在侧组打开；本仓编辑器组由 IEditorService 统一打开。
    commands::ICommandHandler openToSide = [openFocused](const instantiation::ServicesAccessor &,
                                                         const QVariantMap &) -> QVariant {
        if (openFocused)
            openFocused();
        return QVariant();
    };
    registrations.push_back(commands.registerCommand(QString::fromLatin1(OPEN_TO_SIDE_COMMAND_ID), openToSide));

    return registrations;
}

} // namespace nextpilot::plotscope::workbench::files

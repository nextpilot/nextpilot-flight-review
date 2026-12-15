// fileActions.contribution.cpp —— 对位 VSCode
//   workbench/contrib/files/browser/fileActions.contribution.ts（菜单注册 498-690）
//   workbench/contrib/files/browser/fileActions.ts（命令 id / handler）
//   workbench/contrib/files/browser/fileConstants.ts（命令 id 常量）
// 把 explorer/context 与 editor/title/context 的标准菜单项按基准 group/order/when
// 注册到 MenuRegistry，并把每个命令的 handler 注册到 CommandsRegistry。
// 右键资源路径由 explorerViewlet 写入 explorerResourceFocused context key，handler 读取它。

#include "fileActions.contribution.h"

#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/dialogs/common/dialogs.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/instantiation/common/extensions.h"
#include "platform/files/common/files.h"
#include "editor/common/cursor/cursorMoveCommands.h"
#include "platform/clipboard/common/clipboardService.h"
#include "platform/quickinput/common/quickInput.h"                   // Extensions::QuickInputService
#include "workbench/common/editor.h"                                 // DEFAULT_EDITOR_ASSOCIATION（默认编辑器 id）
#include "workbench/services/editor/browser/editorResolverService.h" // Extensions::EditorResolverService
#include "workbench/services/editor/browser/openWithEditorPicker.h"  // OpenWithEditorPicker
#include "workbench/common/contributions.h"
#include "workbench/services/lifecycle/common/lifecycle.h" // WorkbenchPhase
#include "workbench/services/editor/common/editorService.h"
#include "workbench/services/editor/common/codeEditor.h"
#include "workbench/services/views/common/viewsService.h" // Extensions::ViewsService（refresh 命令先 openView）
#include "explorerViewlet.h"                              // activeExplorerView（refresh/collapse 命令的视图读回面）
#include "explorerFileContrib.h"                          // fileExplorerViewId（view == 该 id 的 view/title 条目）

#include "copyRelativePath.h" // copyRelativeFilePath：相对树根路径（对位基准 relative=true 语义）
#include "pasteTargetName.h"  // paste 重名增量命名（对位基准 incrementFileName simple 模式）
#include "trashFile.h"        // 删除入系统回收站（对位基准 files.enableTrash 路径）
#include "fileOperations.h"   // copyDirRecursive（E3 上提共享：paste 与拖拽同一实现）

// E3 ③：explorer.confirmDelete / incrementalNaming 配置消费。
#include "platform/configuration/common/configurationService.h"

#include <QApplication>
#include <QWidget>
#include <QClipboard>
#include <QKeyEvent>
#include <vector>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QMimeType>
#include <QDebug>
#include <memory>

namespace nextpilot::plotscope::workbench::files {
namespace ci = nextpilot::plotscope::commands;
namespace inst = nextpilot::plotscope::instantiation;

// ---- 命令 id：对位基准 fileActions.ts / fileConstants.ts 的常量值（逐字）----
namespace {
// compareFiles/compareSelected（fileConstants.ts:15-16）：diff 编辑器未落地，按铁律不注册空壳，
// 命令 id 常量与菜单项一并摘除（gap 在 [E0] 挂账，待 diff 编辑器回接）。

// 取当前聚焦代码编辑器（EditorContext 菜单项作用对象）。
// 对位基准 ICodeEditorService.getFocusedCodeEditor：焦点控件或其祖先实现 ICodeEditor 即为作用对象，
// 不按具体控件类型（原 QPlainTextEdit）判定——Scintilla 等任意编辑器都能承载这些命令。
nextpilot::plotscope::workbench::ICodeEditor *focusedCodeEditor()
{
    for (QWidget *widget = QApplication::focusWidget(); widget; widget = widget->parentWidget())
    {
        if (auto *editor = qobject_cast<nextpilot::plotscope::workbench::ICodeEditor *>(widget))
            return editor;
    }
    return nullptr;
}

QString focusedPath(ci::ContextKeyService *ctx)
{
    return ctx ? ctx->getValue(QStringLiteral("explorerResourceFocused")).toString() : QString();
}

// E3 ⑤：多选集读回（explorerResourceMultiSelection = QVariantList<QString>；视图在
// 键位分发/右键时写入）。空（headless/单选未写）回落 [focusedPath]——E1 单键语义不回退。
QStringList focusedPaths(ci::ContextKeyService *ctx)
{
    QStringList paths;
    const QVariant multi = ctx ? ctx->getValue(QStringLiteral("explorerResourceMultiSelection")) : QVariant();
    if (multi.isValid() && multi.canConvert<QStringList>())
    {
        for (const QString &p : multi.toStringList())
            if (!p.isEmpty())
                paths << p;
    }
    if (paths.isEmpty())
    {
        const QString single = focusedPath(ctx);
        if (!single.isEmpty())
            paths << single;
    }
    return paths;
}

// 对位基准 dialogService.input({...inputs:[{type:text,value}]})：构造单输入框。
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

// 目录递归复制：上提到 fileOperations.h（E3：paste 与拖拽共用同一实现）。
} // namespace

// ---- 命令 handler 的共享状态：复制/剪切源 + 比较源（对位基准 ExplorerService 的 cut/copy/compare 暂存）。
FileActionsContribution::FileActionsContribution(const inst::ServicesAccessor &accessor)
    : m_contextKeys(&ci::contextKeyService()), m_commands(&ci::commandsRegistry()), m_menus(&menuRegistry()),
      m_editorService(accessor.get(Extensions::EditorService)),
      m_editorResolver(accessor.get(Extensions::EditorResolverService)),
      m_viewsService(accessor.get(Extensions::ViewsService)),
      m_quickInput(accessor.get(quickinput::Extensions::QuickInputService)),
      m_dialogService(accessor.get(Extensions::DialogService)),
      m_clipboard(accessor.get(clipboard::Extensions::ClipboardService)),
      m_configuration(accessor.get(Extensions::ConfigSpecs))
{
    if (m_quickInput && m_editorResolver)
        m_openWithPicker = std::make_unique<OpenWithEditorPicker>(m_quickInput, m_editorResolver);
    if (!m_contextKeys || !m_commands || !m_menus)
        return;

    registerCommands();
    registerMenus();
}

void FileActionsContribution::dispose()
{
    for (auto &d : m_registrations)
        d.reset();
    m_registrations.clear();
}

void FileActionsContribution::reg(std::unique_ptr<base::IDisposable> d)
{
    if (d)
        m_registrations.push_back(std::move(d));
}

// ---- 命令 handler ----

void FileActionsContribution::registerCommands()
{
    // New File... / New Folder...（fileActions.ts:64-67）：E3 起走树内 inline 编辑
    // （对位基准 ExplorerView 的 New File 流程：行内输入 Enter 创建 / Escape 取消）；
    // 无活动视图（headless 命令直调）降级 dialog 输入。
    reg(m_commands->registerCommand(QStringLiteral("explorer.newFile"), [this](const QVariantMap &) {
        const QString parent = currentParent();
        if (parent.isEmpty())
            return QVariant();
        if (auto *view = files::activeExplorerView(); view && !view->isEmptyState())
        {
            view->startInlineCreateFile(parent);
            return QVariant();
        }
        const auto r = inputText(m_dialogService, QStringLiteral("新建文件"), QStringLiteral("文件名"),
                                 QStringLiteral("新文件.txt"));
        if (!r.confirmed || r.values.isEmpty() || r.values.first().isEmpty())
            return QVariant();
        QFile f(QDir(parent).filePath(r.values.first()));
        if (f.open(QIODevice::WriteOnly))
        {
            f.close();
            return QVariant(parent);
        }
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("explorer.newFolder"), [this](const QVariantMap &) {
        const QString parent = currentParent();
        if (parent.isEmpty())
            return QVariant();
        if (auto *view = files::activeExplorerView(); view && !view->isEmptyState())
        {
            view->startInlineCreateFolder(parent);
            return QVariant();
        }
        const auto r = inputText(m_dialogService, QStringLiteral("新建文件夹"), QStringLiteral("文件夹名"),
                                 QStringLiteral("新建文件夹"));
        if (!r.confirmed || r.values.isEmpty() || r.values.first().isEmpty())
            return QVariant();
        if (QDir(parent).mkdir(r.values.first()))
            return QVariant(parent);
        return QVariant();
    }));

    // Open With...：OpenWithEditorPicker 选编辑器，选完以该编辑器打开，不改关联。
    // 对位基准 fileCommands.ts:354-370（OPEN_WITH_EXPLORER_COMMAND_ID handler）。
    reg(m_commands->registerCommand(QStringLiteral("explorer.openWith"), [this](const QVariantMap &) {
        openWithFocused();
        return QVariant();
    }));
    // Open to the Side：基准在侧组打开；本仓编辑器组由 IEditorService 统一打开。
    reg(m_commands->registerCommand(QStringLiteral("explorer.openToSide"), [this](const QVariantMap &) {
        openFocused();
        return QVariant();
    }));

    // Cut / Copy（fileActions.ts cutFileHandler/copyFileHandler）：暂存路径集。
    // E3 ⑤ 多选：选中集参与剪切/复制（对位基准 getMultiSelectedResources）；
    // 单键 explorerResourceCopied 保持 E1 语义（取选中集首项），paste 兼容双通道。
    reg(m_commands->registerCommand(QStringLiteral("filesExplorer.cut"), [this](const QVariantMap &) {
        const QStringList paths = focusedPaths(m_contextKeys);
        QVariantList list;
        for (const QString &p : paths)
            list << p;
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopied"),
                           paths.isEmpty() ? QString() : paths.first());
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopiedList"), list);
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopiedIsCut"), true);
        // 基准键名（files.ts ExplorerResourceCut）：Escape=cancelCut 的 when 条件读这个键。
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCut"), true);
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("filesExplorer.copy"), [this](const QVariantMap &) {
        const QStringList paths = focusedPaths(m_contextKeys);
        QVariantList list;
        for (const QString &p : paths)
            list << p;
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopied"),
                           paths.isEmpty() ? QString() : paths.first());
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopiedList"), list);
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopiedIsCut"), false);
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCut"), false);
        return QVariant();
    }));
    // Paste（pasteFileHandler）：把暂存路径集复制/移动到当前目录。
    // 对位基准三处语义（fileCommands.ts: findValidPasteFileTarget）：
    //   ① cut → 移动（源删除，同盘 rename，失败回退复制+删除）；
    //   ② 目标名冲突 → explorer.incrementalNaming 消费（simple 增量循环；
    //      disabled → 确认覆盖；smart 基准差异走 simple 并在 [E0] 挂账 follow-up）；
    //   ③ 目录粘贴 → 递归复制/移动；粘贴进自身子树被拒绝（对位 moveIntoSelf 防护）。
    reg(m_commands->registerCommand(QStringLiteral("filesExplorer.paste"), [this](const QVariantMap &) {
        // E3 ③：explorer.incrementalNaming 消费（默认 simple；枚举逐字）。
        QString naming = QStringLiteral("simple");
        if (m_configuration)
        {
            const QJsonValue v = m_configuration->getValue(QStringLiteral("explorer.incrementalNaming"));
            if (v.isString() && !v.toString().isEmpty())
                naming = v.toString();
        }
        // smart 在排除项（跟随 simple 行为）；disabled → 目标存在即确认覆盖。
        const bool disabledNaming = naming == QStringLiteral("disabled");

        // 多选集（E3 ⑤）优先，空回落单键（E1 语义不回退）。
        QStringList sources;
        const QVariant copiedList = m_contextKeys->getValue(QStringLiteral("explorerResourceCopiedList"));
        if (copiedList.isValid() && copiedList.canConvert<QStringList>())
        {
            for (const QString &p : copiedList.toStringList())
                if (!p.isEmpty())
                    sources << p;
        }
        if (sources.isEmpty())
        {
            const QString single = m_contextKeys->getValue(QStringLiteral("explorerResourceCopied")).toString();
            if (!single.isEmpty())
                sources << single;
        }
        const bool cut = m_contextKeys->getValue(QStringLiteral("explorerResourceCopiedIsCut")).toBool();
        const QString destDir = currentParent();
        if (sources.isEmpty() || destDir.isEmpty())
            return QVariant();

        bool allOk = true;
        for (const QString &src : sources)
        {
            const QFileInfo info(src);
            if (info.isDir())
            {
                // 目录不得粘贴进自身或自身子树（对位基准 moveIntoSelf 防护；粘进自身会递归复制自己）。
                const QString srcAbs = info.absoluteFilePath();
                const QString destAbs = QFileInfo(destDir).absoluteFilePath();
                if (destAbs == srcAbs || destAbs.startsWith(srcAbs + QLatin1Char('/')))
                    continue;
            }
            QString name = info.fileName();
            QString dest = QDir(destDir).filePath(name);
            if (QFile::exists(dest))
            {
                if (disabledNaming)
                {
                    // incrementalNaming=disabled：目标已存在 → 确认覆盖（基准 prompt overwrite）。
                    const auto c = m_dialogService->confirm(QStringLiteral("%1 已存在，是否覆盖？").arg(name),
                                                            QStringLiteral("覆盖"));
                    if (!c.confirmed)
                        continue;
                }
                else
                {
                    // simple（含 smart 跟随）：增量命名循环。
                    while (QFile::exists(dest))
                    {
                        name = incrementFileName(name, info.isDir());
                        dest = QDir(destDir).filePath(name);
                    }
                }
            }
            bool ok = false;
            if (cut)
            {
                ok = QFile::rename(src, dest);
                if (!ok)
                {
                    ok = info.isDir() ? copyDirRecursive(src, dest) : QFile::copy(src, dest);
                    if (ok)
                        ok = info.isDir() ? QDir(src).removeRecursively() : QFile::remove(src);
                }
            }
            else
            {
                ok = info.isDir() ? copyDirRecursive(src, dest) : QFile::copy(src, dest);
            }
            allOk = allOk && ok;
        }
        if (cut)
        {
            // 剪切源已消费：清暂存（对位基准 pasteFileHandler 清 cut 状态）。
            m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopied"), QString());
            m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopiedList"), QVariantList());
            m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopiedIsCut"), false);
            m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCut"), false);
        }
        return QVariant(allOk);
    }));

    // Copy Path / Copy Relative Path（fileConstants.ts:18-19）。
    reg(m_commands->registerCommand(QStringLiteral("copyFilePath"), [this](const QVariantMap &) {
        const QString p = focusedPath(m_contextKeys);
        if (!p.isEmpty())
            QGuiApplication::clipboard()->setText(QFileInfo(p).absoluteFilePath());
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("copyRelativeFilePath"), [this](const QVariantMap &) {
        const QString p = focusedPath(m_contextKeys);
        if (!p.isEmpty())
        {
            // 对位基准 copyPath(relative=true)：相对 workspace folder（本仓=树根）路径。
            const QString root = m_contextKeys->getValue(QStringLiteral("explorerResourceRoot")).toString();
            QGuiApplication::clipboard()->setText(relativePathForCopy(QFileInfo(p).absoluteFilePath(), root));
        }
        return QVariant();
    }));

    // Rename...（fileActions.ts:54）：E3 起走树内 inline 编辑（默认选中 basename，
    // Enter 提交 / Escape 取消，对位基准 InlineEditInputBox）；无活动视图降级 dialog。
    reg(m_commands->registerCommand(QStringLiteral("renameFile"), [this](const QVariantMap &) {
        const QString p = focusedPath(m_contextKeys);
        if (p.isEmpty())
            return QVariant();
        if (auto *view = files::activeExplorerView(); view && !view->isEmptyState())
        {
            view->startInlineRename(p);
            return QVariant();
        }
        const QFileInfo info(p);
        const auto r = inputText(m_dialogService, QStringLiteral("重命名"), QStringLiteral("新名称"), info.fileName());
        if (!r.confirmed || r.values.isEmpty() || r.values.first().isEmpty())
            return QVariant();
        return QVariant(QFile::rename(p, QDir(info.absolutePath()).filePath(r.values.first())));
    }));

    // Delete / Move to Trash（fileActions.contribution.ts:668-690）：
    // 基准 deleteFile 默认走 trash（files.enableTrash=true），Shift+Delete / 永久删除才真删；
    // 本仓拆成两个 handler——moveFileToTrash 入回收站（不可用降级为确认后永久删除），
    // deleteFile 保持永久删除语义。E3 ③：explorer.confirmDelete 消费（默认 true）——
    // false 时不弹确认直接执行。E3 ⑤：选中集参与删除（逐项执行）。
    auto confirmDeleteSetting = [this]() -> bool {
        if (!m_configuration)
            return true;
        const QJsonValue v = m_configuration->getValue(QStringLiteral("explorer.confirmDelete"));
        return v.isBool() ? v.toBool() : true; // 默认 true（基准 schema 逐字）
    };
    auto permanentDeleteHandler = [](const QString &p) -> bool {
        const QFileInfo info(p);
        if (info.isDir())
            return QDir(p).removeRecursively();
        return QFile::remove(p);
    };
    auto deleteHandler = [this, permanentDeleteHandler, confirmDeleteSetting](const QVariantMap &) {
        const QStringList paths = focusedPaths(m_contextKeys);
        if (paths.isEmpty())
            return QVariant();
        if (confirmDeleteSetting())
        {
            const QString what =
                paths.size() == 1 ? QFileInfo(paths.first()).fileName() : QStringLiteral("%1 个项目").arg(paths.size());
            const auto c =
                m_dialogService->confirm(QStringLiteral("确定要删除 %1 吗？").arg(what), QStringLiteral("删除"));
            if (!c.confirmed)
                return QVariant();
        }
        bool ok = true;
        for (const QString &p : paths)
            ok = permanentDeleteHandler(p) && ok;
        return QVariant(ok);
    };
    auto trashHandler = [this, permanentDeleteHandler, confirmDeleteSetting](const QVariantMap &) {
        const QStringList paths = focusedPaths(m_contextKeys);
        if (paths.isEmpty())
            return QVariant();
        if (confirmDeleteSetting())
        {
            const QString what =
                paths.size() == 1 ? QFileInfo(paths.first()).fileName() : QStringLiteral("%1 个项目").arg(paths.size());
            const auto c = m_dialogService->confirm(QStringLiteral("确定要将 %1 移入回收站吗？").arg(what),
                                                    QStringLiteral("删除"));
            if (!c.confirmed)
                return QVariant();
        }
        // 回收站逐项尝试；不可用（无 gio / 平台 API 失败）降级前二次确认，不静默真删
        // （E1 语义保持：永久删除的降级确认不受 confirmDelete 关闭影响）。
        QStringList failed;
        for (const QString &p : paths)
            if (!files::moveToTrash(p))
                failed << p;
        if (failed.isEmpty())
            return QVariant(true);
        if (!m_dialogService)
            return QVariant(false);
        const auto c = m_dialogService->confirm(
            QStringLiteral("无法移入回收站，将永久删除 %1 个项目，是否继续？").arg(failed.size()),
            QStringLiteral("删除"));
        if (!c.confirmed)
            return QVariant();
        bool ok = true;
        for (const QString &p : failed)
            ok = permanentDeleteHandler(p) && ok;
        return QVariant(ok);
    };
    reg(m_commands->registerCommand(QStringLiteral("moveFileToTrash"), trashHandler));
    reg(m_commands->registerCommand(QStringLiteral("deleteFile"), deleteHandler));

    // Compare 系（fileConstants.ts:13-16）：diff 编辑器未落地前不注册 compareFiles/compareSelected
    // （基准 handler 是真实 diff，本仓按铁律禁止空壳）——菜单项一并摘除，gap 登记：
    //   在 [E0] 父 issue 评论挂账，待 diff 编辑器落地后按基准回接。
    // selectForCompare 仅维护 resourceSelectedForCompare context key（无用户可见承诺），保留注册。
    reg(m_commands->registerCommand(QStringLiteral("selectForCompare"), [this](const QVariantMap &) {
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("resourceSelectedForCompare"),
                           focusedPath(m_contextKeys));
        return QVariant();
    }));

    // ---- 键位命令（对位基准 handler；id 逐字）----
    // cancelCut（fileActions.contribution.ts:136-139 → explorerService.setToCopy([], true)）：
    // 清剪切暂存，恢复"普通复制"语义（对位基准把 cut 集合清空的语义）。
    reg(m_commands->registerCommand(QStringLiteral("filesExplorer.cancelCut"), [this](const QVariantMap &) {
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopied"), QString());
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCopiedIsCut"), false);
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("explorerResourceCut"), false);
        return QVariant();
    }));
    // openAndPassFocus（fileCommands.ts:131）：打开选中文件并把焦点交给编辑器。
    // 降级：单编辑组现状下 = 普通打开（openEditor 聚焦新页签）；多组 openEditors 到
    // SIDE_GROUP 的能力落地前按"打开"承载，gap 在 [E0] 挂账。
    reg(m_commands->registerCommand(QStringLiteral("explorer.openAndPassFocus"), [this](const QVariantMap &) {
        openFocused();
        return QVariant();
    }));
    // openFilePreserveFocus（fileActions.contribution.ts:142）：打开且焦点留在文件树。
    // 降级：本仓 openEditor 无 preserveFocus 选项，单编辑组下与普通打开一致；登记 gap。
    reg(m_commands->registerCommand(QStringLiteral("filesExplorer.openFilePreserveFocus"), [this](const QVariantMap &) {
        openFocused();
        return QVariant();
    }));

    // ---- 视图标题条命令（explorerView.ts ViewTitle 导航组；id/图标/order 对位基准）----
    // createFileFromExplorer / createFolderFromExplorer：基准 run 就是转发 NEW_FILE/NEW_FOLDER
    // 命令（explorerView.ts:1123/1146 executeCommand），对位 registerCommandAlias。
    reg(m_commands->registerCommandAlias(QStringLiteral("workbench.files.action.createFileFromExplorer"),
                                         QStringLiteral("explorer.newFile")));
    reg(m_commands->registerCommandAlias(QStringLiteral("workbench.files.action.createFolderFromExplorer"),
                                         QStringLiteral("explorer.newFolder")));
    // refreshFilesExplorer（explorerView.ts:1156）：基准 run = openView + explorerService.refresh()；
    // 本仓 refresh = 重建 QFileSystemModel 根并按旧展开集恢复（explorerViewlet.refreshTree）。
    reg(m_commands->registerCommand(QStringLiteral("workbench.files.action.refreshFilesExplorer"),
                                    [this](const QVariantMap &) {
                                        if (m_viewsService)
                                            (void)m_viewsService->openView(fileExplorerViewId());
                                        if (auto *view = files::activeExplorerView())
                                            view->refreshTree();
                                        return QVariant();
                                    }));
    // collapseExplorerFolders（explorerView.ts:1186）：基准 run = view.collapseAll()。
    reg(m_commands->registerCommand(QStringLiteral("workbench.files.action.collapseExplorerFolders"),
                                    [](const QVariantMap &) {
                                        if (auto *view = files::activeExplorerView())
                                            view->collapseAll();
                                        return QVariant();
                                    }));

    registerEditorCommands();
}

// ---- EditorContext 编辑区命令（对位 clipboard.ts:42/79/119、editorExtensions.ts:703）----

void FileActionsContribution::registerEditorCommands()
{
    // 作用对象：当前聚焦代码编辑器（ICodeEditor），对位基准 focused code editor。
    // 六条命令各自走基准自身的路径（不再把命令 id 当 handlerId 转发）：
    //   Cut       → trigger(undefined, Handler.Cut, undefined)                clipboard.ts:236
    //   Copy      → IClipboardService.writeText(选区文本)                      clipboard.ts:206
    //   Paste     → clipboardService.readText() → trigger('keyboard', Handler.Paste, {text})  clipboard.ts:326
    //   Undo      → editor.getModel().undo()                                 coreCommands.ts:2107
    //   Redo      → editor.getModel().redo()                                 coreCommands.ts:2122
    //   SelectAll → pushStackElement + CursorMoveCommands.selectAll + setCursorStates  coreCommands.ts:1899
    reg(m_commands->registerCommand(QStringLiteral("editor.action.clipboardCutAction"), [](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasTextFocus() || !editor->hasModel())
            return QVariant();
        editor->trigger(QString(), editor::Handler::Cut, QVariant());
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("editor.action.clipboardCopyAction"), [this](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasTextFocus() || !editor->hasModel())
            return QVariant();
        editor::ITextModel *model = editor->getModel();
        clipboard::IClipboardService *clipboard = m_clipboard;
        if (model == nullptr || clipboard == nullptr)
            return QVariant();
        const editor::core::Selection selection = editor->getSelection();
        if (selection.isEmpty())
            return QVariant();
        clipboard->writeText(model->getValueInRange(selection));
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("editor.action.clipboardPasteAction"), [this](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasTextFocus() || !editor->hasModel())
            return QVariant();
        clipboard::IClipboardService *clipboard = m_clipboard;
        if (clipboard == nullptr)
            return QVariant();
        // 对位 clipboard.ts:326：剪贴板文本经 payload.text 交给编辑器决定插入方式。
        QVariantMap payload;
        payload.insert(QStringLiteral("text"), clipboard->readText());
        editor->trigger(QStringLiteral("keyboard"), editor::Handler::Paste, payload);
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("editor.action.selectAll"), [this](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasModel())
            return QVariant();
        editor::IViewModel *viewModel = editor->_getViewModel();
        editor::ITextModel *model = editor->getModel();
        if (viewModel == nullptr || model == nullptr)
            return QVariant();
        // 对位 SelectAll.runCoreEditorCommand（coreCommands.ts:1899）：
        // pushStackElement → CursorMoveCommands.selectAll → setCursorStates('keyboard', Explicit, ...)。
        model->pushStackElement();
        const editor::CursorState primary = viewModel->getPrimaryCursorState();
        viewModel->setCursorStates(QStringLiteral("keyboard"), editor::CursorChangeReason::Explicit,
                                   {editor::cursor::CursorMoveCommands::selectAll(*viewModel, primary)});
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("undo"), [this](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasModel())
            return QVariant();
        if (editor::ITextModel *model = editor->getModel())
            model->undo();
        return QVariant();
    }));
    reg(m_commands->registerCommand(QStringLiteral("redo"), [this](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasModel())
            return QVariant();
        if (editor::ITextModel *model = editor->getModel())
            model->redo();
        return QVariant();
    }));
}

// ---- 菜单项注册（对位 fileActions.contribution.ts:498-690）----

void FileActionsContribution::registerMenus()
{
    const QString mid = MenuId::explorerContext();
    auto add = [this, mid](const QString &command, const QString &title, const QString &group, int order,
                           const QString &when) {
        RibbonMenuItem item(command, group, when, QVariant(), order, QStringLiteral("core.workbench.files"));
        item.label = title;
        reg(m_menus->appendMenuItem(mid, item));
    };

    // navigation（:498-535）
    add(QStringLiteral("explorer.newFile"), QStringLiteral("新建文件..."), QStringLiteral("navigation"), 4,
        QStringLiteral("explorerResourceIsFolder"));
    add(QStringLiteral("explorer.newFolder"), QStringLiteral("新建文件夹..."), QStringLiteral("navigation"), 6,
        QStringLiteral("explorerResourceIsFolder"));
    add(QStringLiteral("explorer.openToSide"), QStringLiteral("在侧边打开"), QStringLiteral("navigation"), 10,
        QStringLiteral("!explorerResourceIsFolder && explorerResourceFocused != ''"));
    add(QStringLiteral("explorer.openWith"), QStringLiteral("打开方式..."), QStringLiteral("navigation"), 20,
        QStringLiteral("!explorerResourceIsFolder && explorerResourceAvailableEditorIds == true"));

    // 3_compare（:537-556）：diff 编辑器未落地，按铁律摘除"比较/选择以比较"菜单项（gap 在 [E0] 挂账）。

    // 5_cutcopypaste（:558-587）
    add(QStringLiteral("filesExplorer.cut"), QStringLiteral("剪切"), QStringLiteral("5_cutcopypaste"), 8,
        QStringLiteral("!explorerResourceIsRoot && explorerResourceReadonly == false"));
    add(QStringLiteral("filesExplorer.copy"), QStringLiteral("复制"), QStringLiteral("5_cutcopypaste"), 10,
        QStringLiteral("!explorerResourceIsRoot"));
    add(QStringLiteral("filesExplorer.paste"), QStringLiteral("粘贴"), QStringLiteral("5_cutcopypaste"), 20,
        QStringLiteral("explorerResourceIsFolder && explorerResourceReadonly == false"));

    // 6_copypath（:623-635）
    add(QStringLiteral("copyFilePath"), QStringLiteral("复制路径"), QStringLiteral("6_copypath"), 10, QString());
    add(QStringLiteral("copyRelativeFilePath"), QStringLiteral("复制相对路径"), QStringLiteral("6_copypath"), 20,
        QString());

    // 7_modification（:657-690）
    add(QStringLiteral("renameFile"), QStringLiteral("重命名..."), QStringLiteral("7_modification"), 10,
        QStringLiteral("!explorerResourceIsRoot && explorerResourceReadonly == false"));
    add(QStringLiteral("moveFileToTrash"), QStringLiteral("删除"), QStringLiteral("7_modification"), 20,
        QStringLiteral("!explorerResourceIsRoot && explorerResourceMoveableToTrash == true"));
    add(QStringLiteral("deleteFile"), QStringLiteral("永久删除"), QStringLiteral("7_modification"), 20,
        QStringLiteral("!explorerResourceIsRoot && explorerResourceMoveableToTrash == false"));

    // editor/title/context（页签右键，对位 editor.contribution.ts:421-435 的
    // Editor Title Context Menu 段）：Close / Close Others / Close to the Right /
    // Close Saved / Close All / Reopen With。命令由 workbench.contribution 声明、
    // workbench.cpp 按 id 路由到 EditorPart 的批量关闭实现（U3）；页签右键通道在
    // workbench.cpp 接好（menuId=EditorTitleContext），并注入下列 when 键。
    const QString emid = MenuId::editorTitleContext();
    auto addEditor = [this, emid](const QString &command, const QString &title, const QString &group, int order,
                                  const QString &when) {
        RibbonMenuItem item(command, group, when, QVariant(), order, QStringLiteral("core.workbench.files"));
        item.label = title;
        reg(m_menus->appendMenuItem(emid, item));
    };
    // 关闭类（对位 editor.contribution.ts:421-425）：group 1_close，order 10..50。
    // Close Others 的 precondition 是组内编辑器数 != 1；Close to the Right 要求当前
    // 不是最后一个。两者按基准用 when 过滤，不满足时不显示，避免死键。
    addEditor(QStringLiteral("workbench.action.closeActiveEditor"), QStringLiteral("关闭"), QStringLiteral("1_close"),
              10, QString());
    addEditor(QStringLiteral("workbench.action.closeOtherEditors"), QStringLiteral("关闭其他"),
              QStringLiteral("1_close"), 20, QStringLiteral("editorGroupEditorsCount != 1"));
    addEditor(QStringLiteral("workbench.action.closeEditorsToTheRight"), QStringLiteral("关闭右侧编辑器"),
              QStringLiteral("1_close"), 30, QStringLiteral("activeEditorLastInGroup != true"));
    addEditor(QStringLiteral("workbench.action.closeUnmodifiedEditors"), QStringLiteral("关闭已保存的编辑器"),
              QStringLiteral("1_close"), 40, QString());
    addEditor(QStringLiteral("workbench.action.closeEditorsInGroup"), QStringLiteral("全部关闭"),
              QStringLiteral("1_close"), 50, QString());
    // Save / Save As：本仓把文件保存入口也放进页签右键（对位 fileActions.contribution.ts:182-185
    // appendEditorTitleContextMenuItem 的文件项，基准里这组由 files contribution 贡献）。
    addEditor(QStringLiteral("workbench.action.files.save"), QStringLiteral("保存"), QStringLiteral("2_save"), 10,
              QString());
    addEditor(QStringLiteral("workbench.action.files.saveAs"), QStringLiteral("另存为..."), QStringLiteral("2_save"),
              20, QString());
    // Reopen Editor With...（对位 editor.contribution.ts:426）
    // group 1_open / order 10 / when activeEditorAvailableEditorIds。
    addEditor(QStringLiteral("workbench.action.reopenWithEditor"), QStringLiteral("重新打开编辑器方式..."),
              QStringLiteral("1_open"), 10, QStringLiteral("activeEditorAvailableEditorIds == true"));

    // editor/title（组标题栏"..."动作菜单，对位 editor.contribution.ts:514-521 的
    // MenuId.EditorTitle）：与页签右键是两个独立菜单。基准该项含 Show Opened Editors /
    // Close All / Close Saved / Maximize Group / Lock Group / Configure Editors。
    // 本仓只挂已有真实命令的 Close All / Close Saved（U3 已实装的批量关闭）；其余
    // 项无对应命令，按铁律不造假 UI，作为已知 gap 登记在 docs/design/vscode-alignment.md。
    const QString etMid = MenuId::editorTitle();
    auto addEditorTitle = [this, etMid](const QString &command, const QString &title, const QString &group, int order) {
        RibbonMenuItem item(command, group, QString(), QVariant(), order, QStringLiteral("core.workbench.files"));
        item.label = title;
        reg(m_menus->appendMenuItem(etMid, item));
    };
    addEditorTitle(QStringLiteral("workbench.action.closeEditorsInGroup"), QStringLiteral("全部关闭"),
                   QStringLiteral("5_close"), 10);
    addEditorTitle(QStringLiteral("workbench.action.closeUnmodifiedEditors"), QStringLiteral("关闭已保存的编辑器"),
                   QStringLiteral("5_close"), 20);

    // ---- 视图标题条（对位 explorerView.ts ViewTitle 导航组：New File(10)/New Folder(20)/
    // Refresh(30)/Collapse(40)，图标 codicon new-file/new-folder/refresh/collapse-all，
    // when = view == workbench.explorer.fileView；基准前两条 f1:false，后两条 f1:true）----
    const QString explorerViewWhen = QStringLiteral("view == ") + fileExplorerViewId();
    auto viewTitleAction = [&](const QString &id, const QString &title, const QString &icon, int order, bool f1) {
        // 命令元数据：viewPane::titleActions 从 presentation 取 title/icon。
        ci::CommandPresentation meta;
        meta.id = id;
        meta.title = title;
        meta.icon = icon;
        meta.provider = fileExplorerOwner();
        (void)m_commands->addCommandPresentation(meta);
        RibbonMenuItem item(id, QStringLiteral("navigation"), explorerViewWhen, QVariant(), order, fileExplorerOwner());
        reg(m_menus->appendMenuItem(MenuId::viewTitle(), item));
        // f1:true 的命令进命令面板（对位基准 registerAction2 f1）。
        // presentation 已在上面登记（按 id 唯一），这里只补面板菜单条目。
        if (f1)
        {
            RibbonMenuItem palette(id, QString(), QString(), QVariant(), 0, fileExplorerOwner());
            reg(m_menus->appendMenuItem(MenuId::commandPalette(), palette));
        }
    };
    viewTitleAction(QStringLiteral("workbench.files.action.createFileFromExplorer"), QStringLiteral("New File..."),
                    QStringLiteral("new-file"), 10, false);
    viewTitleAction(QStringLiteral("workbench.files.action.createFolderFromExplorer"), QStringLiteral("New Folder..."),
                    QStringLiteral("new-folder"), 20, false);
    viewTitleAction(QStringLiteral("workbench.files.action.refreshFilesExplorer"), QStringLiteral("Refresh Explorer"),
                    QStringLiteral("refresh"), 30, true);
    viewTitleAction(QStringLiteral("workbench.files.action.collapseExplorerFolders"),
                    QStringLiteral("Collapse Folders in Explorer"), QStringLiteral("collapse-all"), 40, true);

    // ---- 命令面板（对位基准 appendToCommandPalette，fileActions.contribution.ts:233-300；
    // title/category 逐字；本仓已落地的命令才贡献，save/compare 系不造空壳）----
    auto paletteEntry = [&](const QString &id, const QString &title, const QString &category) {
        ci::CommandPresentation meta;
        meta.id = id;
        meta.title = title;
        meta.category = category;
        meta.provider = fileExplorerOwner();
        (void)m_commands->addCommandPresentation(meta);
        RibbonMenuItem item(id, QString(), QString(), QVariant(), 0, fileExplorerOwner());
        reg(m_menus->appendMenuItem(MenuId::commandPalette(), item));
    };
    paletteEntry(QStringLiteral("explorer.newFile"), QStringLiteral("New File..."), QStringLiteral("File"));     // :283
    paletteEntry(QStringLiteral("explorer.newFolder"), QStringLiteral("New Folder..."), QStringLiteral("File")); // :289
    paletteEntry(QStringLiteral("copyFilePath"), QStringLiteral("Copy Path of Active File"),
                 QStringLiteral("File")); // :233
    paletteEntry(QStringLiteral("copyRelativeFilePath"), QStringLiteral("Copy Relative Path of Active File"),
                 QStringLiteral("File")); // :238

    // ---- OPEN EDITORS 右键菜单（对位基准 MenuId.OpenEditorsContext 消费；E3 ②）----
    // 项集按"本仓已有真实命令"裁剪（铁律不造空壳）：保存/关闭/复制路径。
    // 条目激活（列表点击/右键命中）由 explorerViewlet 在弹菜单前完成——关闭命令
    // workbench.action.closeActiveEditor 作用于当前激活页签。
    const QString oeMid = MenuId::openEditorsContext();
    auto addOpenEditors = [this, oeMid](const QString &command, const QString &title, const QString &group, int order) {
        RibbonMenuItem item(command, group, QString(), QVariant(), order, QStringLiteral("core.workbench.files"));
        item.label = title;
        reg(m_menus->appendMenuItem(oeMid, item));
    };
    addOpenEditors(QStringLiteral("workbench.action.files.save"), QStringLiteral("保存"), QStringLiteral("1_save"), 10);
    addOpenEditors(QStringLiteral("copyFilePath"), QStringLiteral("复制路径"), QStringLiteral("9_copy"), 10);
    addOpenEditors(QStringLiteral("workbench.action.closeActiveEditor"), QStringLiteral("关闭"),
                   QStringLiteral("1_close"), 10);

    registerEditorContextMenus();
}

// ---- EditorContext 编辑区菜单项（对位 clipboard.ts 的 MenuId.EditorContext menuOpts）----

void FileActionsContribution::registerEditorContextMenus()
{
    const QString mid = MenuId::editorContext();
    auto add = [this, mid](const QString &command, const QString &title, const QString &group, int order,
                           const QString &when) {
        RibbonMenuItem item(command, group, when, QVariant(), order, QStringLiteral("core.workbench.files"));
        item.label = title;
        reg(m_menus->appendMenuItem(mid, item));
    };

    // 撤销/重做（EditorAction 默认 EditorContext 组，对位 editorExtensions.ts:360-380 的默认 menuId）。
    add(QStringLiteral("undo"), QStringLiteral("撤销"), QStringLiteral("1_undo"), 1, QString());
    add(QStringLiteral("redo"), QStringLiteral("重做"), QStringLiteral("1_undo"), 2, QString());
    // 剪切/复制/粘贴：group '9_cutcopypaste'（clipboard.ts:27），order 1/2/4，
    // Cut/Paste 带 writable 前置（clipboard.ts:63/135），本仓用 editorWritable 键承载。
    add(QStringLiteral("editor.action.clipboardCutAction"), QStringLiteral("剪切"), QStringLiteral("9_cutcopypaste"), 1,
        QStringLiteral("editorWritable == true"));
    add(QStringLiteral("editor.action.clipboardCopyAction"), QStringLiteral("复制"), QStringLiteral("9_cutcopypaste"),
        2, QString());
    add(QStringLiteral("editor.action.clipboardPasteAction"), QStringLiteral("粘贴"), QStringLiteral("9_cutcopypaste"),
        4, QStringLiteral("editorWritable == true"));
    // 全选（editorExtensions.ts:703，group '9_select'）。
    add(QStringLiteral("editor.action.selectAll"), QStringLiteral("全选"), QStringLiteral("9_select"), 1, QString());
}

// ---- 辅助 ----

QString FileActionsContribution::currentParent() const
{
    const QString p = focusedPath(m_contextKeys);
    if (p.isEmpty())
        return QString();
    const QFileInfo info(p);
    return info.isDir() ? info.absoluteFilePath() : info.absolutePath();
}

void FileActionsContribution::openFocused() const
{
    const QString p = focusedPath(m_contextKeys);
    if (p.isEmpty() || !m_editorService)
        return;
    const QFileInfo info(p);
    if (!info.isFile())
        return;
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(info, QMimeDatabase::MatchDefault);
    const IResourceEditorInput ref{info.absoluteFilePath(), mime.name(), info.fileName()};
    QString viewType = m_editorService->editorViewTypeFor(ref);
    // 文本一律由默认编辑器承载；兜底用 DEFAULT_EDITOR_ASSOCIATION.id，
    // 不再用已死的 workbench.editor.text / editor.scintilla（全仓无注册，打开会无反应）。
    if (viewType.isEmpty())
        viewType = QString::fromLatin1(workbench::DEFAULT_EDITOR_ASSOCIATION.id);
    (void)m_editorService->openEditor(viewType, ref);
}

// explorer.openWith：右键资源 → OpenWithEditorPicker.pick → 以选中 viewType 打开。
// 对位基准 fileCommands.ts:358-367：picker.pick({resource}) 返回 options.override → openEditor。
// 默认 pick 不写关联；只有 picker 内齿轮项才写（对位 openWithEditorPicker.ts:73-81）。
void FileActionsContribution::openWithFocused() const
{
    const QString p = focusedPath(m_contextKeys);
    if (p.isEmpty() || !m_editorService || !m_openWithPicker)
        return;
    const QFileInfo info(p);
    if (!info.isFile())
        return;
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(info, QMimeDatabase::MatchDefault);
    const IResourceEditorInput ref{info.absoluteFilePath(), mime.name(), info.fileName()};
    const QString currentViewType = m_editorService->editorViewTypeFor(ref);
    const auto result = m_openWithPicker->pick(ref, {}, currentViewType);
    if (!result.viewType.isEmpty())
        (void)m_editorService->openEditor(result.viewType, ref);
}

// 进程级注册（对位基准 registerWorkbenchContribution2(FileActionsContribution, WorkbenchPhase.AfterRestored)）。
namespace {
struct FileActionsRegistration
{
    FileActionsRegistration()
    {
        registerWorkbenchContribution2(
            QStringLiteral("core.workbench.files.actions"),
            [](const inst::ServicesAccessor &a) { return std::make_unique<FileActionsContribution>(a).release(); },
            WorkbenchPhase::AfterRestored);
    }
};
const FileActionsRegistration g_fileActionsRegistration;
} // namespace

// ---------------------------------------------------------------------------
// 文件树键位表（对位基准 fileActions.contribution.ts 键位规则 + fileCommands.ts 的
// Enter/Ctrl+Enter open 命令）：键 → 命令 id 纯映射，when 谓词由调用处（视图键位
// 分发器）从 context key / QFileInfo 求值后以 ExplorerKeyState 传入。
// ---------------------------------------------------------------------------
QString explorerCommandForKey(const QKeyEvent &event, const ExplorerKeyState &state)
{
    // 基准条件总纲：键位规则全部要求 FilesExplorerFocus（列表有聚焦资源）。
    if (!state.hasFocusPath)
        return QString();

    const Qt::KeyboardModifiers mods = event.modifiers();
    const bool onlyShift = mods == Qt::ShiftModifier;
    const bool onlyCtrl = mods == Qt::ControlModifier;

    if (event.key() == Qt::Key_F2 && mods == Qt::NoModifier && !state.isRoot && state.writable)
        return QStringLiteral("renameFile");
    if (event.key() == Qt::Key_Delete && mods == Qt::NoModifier)
        return state.trashable ? QStringLiteral("moveFileToTrash") : QStringLiteral("deleteFile");
    if (event.key() == Qt::Key_Delete && onlyShift)
        return QStringLiteral("deleteFile");
    if (event.key() == Qt::Key_X && onlyCtrl && !state.isRoot && state.writable)
        return QStringLiteral("filesExplorer.cut");
    if (event.key() == Qt::Key_C && onlyCtrl && !state.isRoot)
        return QStringLiteral("filesExplorer.copy");
    if (event.key() == Qt::Key_V && onlyCtrl && state.writable)
        return QStringLiteral("filesExplorer.paste");
    if (event.key() == Qt::Key_Escape && mods == Qt::NoModifier && state.cut)
        return QStringLiteral("filesExplorer.cancelCut");
    if (event.key() == Qt::Key_Return && mods == Qt::NoModifier && !state.isFolder)
        return QStringLiteral("explorer.openAndPassFocus");
    if (event.key() == Qt::Key_Space && mods == Qt::NoModifier && !state.isFolder)
        return QStringLiteral("filesExplorer.openFilePreserveFocus");
    if (event.key() == Qt::Key_Return && onlyCtrl)
        return QStringLiteral("explorer.openToSide");
    return QString();
}

} // namespace nextpilot::plotscope::workbench::files

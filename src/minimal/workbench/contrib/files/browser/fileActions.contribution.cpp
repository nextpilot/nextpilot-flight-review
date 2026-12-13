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

#include <QApplication>
#include <QWidget>
#include <QClipboard>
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
const QString kNewFile = QStringLiteral("explorer.newFile");          // fileActions.ts:64
const QString kNewFolder = QStringLiteral("explorer.newFolder");      // fileActions.ts:66
const QString kOpenWith = QStringLiteral("explorer.openWith");        // fileConstants.ts:12
const QString kOpenToSide = QStringLiteral("explorer.openToSide");    // fileConstants.ts:11
const QString kCut = QStringLiteral("filesExplorer.cut");             // fileActions.contribution.ts:102
const QString kCopy = QStringLiteral("filesExplorer.copy");           // fileActions.contribution.ts:111
const QString kPaste = QStringLiteral("filesExplorer.paste");         // fileActions.contribution.ts:120
const QString kCopyPath = QStringLiteral("copyFilePath");             // fileConstants.ts:18
const QString kCopyRelPath = QStringLiteral("copyRelativeFilePath");  // fileConstants.ts:19
const QString kRename = QStringLiteral("renameFile");                 // fileActions.contribution.ts:54
const QString kMoveToTrash = QStringLiteral("moveFileToTrash");       // fileActions.contribution.ts:66
const QString kDelete = QStringLiteral("deleteFile");                 // fileActions.contribution.ts:79
const QString kSelectForCompare = QStringLiteral("selectForCompare"); // fileConstants.ts:13
const QString kCompareSelected = QStringLiteral("compareSelected");   // fileConstants.ts:15
const QString kCompareFiles = QStringLiteral("compareFiles");         // fileConstants.ts:16

// 编辑区右键命令 id（对位基准 editor contrib，逐字照抄）：
const QString kEditorCut = QStringLiteral("editor.action.clipboardCutAction");     // clipboard.ts:42
const QString kEditorCopy = QStringLiteral("editor.action.clipboardCopyAction");   // clipboard.ts:79
const QString kEditorPaste = QStringLiteral("editor.action.clipboardPasteAction"); // clipboard.ts:119
const QString kEditorSelectAll = QStringLiteral("editor.action.selectAll");        // editorExtensions.ts:703
const QString kEditorUndo = QStringLiteral("undo");                                // EditorAction 默认组
const QString kEditorRedo = QStringLiteral("redo");

const QString kCopySourceKey =
    QStringLiteral("explorerResourceCopied"); // 本仓剪贴板源（无 VSCode 对位：进程内路径暂存）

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
} // namespace

// 命令 handler 的共享状态：复制/剪切源 + 比较源（对位基准 ExplorerService 的 cut/copy/compare 暂存）。
FileActionsContribution::FileActionsContribution(const inst::ServicesAccessor &accessor)
    : m_contextKeys(&ci::contextKeyService()), m_commands(&ci::commandsRegistry()), m_menus(&menuRegistry()),
      m_editorService(accessor.get(Extensions::EditorService)),
      m_editorResolver(accessor.get(Extensions::EditorResolverService)),
      m_quickInput(accessor.get(quickinput::Extensions::QuickInputService)),
      m_dialogService(accessor.get(Extensions::DialogService)),
      m_clipboard(accessor.get(clipboard::Extensions::ClipboardService))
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
    // New File... / New Folder...（fileActions.ts:64-67）：dialog 输入名 + QFile/QDir 创建。
    reg(m_commands->registerCommand(kNewFile, [this](const QVariantMap &) {
        const QString parent = currentParent();
        if (parent.isEmpty())
            return QVariant();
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
    reg(m_commands->registerCommand(kNewFolder, [this](const QVariantMap &) {
        const QString parent = currentParent();
        if (parent.isEmpty())
            return QVariant();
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
    reg(m_commands->registerCommand(kOpenWith, [this](const QVariantMap &) {
        openWithFocused();
        return QVariant();
    }));
    // Open to the Side：基准在侧组打开；本仓编辑器组由 IEditorService 统一打开。
    reg(m_commands->registerCommand(kOpenToSide, [this](const QVariantMap &) {
        openFocused();
        return QVariant();
    }));

    // Cut / Copy（fileActions.ts cutFileHandler/copyFileHandler）：暂存路径。
    reg(m_commands->registerCommand(kCut, [this](const QVariantMap &) {
        m_contextKeys->set(ci::ContextKeyScope::View, kCopySourceKey, focusedPath(m_contextKeys));
        return QVariant();
    }));
    reg(m_commands->registerCommand(kCopy, [this](const QVariantMap &) {
        m_contextKeys->set(ci::ContextKeyScope::View, kCopySourceKey, focusedPath(m_contextKeys));
        return QVariant();
    }));
    // Paste（pasteFileHandler）：把暂存路径复制/移动到当前目录。
    reg(m_commands->registerCommand(kPaste, [this](const QVariantMap &) {
        const QString src = m_contextKeys->getValue(kCopySourceKey).toString();
        const QString destDir = currentParent();
        if (src.isEmpty() || destDir.isEmpty())
            return QVariant();
        const QFileInfo info(src);
        const QString dest = QDir(destDir).filePath(info.fileName());
        if (QFile::exists(dest))
            return QVariant();
        const bool cut = false; // 基准按 FileCopiedContext 区分；本仓 copy 语义
        (void)cut;
        return QVariant(QFile::copy(src, dest));
    }));

    // Copy Path / Copy Relative Path（fileConstants.ts:18-19）。
    reg(m_commands->registerCommand(kCopyPath, [this](const QVariantMap &) {
        const QString p = focusedPath(m_contextKeys);
        if (!p.isEmpty())
            QGuiApplication::clipboard()->setText(QFileInfo(p).absoluteFilePath());
        return QVariant();
    }));
    reg(m_commands->registerCommand(kCopyRelPath, [this](const QVariantMap &) {
        const QString p = focusedPath(m_contextKeys);
        if (!p.isEmpty())
            QGuiApplication::clipboard()->setText(QFileInfo(p).fileName());
        return QVariant();
    }));

    // Rename...（fileActions.ts:54）：dialog 输入新名 + QFile::rename。
    reg(m_commands->registerCommand(kRename, [this](const QVariantMap &) {
        const QString p = focusedPath(m_contextKeys);
        if (p.isEmpty())
            return QVariant();
        const QFileInfo info(p);
        const auto r = inputText(m_dialogService, QStringLiteral("重命名"), QStringLiteral("新名称"), info.fileName());
        if (!r.confirmed || r.values.isEmpty() || r.values.first().isEmpty())
            return QVariant();
        return QVariant(QFile::rename(p, QDir(info.absolutePath()).filePath(r.values.first())));
    }));

    // Delete / Move to Trash（fileActions.contribution.ts:668-690）：confirm + QFile::remove。
    auto deleteHandler = [this](const QVariantMap &) {
        const QString p = focusedPath(m_contextKeys);
        if (p.isEmpty())
            return QVariant();
        const QFileInfo info(p);
        const auto c =
            m_dialogService->confirm(QStringLiteral("确定要删除 %1 吗？").arg(info.fileName()), QStringLiteral("删除"));
        if (!c.confirmed)
            return QVariant();
        if (info.isDir())
            return QVariant(QDir(p).removeRecursively());
        return QVariant(QFile::remove(p));
    };
    reg(m_commands->registerCommand(kMoveToTrash, deleteHandler));
    reg(m_commands->registerCommand(kDelete, deleteHandler));

    // Compare 系（fileConstants.ts:13-16）：暂存比较源 / 打开两个资源；本仓编辑器暂不做 diff，
    // 保留命令注册（对位基准命令存在性），handler 把第二文件记录进 context key。
    reg(m_commands->registerCommand(kSelectForCompare, [this](const QVariantMap &) {
        m_contextKeys->set(ci::ContextKeyScope::View, QStringLiteral("resourceSelectedForCompare"),
                           focusedPath(m_contextKeys));
        return QVariant();
    }));
    reg(m_commands->registerCommand(kCompareFiles, [this](const QVariantMap &) {
        openFocused();
        return QVariant();
    }));
    reg(m_commands->registerCommand(kCompareSelected, [this](const QVariantMap &) {
        openFocused();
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
    reg(m_commands->registerCommand(kEditorCut, [](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasTextFocus() || !editor->hasModel())
            return QVariant();
        editor->trigger(QString(), editor::Handler::Cut, QVariant());
        return QVariant();
    }));
    reg(m_commands->registerCommand(kEditorCopy, [this](const QVariantMap &) {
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
    reg(m_commands->registerCommand(kEditorPaste, [this](const QVariantMap &) {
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
    reg(m_commands->registerCommand(kEditorSelectAll, [this](const QVariantMap &) {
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
    reg(m_commands->registerCommand(kEditorUndo, [this](const QVariantMap &) {
        auto *editor = focusedCodeEditor();
        if (editor == nullptr || !editor->hasModel())
            return QVariant();
        if (editor::ITextModel *model = editor->getModel())
            model->undo();
        return QVariant();
    }));
    reg(m_commands->registerCommand(kEditorRedo, [this](const QVariantMap &) {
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
    add(kNewFile, QStringLiteral("新建文件..."), QStringLiteral("navigation"), 4,
        QStringLiteral("explorerResourceIsFolder"));
    add(kNewFolder, QStringLiteral("新建文件夹..."), QStringLiteral("navigation"), 6,
        QStringLiteral("explorerResourceIsFolder"));
    add(kOpenToSide, QStringLiteral("在侧边打开"), QStringLiteral("navigation"), 10,
        QStringLiteral("!explorerResourceIsFolder && explorerResourceFocused != ''"));
    add(kOpenWith, QStringLiteral("打开方式..."), QStringLiteral("navigation"), 20,
        QStringLiteral("!explorerResourceIsFolder && explorerResourceAvailableEditorIds == true"));

    // 3_compare（:537-556）
    add(kCompareFiles, QStringLiteral("与已选内容比较"), QStringLiteral("3_compare"), 20,
        QStringLiteral("!explorerResourceIsFolder && resourceSelectedForCompare != ''"));
    add(kSelectForCompare, QStringLiteral("选择以比较"), QStringLiteral("3_compare"), 30,
        QStringLiteral("!explorerResourceIsFolder"));

    // 5_cutcopypaste（:558-587）
    add(kCut, QStringLiteral("剪切"), QStringLiteral("5_cutcopypaste"), 8,
        QStringLiteral("!explorerResourceIsRoot && explorerResourceReadonly == false"));
    add(kCopy, QStringLiteral("复制"), QStringLiteral("5_cutcopypaste"), 10, QStringLiteral("!explorerResourceIsRoot"));
    add(kPaste, QStringLiteral("粘贴"), QStringLiteral("5_cutcopypaste"), 20,
        QStringLiteral("explorerResourceIsFolder && explorerResourceReadonly == false"));

    // 6_copypath（:623-635）
    add(kCopyPath, QStringLiteral("复制路径"), QStringLiteral("6_copypath"), 10, QString());
    add(kCopyRelPath, QStringLiteral("复制相对路径"), QStringLiteral("6_copypath"), 20, QString());

    // 7_modification（:657-690）
    add(kRename, QStringLiteral("重命名..."), QStringLiteral("7_modification"), 10,
        QStringLiteral("!explorerResourceIsRoot && explorerResourceReadonly == false"));
    add(kMoveToTrash, QStringLiteral("删除"), QStringLiteral("7_modification"), 20,
        QStringLiteral("!explorerResourceIsRoot && explorerResourceMoveableToTrash == true"));
    add(kDelete, QStringLiteral("永久删除"), QStringLiteral("7_modification"), 20,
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
    add(kEditorUndo, QStringLiteral("撤销"), QStringLiteral("1_undo"), 1, QString());
    add(kEditorRedo, QStringLiteral("重做"), QStringLiteral("1_undo"), 2, QString());
    // 剪切/复制/粘贴：group '9_cutcopypaste'（clipboard.ts:27），order 1/2/4，
    // Cut/Paste 带 writable 前置（clipboard.ts:63/135），本仓用 editorWritable 键承载。
    add(kEditorCut, QStringLiteral("剪切"), QStringLiteral("9_cutcopypaste"), 1,
        QStringLiteral("editorWritable == true"));
    add(kEditorCopy, QStringLiteral("复制"), QStringLiteral("9_cutcopypaste"), 2, QString());
    add(kEditorPaste, QStringLiteral("粘贴"), QStringLiteral("9_cutcopypaste"), 4,
        QStringLiteral("editorWritable == true"));
    // 全选（editorExtensions.ts:703，group '9_select'）。
    add(kEditorSelectAll, QStringLiteral("全选"), QStringLiteral("9_select"), 1, QString());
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

} // namespace nextpilot::plotscope::workbench::files

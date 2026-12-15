#pragma once

// fileActions.contribution.h —— 对位 VSCode
// workbench/contrib/files/browser/fileActions.contribution.ts。
// 把 explorer/context 与 editor/title/context 标准菜单项注册到 MenuRegistry，
// 并把对应命令 handler 注册到 CommandsRegistry；路径经 context key 传递。

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"                         // IWorkbenchContribution
#include "workbench/services/editor/browser/openWithEditorPicker.h" // OpenWithEditorPicker（unique_ptr 成员需完整类型）

#include <memory>
#include <vector>

#include <QString>

class QKeyEvent;

namespace nextpilot::plotscope::commands {
class ContextKeyService;
class CommandsRegistry;
} // namespace nextpilot::plotscope::commands

namespace nextpilot::plotscope::configuration {
class ConfigurationService;
} // namespace nextpilot::plotscope::configuration

namespace nextpilot::plotscope::dialogs {
class IDialogService;
} // namespace nextpilot::plotscope::dialogs

namespace nextpilot::plotscope::clipboard {
class IClipboardService;
} // namespace nextpilot::plotscope::clipboard

namespace nextpilot::plotscope::quickinput {
class IQuickInputService;
}
namespace nextpilot::plotscope::workbench {
class IEditorService;
class IEditorResolverService;
class IWorkbenchContribution;
class IConfigurationService;
class MenuRegistry;
class IViewsService;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench::files {

// 文件树键位表（对位 VSCode 1.148.0 fileActions.contribution.ts 键位规则，逐键对齐；
// when 条件由调用处求值后以 ExplorerKeyState 传入——纯函数不摸 context key / QFileInfo，
// 可单测）：
//
//   键            命令                              when（基准出处）
//   F2            renameFile                        FilesExplorerFocus && !root && writable   fileActions.contribution.ts:55
//   Delete        moveFileToTrash                   FilesExplorerFocus && moveableToTrash     :67
//   Delete        deleteFile                        FilesExplorerFocus && !moveableToTrash    :91
//   Shift+Delete  deleteFile                        FilesExplorerFocus                        :80
//   Ctrl+X        filesExplorer.cut                 FilesExplorerFocus && !root && writable   :103
//   Ctrl+C        filesExplorer.copy                FilesExplorerFocus && !root               :112
//   Ctrl+V        filesExplorer.paste               FilesExplorerFocus && writable            :124
//   Escape        filesExplorer.cancelCut           FilesExplorerFocus && explorerResourceCut :131
//   Enter         explorer.openAndPassFocus         FilesExplorerFocus && !folder             fileCommands.ts:122
//   Space         filesExplorer.openFilePreserveFocus FilesExplorerFocus && !folder           fileActions.contribution.ts:142
//   Ctrl+Enter    explorer.openToSide               ExplorerFocus（不排 folder）              fileCommands.ts:84
//
// 多选键位（WorkbenchListDoubleSelection 组）在 [E3]；F2 的 inline 编辑形态也在 [E3]
//（本单元走 renameFile 对话框）。未命中的键返回空串，事件回落 QTreeView 基类。

// 基准键位 when 的谓词状态（调用处从 context key / QFileInfo 求值）。
struct ExplorerKeyState
{
    bool hasFocusPath = false; // FilesExplorerFocus：列表有聚焦资源（explorerResourceFocused 非空）
    bool isRoot = false;       // explorerResourceIsRoot（基准 ExplorerRootContext.toNegated()）
    bool isFolder = false;     // explorerResourceIsFolder（基准 ExplorerFolderContext）
    bool writable = true;      // !explorerResourceReadonly（基准 ExplorerResourceWritableContext）
    bool trashable = true;     // explorerResourceMoveableToTrash（回收站可用口径）
    bool cut = false;          // explorerResourceCut（基准 ExplorerResourceCut）
};

// 键 → 命令 id 映射；返回空 = 本层不处理。
QString explorerCommandForKey(const QKeyEvent &event, const ExplorerKeyState &state);

// 对位基准 FileActionsContribution：注册文件树/编辑器页签上下文菜单命令与菜单项。
class FileActionsContribution final : public IWorkbenchContribution
{
public:
    explicit FileActionsContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~FileActionsContribution() { dispose(); }
    void dispose();

private:
    void registerCommands();
    void registerMenus();
    void registerEditorCommands();     // EditorContext 编辑区命令（clipboard.ts / editorExtensions.ts）
    void registerEditorContextMenus(); // EditorContext 菜单项
    void reg(std::unique_ptr<base::IDisposable> d);
    QString currentParent() const;
    void openFocused() const;
    void openWithFocused() const; // explorer.openWith：OpenWithEditorPicker 选型后打开

    commands::ContextKeyService *m_contextKeys = nullptr;
    commands::CommandsRegistry *m_commands = nullptr;
    MenuRegistry *m_menus = nullptr;
    IEditorService *m_editorService = nullptr;
    IEditorResolverService *m_editorResolver = nullptr;
    IViewsService *m_viewsService = nullptr; // refreshFilesExplorer 命令先 openView（对位基准 run）
    quickinput::IQuickInputService *m_quickInput = nullptr;
    std::unique_ptr<OpenWithEditorPicker> m_openWithPicker;
    dialogs::IDialogService *m_dialogService = nullptr;
    // 对位基准 @IClipboardService：Copy/Paste 命令经契约读写系统剪贴板，不直接摸 QClipboard。
    clipboard::IClipboardService *m_clipboard = nullptr;
    // E3 ③：explorer.confirmDelete / incrementalNaming 配置消费面（workbench 消费面接口）。
    workbench::IConfigurationService *m_configuration = nullptr;
    std::vector<std::unique_ptr<base::IDisposable>> m_registrations;
};

} // namespace nextpilot::plotscope::workbench::files

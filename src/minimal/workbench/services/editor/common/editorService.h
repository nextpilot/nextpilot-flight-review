#pragma once

// 编辑器声明/注册的读回与打开经本服务——工作台不直接持有具体 registry。
// minimal 实现：workbench/services/editor/browser/EditorService（内部转 EditorResolverService）。
// VSCode 对位 `vscode.window.registerCustomEditorProvider` 的消费面 + customEditors 查询。

#include "workbench/common/contributions.h" // IWebviewEditor（纯数据）
#include "platform/instantiation/common/instantiation.h"
#include "platform/commands/common/commands.h"
#include "workbench/common/editor/editorInput.h"

#include <QList>
#include <QString>

class QWidget;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench {

class IWorkingCopy; // 前向声明：workingCopy 服务，避免 services 层互相 include

// 已打开编辑器的一条读回记录，对位基准 IEditorService.getEditors 的结果项：
// viewType 决定用哪个 provider 重开，ref 是资源身份。供工作区状态持久化
// （editorpart.state，StorageScope.WORKSPACE）在重启后重建页签。
struct OpenedEditor
{
    QString viewType;
    workbench::IResourceEditorInput ref;
};

class IEditorService
{
public:
    virtual ~IEditorService() = default;

    // 当前声明的全部自定义编辑器（跨 owner，按声明序；IEditorService 读回用）。
    virtual QList<nextpilot::plotscope::workbench::IWebviewEditor> customEditors() const = 0;

    // 资源 → viewType 匹配（selector 的 mime / filenamePattern，priority 降序；
    // 须有运行层 provider 才算命中）。未命中返回空串。
    virtual QString editorViewTypeFor(const workbench::IResourceEditorInput &ref) const = 0;

    // 按 viewType 取 provider（未注册返回 nullptr；借用指针）。
    virtual nextpilot::plotscope::workbench::CustomTextEditorProvider *providerFor(const QString &viewType) const = 0;

    // 打开编辑器内容（VSCode 对位 `IEditorService.openEditor`）：工作台侧实现负责
    // createEditor 转发与中央区摆放；viewType 未注册或 provider 拒开返回 nullptr。
    virtual QWidget *openEditor(const QString &viewType, const workbench::IResourceEditorInput &ref) = 0;

    // 打开一个**类型化输入**（对位基准 `IEditorService.openEditor(editor: EditorInput, options, group)`）：
    // 经 EditorPaneRegistry 按 input 反查 pane，并把该 input 作为视图的共享输入登记。
    // 默认实现返回 nullptr，供不需要 typed 路径的测试替身满足接口；生产 EditorService override
    // 提供真实实现。设置页（SettingsEditor2Input）走此路径，对位基准 openSettings2 传 typed input。
    virtual QWidget *openEditor(const workbench::EditorInputPtr &) { return nullptr; }

    // 视图 → 资源输入反查（对位基准 IEditorService.getEditors 的读回面）：
    // 供导航历史在编辑器关闭时记录最后资源；未持有返回 false。
    // C++ 承载形式差异：基准由 editor group model 的 onDidCloseEditor 事件直接带出资源，
    // 本仓 closeEditor 只拿到 QWidget，故以反查辅助方法承载；默认 false 让无需反查的实现
    //（测试替身等）满足接口，生产 EditorService override 提供真实读回。
    virtual bool refForView(QWidget *, QString *, workbench::IResourceEditorInput *) const { return false; }

    // 当前已打开的编辑器读回（对位基准 IEditorService.getEditors(ALL_EDITORS)）：
    // 供 saveState 把页签清单写入 workspace 存储，重启后按档位重建。默认空实现
    // 让无需持久化的测试替身满足接口。
    virtual QList<OpenedEditor> openedEditors() const { return {}; }

    // 对位基准 IEditorService.getEditors(EditorsOrder.MOST_RECENTLY_ACTIVE)：崩溃恢复时
    // 判断某备份标识是否已有编辑器打开、并在新窗口重建编辑器。返回当前已打开输入里
    // resource 匹配的工作副本视图（借用指针）；未打开返回 nullptr。默认实现供测试替身满足接口。
    virtual workbench::IWorkingCopy *workingCopyFor(const workbench::IResourceEditorInput &) const { return nullptr; }

    // 保存指定输入承载的模型。对位 VSCode `IEditorService.save(editors, options)`：
    // 保存语义归 EditorInput（`editorInput.ts:249 save`），服务层只做输入合法性校验并转发。
    // 差异：C++ 无 editors 批量与 options，单输入 save 由命令层取 activeEditor 后传入。
    virtual bool save(const workbench::EditorInputPtr &input) = 0;
    // 另存指定输入到 ref。对位 VSCode `IEditorService.save(..., { saveAs: true })`：
    // 基准另存返回新的 EditorInput（new resource），由工作台替换旧 input；C++ 以
    // EditorInputPtr 承载同一语义：成功返回新输入，失败/取消返回 nullptr。
    virtual workbench::EditorInputPtr saveAs(const workbench::EditorInputPtr &input,
                                             const workbench::IResourceEditorInput &ref) = 0;
};

// 纯接口（无 QObject 基类）：registerSingleton 存接口地址，getService static_cast 恒安全。
} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::IEditorService>
    EditorService{"editorService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

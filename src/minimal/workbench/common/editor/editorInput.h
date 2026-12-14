#pragma once

// 对位 vscode.workbench/common/editor/editorInput.ts：编辑器契约集合。
// IResourceEditorInput（基准 editor.ts:94）/ EditorInput（基准 editorInput.ts:61 的 abstract
// class，去掉 I 前缀对齐）/ CustomTextEditorProvider（基准扩展 API 契约 vscode.CustomTextEditorProvider，
// extHostCustomEditors.ts:189 registerCustomEditorProvider 的 provider 形）三个契约
// 在基准同属 editorInput 主题，按 1:1 归并到同一文件；语义/签名与基准对位。

#include "base/common/lifecycle.h"

#include <QString>
#include <functional>
#include <memory>

class QWidget;

namespace nextpilot::plotscope::workbench {
class IWorkingCopy;

// 对位基准 IResourceEditorInput（vs/platform/editor/common/editor.ts:94）：编辑器打开目标
// 的纯数据引用。基准字段 resource（URI）/ label（显示名）——Qt 以 QString 承载（C++ 语言
// 形式差异）；mime 是本仓 customEditors.selector.mime 的运行层匹配键（基准 selector 用
// filenamePattern，属轮10声明层议题），保留但注明非基准字段。
struct IResourceEditorInput
{
    QString resource; // 对位基准 resource:URI（文件路径 / 自定义 scheme），语义归 owner
    QString mime;     // 本仓 selector.mime 匹配键（非基准字段，见上）
    QString label;    // 对位基准 label:显示名
};

// 同一性只认资源身份（resource + mime），label 只是显示名：
// 同一个文件换标题仍是同一个输入，不能被判成另一个资源。
inline bool operator==(const IResourceEditorInput &a, const IResourceEditorInput &b)
{
    return a.resource == b.resource && a.mime == b.mime;
}

// 对位 vscode.EditorInput：一个资源的身份与共享模型。
// 同一资源在多个组各开一份视图时，视图共享同一个输入；模型归输入，视图只管页面。
class EditorInput;

// 共享输入句柄（对位基准 EditorInput 对象引用；本仓按共享所有权持有）。
using EditorInputPtr = std::shared_ptr<EditorInput>;

// 对位基准 EditorInputCapabilities（vs/workbench/common/editor.ts:822）：位标志，
// 数值与基准逐位一致（Readonly=1<<1、Untitled=1<<2 …… ProvidesTitle=1<<14）。
// 只列全量枚举，生产实现目前只用到 Readonly/Untitled；其余位为 1:1 预留，不自创。
enum class EditorInputCapabilities : int
{
    None = 0,
    Readonly = 1 << 1,
    Untitled = 1 << 2,
    Singleton = 1 << 3,
    RequiresTrust = 1 << 4,
    CanSplitInGroup = 1 << 5,
    ForceDescription = 1 << 6,
    CanDropIntoEditor = 1 << 7,
    MultipleEditors = 1 << 8,
    Scratchpad = 1 << 9,
    ForceReveal = 1 << 10,
    RequiresModal = 1 << 11,
    ExcludeFromEditorLimit = 1 << 12,
    CannotClose = 1 << 13,
    ProvidesTitle = 1 << 14,
};

// 以 static_cast 判定位标志，不定义 operator|/&：手写运算符会参与 ADS DockWidgetArea
// 的重载解析（Q_DECLARE_FLAGS 的 operator| 在全局），导致 int→DockWidgetArea 编译错误。
// 生产只返回单个标志，无需组合能力位。
inline bool hasCapability(EditorInputCapabilities caps, EditorInputCapabilities flag)
{
    const int c = static_cast<int>(caps);
    const int f = static_cast<int>(flag);
    return f == 0 ? c == 0 : (c & f) != 0;
}

class EditorInput
{
public:
    virtual ~EditorInput() = default;

    // ---- 输入身份契约（对位基准 editorInput.ts:61-188）----
    // typeId：输入类的唯一类型标识（基准 abstract get typeId，:101）。本仓为兼容既有只实现
    //   resource() 的派生类（PlotDocumentInput）给默认空实现；真正的 typed input 必须覆盖。
    virtual QString typeId() const { return {}; }
    // editorId：该输入想用的编辑器 id（基准 get editorId，:121 默认 undefined）。SettingsEditor2Input
    //   不经此口绑定（基准同样靠 registry 的 input→pane 映射），保留以对位契约。
    virtual QString editorId() const { return {}; }
    // getName：显示名（基准 :150 默认 `Editor <typeId>`）。
    virtual QString getName() const { return QStringLiteral("Editor ") + typeId(); }
    // getIcon：页签图标名（基准 ThemeIcon，本仓以 QString 图标名承载；默认空=用文件图标）。
    virtual QString getIcon() const { return {}; }
    // matches：同一性（基准 :328 typed 用 ===、untyped 比对 editorId+resource）。C++ typed input
    //   以 shared_ptr 身份判等；默认按指针相等，独立 input 类可覆盖为"同类即同一"（单例输入）。
    virtual bool matches(const EditorInput *other) const { return this == other; }

    // 资源身份（resource + mime）；label 只用于页签显示，不参与同一性。
    virtual IResourceEditorInput resource() const = 0;

    // 模型脏态；工作台按它渲染页签脏角标。对位基准 editorInput.ts:63 isDirty()。
    virtual bool isDirty() const { return false; }
    // 模型内容变化时回调工作台。对位基准 editorInput.ts:72 onDidChangeDirty（C++ 以回调承载 Event）。
    // 保留单回调口供 provider/工作副本等单一订阅者使用；工作台页签经 onDidChangeDirty 多播订阅，
    // 二者在同一次 setDirty 里一起触发（对位基准一个 Event 多个 listener）。
    virtual void setDirtyCallback(std::function<void(bool)> callback) { (void)callback; }
    // 对位基准 editorInput.ts:72 onDidChangeDirty: Event<boolean>：多订阅者各拿一个 disposable，
    // dispose 撤销自己的订阅（组模型/页签脏角标各订一份，互不覆盖）。
    virtual std::unique_ptr<base::IDisposable> onDidChangeDirty(std::function<void(bool)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ---- capabilities（对位基准 editorInput.ts:117 capabilities / :129 isReadonly）----
    virtual EditorInputCapabilities capabilities() const { return EditorInputCapabilities::None; }
    bool isReadonly() const { return hasCapability(capabilities(), EditorInputCapabilities::Readonly); }

    // 保存本输入承载的模型。对位基准 editorInput.ts:249 save(group, options?)，
    // 差异：C++ 无 GroupIdentifier/ISaveOptions，group 由工作台在调用前选定 activeEditor，故不入参。
    // 返回 false 表示失败或被取消（对位基准返回 undefined）。
    virtual bool save() { return true; }
    // 另存到 ref 指定的新目标。对位基准 editorInput.ts:262 saveAs(group, options?)，
    // 基准返回"结果 input（通常是**另一个**）"或 undefined（失败/取消）；C++ 以
    // EditorInputPtr 承载同一语义：成功返回新输入（新资源身份），失败/取消返回 nullptr。
    // 工作台拿到新输入后经 EditorService 替换旧 input（对位基准 replaceEditors 流程）。
    virtual EditorInputPtr saveAs(const IResourceEditorInput &ref)
    {
        (void)ref;
        return nullptr;
    }
    // 保存成功后通知各视图刷新保存点。1TO1-EXEMPT:addSaveListener（登记见 vscode-alignment.md §3）。
    // 基准 EditorInput（vs/workbench/common/editor/editorInput.ts:61）无 onDidSave/save-listener；
    // 本仓每视图各持独立 QTextDocument/Scintilla 保存点，输入 save() 落盘后须逐个通知清保存点，
    // VSCode 的 text model 为共享单例、保存点随模型统一失效故不需要此通道。默认空实现。
    virtual void addSaveListener(std::function<void()> listener) { (void)listener; }
};

// 编辑器提供者契约（对位 vscode.CustomTextEditorProvider），registry 层对位 vscode.Disposable。
// 工作台持有表（EditorResolverService 运行层），扩展经 registerEditor 注册；
// 工作台只拿不透明控件，不解释业务。
//
// 四语义（正文 §3.0.5）：isDirty / setDirtyCallback / saveAs / readonly——
// 工作台据此管脏标记、另存、只读页签；热退出与备份显式不做。
class CustomTextEditorProvider
{
public:
    virtual ~CustomTextEditorProvider() = default;

    // 能否打开该资源。**不是选型依据**：选型只看 selector 与 EditorPriority（对位基准，
    // 基准的 custom editor 没有这个口）。provider 自己的容量/权限判断放在 createEditor 里，
    // 打不开时由它给出可见的失败页面，而不是让解析层静默换一个编辑器。
    virtual bool canOpen(const IResourceEditorInput &ref) const
    {
        Q_UNUSED(ref);
        return true;
    }
    // 创建编辑器控件；工作台只拿不透明 QWidget*（只对内置扩展有效，外置扩展归 A5b）。
    virtual QWidget *createEditor(const IResourceEditorInput &ref, QWidget *parent) = 0;

    // ---- 模型 / 视图分离（对位 vscode `CustomTextEditorProvider.createEditorInput` / `createEditor`）----
    // 资源 → 共享输入（模型）：同一资源在多个组各开一页时共用一份。默认 nullptr = 不支持共享，
    // 工作台退化为「一资源一视图」（再次打开聚焦已有页签）。
    // 实现了本口的 provider：同一 ref 只在第一份视图时调一次；第二个组再开走 createView。
    // 该资源的视图全部关掉后输入由工作台丢弃，再打开重新调本口（模型不常驻）。
    virtual std::shared_ptr<EditorInput> createInput(const IResourceEditorInput &ref)
    {
        Q_UNUSED(ref);
        return nullptr;
    }
    // 由共享输入建一页视图。默认委托 createEditor，既有 provider 不改也能编译。
    virtual QWidget *createView(const std::shared_ptr<EditorInput> &input, const IResourceEditorInput &ref,
                                QWidget *parent)
    {
        Q_UNUSED(input);
        return createEditor(ref, parent);
    }
    // 保存；返回 false 表示失败（工作台提示，不吞）。
    virtual bool save(const IResourceEditorInput &ref) { return true; }

    // ---- 四语义 ----
    // 脏标记查询：工作台渲染页签脏角标。
    virtual bool isDirty() const { return false; }
    // 注册脏态回调：编辑器内容变化时以 dirty 布尔回调工作台（供页签刷新）。
    virtual void setDirtyCallback(std::function<void(bool)> cb) { Q_UNUSED(cb); }
    // 另存为：ref 为工作台给出的新目标；返回 false 表示失败或该编辑器不支持。
    virtual bool saveAs(const IResourceEditorInput &ref) { return true; }
    // 只读：工作台据此渲染只读页签、禁保存。
    virtual bool readonly() const { return false; }

    // 对位基准 IWorkingCopyEditorHandler.isOpen / WorkingCopyBackupTracker.restoreBackups：
    // 崩溃恢复时按资源读回该 provider 已打开的工作副本视图。默认 nullptr = 不参与恢复。
    virtual IWorkingCopy *workingCopyFor(const IResourceEditorInput &) { return nullptr; }
};

} // namespace nextpilot::plotscope::workbench

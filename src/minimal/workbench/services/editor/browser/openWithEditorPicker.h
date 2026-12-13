#pragma once

// openWithEditorPicker.h —— 对位 VSCode `workbench/services/editor/browser/openWithEditorPicker.ts`
// （基准 1.148.0，OpenWithEditorPicker.pick:50-140 / getEditorPicks:174-217）。
// 职责：给定资源，用 QuickPick 列出可打开它的编辑器，返回用户选择的 viewType（override）。
// 默认选择**只打开、不改关联**；只有齿轮项（Configure default）或 configureDefault=true 才写关联
// （对位基准 `persistDefaultAssociation` 只在 onDidTriggerItemButton / showDefaultPicker 时调用）。

#include "platform/quickinput/common/quickInput.h" // IQuickInputService / QuickPickInput

#include <QString>
#include <vector>

namespace nextpilot::plotscope::workbench {

class IEditorResolverService;
struct IResourceEditorInput;

// 对位基准 `IOpenWithEditorPickerOptions`（openWithEditorPicker.ts:21-27）：
// configureDefault=true 时选完即把 viewType 持久化为该资源 glob 的默认编辑器（齿轮等价）。
struct OpenWithPickerOptions
{
    bool configureDefault = false;
};

// 对位基准 `pick()` 的返回（openWithEditorPicker.ts:166-171）：
// viewType 非空 = 选中的编辑器 override；空 = 取消。
struct OpenWithPickResult
{
    QString viewType;
    bool openInBackground = false;
    bool configuredDefault = false; // 本轮是否写了关联（供 UI/测试观察；基准无此字段，C++ 承载可观测性）
};

class OpenWithEditorPicker
{
public:
    // 对位基准构造函数注入（openWithEditorPicker.ts:38-43）：本仓只取 picker 与 resolver 两项
    // （QuickInputService 造 QuickPick、EditorResolverService 列候选与写关联）。
    OpenWithEditorPicker(quickinput::IQuickInputService *quickInput, IEditorResolverService *resolver);

    // 对位基准 `pick(editor, options?)`（:50-140）：弹 QuickPick，返回选中 viewType。
    // currentViewType：当前生效的编辑器 id，用于候选项标 "Active"（对位基准 activeGroup.findEditors）。
    // 取消（Esc / 隐藏）返回 viewType 空的 result。
    OpenWithPickResult pick(const IResourceEditorInput &ref, const OpenWithPickerOptions &options = {},
                            const QString &currentViewType = QString());

    // 对位基准 `getEditorPicks`（:174-217）：候选构造，抽为公开静态便于单测。
    // currentViewType 非空时该项标 "Active"；默认项标 "Default"。齿轮项在末尾（有后缀时）。
    // 顺序 builtin → default → option（对位基准 sort：DEFAULT_EDITOR_ASSOCIATION 置顶 + priority rank）。
    static std::vector<quickinput::QuickPickInput> buildPicks(IEditorResolverService *resolver,
                                                              const IResourceEditorInput &ref,
                                                              const QString &currentViewType, bool showDefaultPicker);

    // 对位基准 `persistDefaultAssociation`（:73-81）：把 viewType 写为资源 glob 的默认关联；
    // 内置编辑器（priority Builtin / viewType "default"）写 "default"。返回写入的 glob pattern。
    static QString configureDefaultFor(IEditorResolverService *resolver, const IResourceEditorInput &ref,
                                       const QString &viewType);

    // 对位基准齿轮项 id `promptOpenWith.configureDefault`（:30）。
    static const QString kConfigureDefaultId;

private:
    quickinput::IQuickInputService *m_quickInput = nullptr;
    IEditorResolverService *m_resolver = nullptr;
};

} // namespace nextpilot::plotscope::workbench

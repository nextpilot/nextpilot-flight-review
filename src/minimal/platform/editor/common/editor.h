#pragma once

// 对位 VSCode platform/editor/common/editor.ts:14 IResolvableEditorModel。
// C++ 承载：纯接口。resolve() 在基准返回 Promise<void>；本仓 FFI 同步，故同步返回
// void 并置状态位，isResolved() 查询结果。方法名逐字对齐基准。
// isResolvedEditorModel 用 dynamic_cast 判定（对位基准类型守卫）。

#include "base/common/lifecycle.h"

#include <QString>

namespace nextpilot::plotscope::workbench {

// ---- 编辑器打开目标契约（基准 editor.ts:94）----
// 位置按基准 editor.ts 归 platform/editor：放在 workbench/common/editor/editorInput.h
// 会让 platform / editor 侧为拿它反向 include workbench。namespace 沿用
// nextpilot::plotscope::workbench（C++ namespace 与 TS module 的语言差异）。
// 字段：resource（URI，Qt 以 QString 承载）/ label（显示名）；mime 是本仓
// customEditors.selector.mime 的运行层匹配键（基准 selector 用 filenamePattern，属声明层议题）。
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

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::editor {

// 对位基准 IResolvableEditorModel（editor.ts:14）。
class IResolvableEditorModel : public base::IDisposable
{
public:
    ~IResolvableEditorModel() override = default;

    // 对位基准 resolve(): Promise<void>。C++ 同步：执行解析并置 isResolved。
    virtual void resolve() = 0;

    // 对位基准 isResolved(): boolean。
    virtual bool isResolved() const = 0;
};

// 对位基准 isResolvedEditorModel(model)：类型守卫。
inline bool isResolvedEditorModel(const base::IDisposable *model)
{
    return dynamic_cast<const IResolvableEditorModel *>(model) != nullptr;
}

} // namespace nextpilot::plotscope::editor

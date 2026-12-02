#pragma once

// A8b-M3-a 第 2 笔（registry 层，对位 vscode.Disposable）：编辑器提供者契约（vscode.CustomEditorProvider 对位，IKXXJ2 正文）。
// 工作台持有表（ViewRegistry 运行层），扩展经 registerEditorProvider 注册；
// 工作台只拿不透明控件，不解释业务。
//
// 四语义（正文 §3.0.5）：isDirty / setDirtyCallback / saveAs / readonly——
// 工作台据此管脏标记、另存、只读页签；热退出与备份显式不做。

#include "workbench/common/editor/IEditorInput.h"
#include "workbench/common/editor/ResourceRef.h"

#include <functional>
#include <memory>

class QWidget;

namespace nextpilot::plotscope::workbench {

class IEditorProvider
{
public:
    virtual ~IEditorProvider() = default;

    // 能否打开该资源（selector 声明匹配之外的运行层裁决，扩展自定）。
    virtual bool canOpen(const ResourceRef &ref) const = 0;
    // 创建编辑器控件；工作台只拿不透明 QWidget*（只对内置扩展有效，外置扩展归 A5b）。
    virtual QWidget *createEditor(const ResourceRef &ref, QWidget *parent) = 0;

    // ---- 模型 / 视图分离（对位 vscode `IEditorProvider.createEditorInput` / `createEditor`）----
    // 资源 → 共享输入（模型）：同一资源在多个组各开一页时共用一份。默认 nullptr = 不支持共享，
    // 工作台退化为「一资源一视图」（再次打开聚焦已有页签）。
    // 实现了本口的 provider：同一 ref 只在第一份视图时调一次；第二个组再开走 createView。
    // 该资源的视图全部关掉后输入由工作台丢弃，再打开重新调本口（模型不常驻）。
    virtual std::shared_ptr<IEditorInput> createInput(const ResourceRef &ref)
    {
        Q_UNUSED(ref);
        return nullptr;
    }
    // 由共享输入建一页视图。默认委托 createEditor，既有 provider 不改也能编译。
    virtual QWidget *createView(const std::shared_ptr<IEditorInput> &input, const ResourceRef &ref, QWidget *parent)
    {
        Q_UNUSED(input);
        return createEditor(ref, parent);
    }
    // 保存；返回 false 表示失败（工作台提示，不吞）。
    virtual bool save(const ResourceRef &ref) { return true; }

    // ---- 四语义 ----
    // 脏标记查询：工作台渲染页签脏角标。
    virtual bool isDirty() const { return false; }
    // 注册脏态回调：编辑器内容变化时以 dirty 布尔回调工作台（供页签刷新）。
    virtual void setDirtyCallback(std::function<void(bool)> cb) { Q_UNUSED(cb); }
    // 另存为：ref 为工作台给出的新目标；返回 false 表示失败或该编辑器不支持。
    virtual bool saveAs(const ResourceRef &ref) { return true; }
    // 只读：工作台据此渲染只读页签、禁保存。
    virtual bool readonly() const { return false; }
};

} // namespace nextpilot::plotscope::workbench

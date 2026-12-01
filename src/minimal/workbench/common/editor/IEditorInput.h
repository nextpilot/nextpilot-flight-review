#pragma once

// 对位 vscode.IEditorInput：一个资源的身份与共享模型。
// 同一资源在多个组各开一份视图时，视图共享同一个输入；模型归输入，视图只管页面。

#include "workbench/common/editor/ResourceRef.h"

#include <functional>

namespace nextpilot::plotscope::workbench {

class IEditorInput
{
public:
    virtual ~IEditorInput() = default;

    // 资源身份（uri + mime）；title 只用于页签显示，不参与同一性。
    virtual ResourceRef resource() const = 0;

    // 模型脏态；工作台按它渲染页签脏角标。
    virtual bool isDirty() const { return false; }
    // 模型内容变化时回调工作台（供页签刷新）。
    virtual void setDirtyCallback(std::function<void(bool)> callback) { (void)callback; }
};

} // namespace nextpilot::plotscope::workbench

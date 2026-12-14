#pragma once

// 内置 Settings editor provider（owner core.settings）。
//
// VSCode 对位 SettingsEditor2.ID = 'workbench.editor.settings2'：
// 设置是一种普通编辑器页签，经 IEditorService.openEditor 打开，不做模态对话框。

#include "workbench/browser/editor.h"
#include "workbench/common/editor/editorInput.h"

#include <memory>
#include <utility>

namespace nextpilot::plotscope::workbench {
class IConfigurationService;
}

namespace nextpilot::plotscope::workbench::settings {

// W53-G：设置页是 EditorPane（对位基准 SettingsEditor2 extends EditorPane，经
// EditorPaneDescriptor.create 注册），不再走 CustomTextEditorProvider 注册面。
// 保留 CustomTextEditorProvider 形态仅为复用 createEditor 工厂语义（代码复用，非注册面）。
class SettingsEditor2 final : public nextpilot::plotscope::workbench::CustomTextEditorProvider,
                              public nextpilot::plotscope::workbench::IEditorPane
{
public:
    static QString viewType() { return QStringLiteral("workbench.editor.settings2"); }

    explicit SettingsEditor2(nextpilot::plotscope::workbench::IConfigurationService &svc) : m_svc(&svc) {}

    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const override;
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;
    // 带 typed input：对位基准 SettingsEditor2.setInput → input.resolve() 拿真实 model 注入视图。
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent,
                          const nextpilot::plotscope::workbench::EditorInputPtr &input);

    // IEditorPane：页签身份 + viewState（对位基准 getId/getViewState/setViewState）。
    QString getId() const override { return viewType(); }
    QVariantMap getViewState() const override;
    void setViewState(const QVariantMap &state) override;

private:
    nextpilot::plotscope::workbench::IConfigurationService *m_svc = nullptr;
};

} // namespace nextpilot::plotscope::workbench::settings

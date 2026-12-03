#pragma once

// 内置 Settings editor provider（owner core.settings）。
//
// VSCode 对位 SettingsEditor2.ID = 'workbench.editor.settings2'：
// 设置是一种普通编辑器页签，经 IEditorService.openEditor 打开，不做模态对话框。

#include "workbench/common/editor/IEditorProvider.h"

#include <memory>
#include <utility>

namespace nextpilot::plotscope::workbench {
class IConfigurationService;
}

namespace nextpilot::plotscope::workbench::settings {

class SettingsEditorProvider final : public nextpilot::plotscope::workbench::IEditorProvider
{
public:
    static QString viewType() { return QStringLiteral("workbench.editor.settings2"); }

    explicit SettingsEditorProvider(nextpilot::plotscope::workbench::IConfigurationService &svc) : m_svc(&svc) {}

    bool canOpen(const nextpilot::plotscope::workbench::ResourceRef &ref) const override;
    QWidget *createEditor(const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent) override;

private:
    nextpilot::plotscope::workbench::IConfigurationService *m_svc = nullptr;
};

} // namespace nextpilot::plotscope::workbench::settings

#pragma once

#include "workbench/common/editor/editorInput.h"

#include <QHash>
#include <QPointer>

namespace nextpilot::plotscope::workbench {
class IThemeService;
}

namespace nextpilot::plotscope::protocol {

class ProtocolEditorWidget;

// 协议页作为 customEditor provider：约约形状对齐 EditorProvider / PlotEditorProvider。
// 只接管 *.psproto，保存/脏标记/另存/只读四语义由 widget 实现。
class ProtocolEditorProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    explicit ProtocolEditorProvider(nextpilot::plotscope::workbench::IThemeService *theme);

    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const override;
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;
    bool save(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool isDirty() const override;
    bool readonly() const override;
    void setDirtyCallback(std::function<void(bool)> callback) override;

private:
    nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    QHash<QString, QPointer<ProtocolEditorWidget>> m_editors;
    std::function<void(bool)> m_dirtyCallback;
};

} // namespace nextpilot::plotscope::protocol

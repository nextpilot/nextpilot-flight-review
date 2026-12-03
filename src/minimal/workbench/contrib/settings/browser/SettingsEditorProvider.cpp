#include "SettingsEditorProvider.h"

#include "SettingsEditorWidget.h"

namespace nextpilot::plotscope::workbench::settings {

bool SettingsEditorProvider::canOpen(const nextpilot::plotscope::workbench::ResourceRef &ref) const
{
    // 只认 settings: 伪协议 + application/json。
    return ref.mime == QLatin1String("application/json") && ref.uri.startsWith(QLatin1String("settings:"));
}

QWidget *SettingsEditorProvider::createEditor(const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent)
{
    auto *page = new SettingsEditorWidget(*m_svc, parent);
    page->setResourceRef(ref);
    return page;
}

} // namespace nextpilot::plotscope::workbench::settings

#include "workbench/contrib/preferences/browser/settingsEditor2.h"

#include "workbench/services/preferences/common/preferencesEditorInput.h"
#include "workbench/contrib/preferences/browser/settingsWidgets.h"

#include <QJsonValue>

namespace nextpilot::plotscope::workbench::settings {

bool SettingsEditor2::canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const
{
    // 只认 settings: 伪协议 + application/json。
    return ref.mime == QLatin1String("application/json") && ref.resource.startsWith(QLatin1String("settings:"));
}

QWidget *SettingsEditor2::createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                       QWidget *parent)
{
    return createEditor(ref, parent, nullptr);
}

QWidget *SettingsEditor2::createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                       QWidget *parent, const nextpilot::plotscope::workbench::EditorInputPtr &input)
{
    // 对位基准 SettingsEditor2.setInput：从 input.resolve() 拿真实 Settings2EditorModel，
    // 视图经模型读分组数据；无 typed input（兼容旧 viewType 直开）时退回自有模型。
    std::shared_ptr<Settings2EditorModel> model;
    if (auto typed = std::dynamic_pointer_cast<SettingsEditor2Input>(input))
        model = typed->resolve();
    if (!model)
        model = std::make_shared<Settings2EditorModel>(*m_svc);
    auto *page = new SettingsEditorWidget(model, parent);
    page->setResource(ref);
    // 关闭再开时恢复 viewState（对位基准 SettingsEditor2 viewState：query + target）。
    const QVariantMap state = getViewState();
    if (!state.isEmpty())
    {
        if (state.contains(QStringLiteral("query")))
            page->setSearch(state.value(QStringLiteral("query")).toString());
        if (state.contains(QStringLiteral("target")))
            page->setSettingsTarget(static_cast<ConfigurationTarget>(state.value(QStringLiteral("target")).toInt()));
    }
    return page;
}

QVariantMap SettingsEditor2::getViewState() const
{
    return nextpilot::plotscope::workbench::EditorPaneRegistry::instance().viewState(viewType());
}

void SettingsEditor2::setViewState(const QVariantMap &state)
{
    nextpilot::plotscope::workbench::EditorPaneRegistry::instance().setViewState(viewType(), state);
}

} // namespace nextpilot::plotscope::workbench::settings

#pragma once

// 对位 VSCode 1.148.0 services/preferences/common/preferencesEditorInput.ts:21 的
// SettingsEditor2Input（设置页编辑器输入）。
//
// 基准契约逐项对位：
//   static ID                 'workbench.input.settings2'  → ID()
//   get typeId()              SettingsEditor2Input.ID       → typeId()
//   resource                  URI(vscode-settings, 'settingseditor') → resource()
//   getName()                 "Settings"                    → getName()
//   getIcon()                 Codicon.settings              → getIcon()（本仓图标名）
//   matches(other)            super || instanceof           → matches()
//   resolve(): Settings2EditorModel                         → resolve()（返回**真实模型**）
//   dispose(): model.dispose()                              → dispose()
//
// 模型（Settings2EditorModel）放在同层 preferencesModels.h，与基准同目录同分工。

#include "workbench/common/editor/editorInput.h"
#include "workbench/services/preferences/common/preferencesModels.h"
#include "platform/configuration/common/configuration.h"

#include <QString>

#include <memory>

namespace nextpilot::plotscope::workbench::settings {

// 设置页独立输入类（对位 SettingsEditor2Input）。
class SettingsEditor2Input final : public nextpilot::plotscope::workbench::EditorInput
{
public:
    // 对位基准 static readonly ID = 'workbench.input.settings2'。
    static QString ID() { return QStringLiteral("workbench.input.settings2"); }

    // 对位基准 constructor(@IPreferencesService) → createSettings2EditorModel()：
    // 本仓由注入的 IConfigurationService 直接建 Settings2EditorModel（无独立 preferencesService）。
    explicit SettingsEditor2Input(IConfigurationService &svc) : m_model(std::make_shared<Settings2EditorModel>(svc)) {}

    // 对位基准 get typeId()。
    QString typeId() const override { return ID(); }
    // 对位基准 editorId：设置页经 registry 的 input→pane 映射绑定，不靠 editorId。
    QString editorId() const override { return {}; }
    // 对位基准 resource = URI.from({ scheme: Schemas.vscodeSettings, path: 'settingseditor' })。
    // 本仓无 URI 类型，以 "vscode-settings:settingseditor" 字符串承载（scheme 与基准逐字一致）。
    nextpilot::plotscope::workbench::IResourceEditorInput resource() const override
    {
        return {QStringLiteral("vscode-settings:settingseditor"), QStringLiteral("application/json"),
                QStringLiteral("Settings")};
    }
    // 对位基准 getName() → "Settings"。
    QString getName() const override { return QStringLiteral("Settings"); }
    // 对位基准 getIcon() → Codicon.settings；本仓图标名。
    QString getIcon() const override { return QStringLiteral("settings"); }

    // 对位基准 matches(other) = super.matches(other) || other instanceof SettingsEditor2Input：
    // 设置页输入是单例语义——任何同类输入都视为同一（基准 PreferencesService 缓存单个实例）。
    bool matches(const nextpilot::plotscope::workbench::EditorInput *other) const override
    {
        return this == other || (other && other->typeId() == ID());
    }

    // 对位基准 resolve(): Promise<Settings2EditorModel>；本仓同步返回**真实模型**。
    std::shared_ptr<Settings2EditorModel> resolve() const { return m_model; }

    // 对位基准 dispose()：model.dispose()。
    void dispose() { m_model->dispose(); }

private:
    std::shared_ptr<Settings2EditorModel> m_model;
};

} // namespace nextpilot::plotscope::workbench::settings

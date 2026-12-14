#pragma once

// 对位 VSCode 1.148.0 services/preferences/common/preferencesEditorInput.ts:21-64 的
// SettingsEditor2Input：设置页的**独立输入类**，有自己的 typeId / resource / name / icon，
// 与通用 IResourceEditorInput（纯数据引用）分开。
//
// 基准契约逐项对位：
//   static ID                 'workbench.input.settings2'  → ID()
//   get typeId()              SettingsEditor2Input.ID       → typeId()
//   resource                  URI(vscode-settings, 'settingseditor') → resource()
//   getName()                 "Settings"                    → getName()
//   getIcon()                 Codicon.settings              → getIcon()（本仓图标名）
//   matches(other)            super || instanceof           → matches()
//   resolve(): Settings2EditorModel                         → resolve()
//   dispose(): model.dispose()                              → dispose()
//
// 形态差异（如实登记）：基准 resolve() 返回真实 Settings2EditorModel 异步对象；本仓设置页直接读
// IConfigurationService，没有独立 model 类，故以配置服务句柄作为"已解析模型"承载（resolve() 返回
// 该句柄，dispose 不持有所有权——服务由 Workbench 统管生命周期）。不造假的平行 model 类。

#include "workbench/common/editor/editorInput.h"

#include <QString>
#include <memory>

namespace nextpilot::plotscope::workbench::settings {

// 本仓"已解析的设置模型"（对位基准 Settings2EditorModel 的语义角色）：标记输入已被解析、
// 承载设置页的声明/分层数据源入口。基准由 IPreferencesService.createSettings2EditorModel() 建；
// 本仓视图直接读 Workbench 注入的 IConfigurationService，故模型只需作为"已解析"句柄存在，
// 不重复持有配置服务（避免服务类型/生命周期重复持有）。
class Settings2EditorModel
{
public:
    Settings2EditorModel() = default;
};

// 设置页独立输入类（对位 SettingsEditor2Input）。
class SettingsEditor2Input final : public nextpilot::plotscope::workbench::EditorInput
{
public:
    // 对位基准 static readonly ID = 'workbench.input.settings2'。
    static QString ID() { return QStringLiteral("workbench.input.settings2"); }

    // 对位基准 constructor(@IPreferencesService) → createSettings2EditorModel()：
    // 本仓构造即建"已解析模型"句柄，不需要 DI（配置服务由视图侧 Workbench 注入）。
    SettingsEditor2Input() : m_model(std::make_shared<Settings2EditorModel>()) {}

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

    // 对位基准 resolve(): Promise<Settings2EditorModel>；本仓同步返回模型句柄。
    std::shared_ptr<Settings2EditorModel> resolve() const { return m_model; }

    // 对位基准 dispose()：释放模型。本仓模型不拥有外部服务，重置句柄即可。
    void dispose() { m_model.reset(); }

private:
    std::shared_ptr<Settings2EditorModel> m_model;
};

} // namespace nextpilot::plotscope::workbench::settings

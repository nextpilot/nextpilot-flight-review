#pragma once

// 对位 VSCode 1.148.0 services/preferences/common/preferencesEditorInput.ts:21-64 的
// SettingsEditor2Input，以及 preferencesModels.ts 的 Settings2EditorModel。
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
// Settings2EditorModel 对位 preferencesModels.ts：持有 configurationService，订阅
// onDidChangeConfiguration 标脏并发 onDidChangeGroups；settingsGroups getter 从配置服务
// 读回声明分组（基准从 DefaultSettings.getSettingsGroups）；setAdditionalGroups 追加外部
// 分组；dispose 退订。视图从模型读分组数据，不再绕过模型直读服务。

#include "workbench/common/editor/editorInput.h"
#include "platform/configuration/common/configuration.h"

#include <QString>
#include <functional>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::workbench::settings {

using nextpilot::plotscope::workbench::IConfigurationNode;

// 对位基准 Settings2EditorModel（preferencesModels.ts）：设置页的**数据模型**。
// 持有配置服务作为声明/分层值数据源，订阅配置变更 → 标脏 + 发 onDidChangeGroups；
// settingsGroups 在脏时从服务重读，非脏时返回缓存（对位基准 getSettingsGroups(dirty)）。
class Settings2EditorModel
{
public:
    using GroupsChangedHandler = std::function<void()>;

    explicit Settings2EditorModel(IConfigurationService &svc) : m_svc(svc)
    {
        // 对位基准 constructor 订阅 configurationService.onDidChangeConfiguration +
        // Registry.onDidSchemaChange → dirty + fire。本仓配置声明变更同走 onDidChangeConfiguration
        // （reloaded 广播全量变更），schema 变更亦经此通道，故一条订阅覆盖两种触发。
        m_configSub = m_svc.onDidChangeConfiguration([this](const ConfigurationChangeEvent &) {
            m_dirty = true;
            fireGroupsChanged();
        });
    }

    ~Settings2EditorModel() { dispose(); }

    Settings2EditorModel(const Settings2EditorModel &) = delete;
    Settings2EditorModel &operator=(const Settings2EditorModel &) = delete;

    // 对位基准 onDidChangeGroups: Event<void>。返回 disposable（C++ 承载 TS 事件订阅）。
    std::unique_ptr<base::IDisposable> onDidChangeGroups(GroupsChangedHandler handler)
    {
        m_groupHandlers.append(std::move(handler));
        // 订阅返回句柄：dispose 时仅摘除该 handler，不影响其他订阅者。
        return std::unique_ptr<base::IDisposable>(new GroupsChangedSubscription(this, m_groupHandlers.size() - 1));
    }

    // 对位基准 get settingsGroups()：脏时从数据源重读 + 追加 additionalGroups，随后清脏。
    const QList<IConfigurationNode> &settingsGroups()
    {
        if (m_dirty)
        {
            m_groups = m_svc.configurations();
            m_groups.append(m_additionalGroups);
            m_dirty = false;
        }
        return m_groups;
    }

    // 对位基准 setAdditionalGroups(groups)：编程式追加声明之外的分组。
    void setAdditionalGroups(QList<IConfigurationNode> groups)
    {
        m_additionalGroups = std::move(groups);
        m_dirty = true;
        fireGroupsChanged();
    }

    IConfigurationService &configurationService() const { return m_svc; }
    bool isDisposed() const { return m_disposed; }

    // 对位基准 dispose()：退订配置变更并清空事件订阅。
    void dispose()
    {
        if (m_disposed)
            return;
        m_disposed = true;
        // IDisposable 须显式 dispose()（unique_ptr::reset 只析构、不调 dispose）。
        if (m_configSub)
            m_configSub->dispose();
        m_configSub.reset();
        m_groupHandlers.clear();
    }

private:
    class GroupsChangedSubscription final : public base::IDisposable
    {
    public:
        GroupsChangedSubscription(Settings2EditorModel *model, int index) : m_model(model), m_index(index) {}
        void dispose() override
        {
            if (m_model && m_index >= 0 && m_index < m_model->m_groupHandlers.size())
                m_model->m_groupHandlers[m_index] = nullptr;
            m_model = nullptr;
            m_index = -1;
        }

    private:
        Settings2EditorModel *m_model = nullptr;
        int m_index = -1;
    };

    void fireGroupsChanged()
    {
        // 拷贝后遍历：handler 可能在回调里 dispose 订阅，避免迭代中改容器。
        const QList<GroupsChangedHandler> snapshot = m_groupHandlers;
        for (const auto &h : snapshot)
            if (h)
                h();
    }

    IConfigurationService &m_svc;
    std::unique_ptr<base::IDisposable> m_configSub;
    QList<GroupsChangedHandler> m_groupHandlers;
    QList<IConfigurationNode> m_groups;
    QList<IConfigurationNode> m_additionalGroups;
    bool m_dirty = true;
    bool m_disposed = false;
};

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

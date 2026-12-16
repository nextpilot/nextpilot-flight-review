#pragma once

// 对位 VSCode 1.148.0 services/preferences/common/preferencesModels.ts:204 的
// Settings2EditorModel（本仓只取设置页数据模型这一段；基准该文件另有
// AbstractSettingsModel / DefaultSettings / SettingsEditorModel，本仓无对应实现）。
//
// 基准契约逐项对位：
//   构造订阅 configurationService.onDidChangeConfiguration → dirty + fire
//   onDidChangeGroups: Event<void>            → onDidChangeGroups(handler) 返回可释放句柄
//   get settingsGroups()                      → settingsGroups()（脏时重读，非脏返回缓存）
//   setAdditionalGroups(groups)               → setAdditionalGroups()
//   dispose()                                 → dispose()

#include "base/common/lifecycle.h"
#include "platform/configuration/common/configuration.h"

#include <QList>

#include <functional>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::workbench::settings {

using nextpilot::plotscope::workbench::IConfigurationNode;

class Settings2EditorModel
{
public:
    using GroupsChangedHandler = std::function<void()>;

    explicit Settings2EditorModel(IConfigurationService &svc) : m_svc(svc)
    {
        // 对位基准 constructor 订阅 configurationService.onDidChangeConfiguration +
        // Registry.onDidSchemaChange → dirty + fire。本仓配置声明变更同走 onDidChangeConfiguration
        // （reloaded 广播全量变更），schema 变更亦经此通道，故一条订阅覆盖两种触发。
        m_configSub = m_svc.onDidChangeConfiguration([this](const IConfigurationChangeEvent &) {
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

} // namespace nextpilot::plotscope::workbench::settings

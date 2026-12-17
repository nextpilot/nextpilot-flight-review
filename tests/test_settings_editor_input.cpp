// SettingsEditor2Input + Settings2EditorModel 契约验收（headless）。
// 对位 VSCode 1.148.0 services/preferences/common/preferencesEditorInput.ts:21-64 的
// SettingsEditor2Input，以及 preferencesModels.ts 的 Settings2EditorModel。
#include "workbench/services/preferences/common/preferencesEditorInput.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::workbench;
using namespace nextpilot::plotscope::workbench::settings;

namespace {

// 轻量 headless 配置服务：只实现 model 需要的数据源契约，可精确触发变更事件验证脏标记。
class FakeConfigurationService final : public IConfigurationService
{
public:
    std::unique_ptr<base::IDisposable>
    onDidChangeConfiguration(std::function<void(const IConfigurationChangeEvent &)> listener) override
    {
        m_listeners.append(std::move(listener));
        return std::unique_ptr<base::IDisposable>(new Sub(this, m_listeners.size() - 1));
    }
    QJsonValue getValue(const QString &) const override { return {}; }
    void updateValue(const QString &, const QJsonValue &) override {}
    void updateValue(const QString &, const QJsonValue &, ConfigurationTarget) override {}
    IConfigurationValue<QJsonValue> inspect(const QString &) const override { return {}; }
    void reloadConfiguration(ConfigurationTarget) override {}
    QStringList keys() const override { return {}; }
    QJsonObject getConfigurationData() const override { return {}; }
    QList<IConfigurationNode> configurations() const override { return m_configs; }
    QList<IConfigurationService::Diagnostic> diagnostics() const override { return {}; }

    void setConfigs(QList<IConfigurationNode> configs) { m_configs = std::move(configs); }
    void fireChange()
    {
        IConfigurationChangeEvent event;
        event.source = ConfigurationTarget::User;
        const auto snapshot = m_listeners;
        for (const auto &l : snapshot)
            if (l)
                l(event);
    }
    int listenerCount() const
    {
        int n = 0;
        for (const auto &l : m_listeners)
            if (l)
                ++n;
        return n;
    }

private:
    class Sub final : public base::IDisposable
    {
    public:
        Sub(FakeConfigurationService *svc, int index) : m_svc(svc), m_index(index) {}
        void dispose() override
        {
            if (m_svc && m_index >= 0 && m_index < m_svc->m_listeners.size())
                m_svc->m_listeners[m_index] = nullptr;
            m_svc = nullptr;
            m_index = -1;
        }

    private:
        FakeConfigurationService *m_svc = nullptr;
        int m_index = -1;
    };

    QList<IConfigurationNode> m_configs;
    QList<std::function<void(const IConfigurationChangeEvent &)>> m_listeners;
};

IConfigurationNode makeNode(const QString &id, int propCount)
{
    IConfigurationNode node;
    node.id = id;
    node.title = id;
    for (int i = 0; i < propCount; ++i)
    {
        IConfigurationPropertySchema prop;
        prop.key = id + QStringLiteral(".p%1").arg(i);
        prop.category = id;
        node.properties.append(prop);
    }
    return node;
}

} // namespace

TEST_CASE("settingsEditor2Input.typeIdentity")
{
    FakeConfigurationService svc;
    SettingsEditor2Input input(svc);

    // 对位基准 static ID / get typeId()：workbench.input.settings2。
    CHECK(SettingsEditor2Input::ID() == QStringLiteral("workbench.input.settings2"));
    CHECK(input.typeId() == QStringLiteral("workbench.input.settings2"));
    CHECK(input.editorId().isEmpty());
    CHECK(input.getName() == QStringLiteral("Settings"));
    CHECK(input.getIcon() == QStringLiteral("settings"));
}

TEST_CASE("settingsEditor2Input.resource")
{
    FakeConfigurationService svc;
    SettingsEditor2Input input(svc);
    const IResourceEditorInput ref = input.resource();
    CHECK(ref.resource == QStringLiteral("vscode-settings:settingseditor"));
    CHECK(ref.mime == QStringLiteral("application/json"));
    CHECK(ref.label == QStringLiteral("Settings"));
}

TEST_CASE("settingsEditor2Input.matches")
{
    FakeConfigurationService svc;
    SettingsEditor2Input a(svc);
    SettingsEditor2Input b(svc);
    CHECK(a.matches(&a));
    CHECK(a.matches(&b));
    CHECK(b.matches(&a));

    struct OtherInput final : EditorInput
    {
        QString typeId() const override { return QStringLiteral("workbench.input.other"); }
        IResourceEditorInput resource() const override { return {}; }
    } other;
    CHECK_FALSE(a.matches(&other));
    CHECK_FALSE(other.matches(&a));
}

TEST_CASE("settingsEditor2Input.inheritsEditorInput")
{
    FakeConfigurationService svc;
    SettingsEditor2Input input(svc);
    EditorInput *asBase = &input;
    CHECK(asBase != nullptr);
    CHECK(asBase->typeId() == QStringLiteral("workbench.input.settings2"));
    CHECK(asBase->resource().resource == QStringLiteral("vscode-settings:settingseditor"));
}

TEST_CASE("settingsEditor2Input.resolveReturnsRealModel")
{
    FakeConfigurationService svc;
    SettingsEditor2Input input(svc);

    // resolve() 返回真实模型（非 null），且同一实例（对位基准缓存的 _settingsModel）。
    auto model = input.resolve();
    CHECK(static_cast<bool>(model));
    CHECK(input.resolve().get() == model.get());
    CHECK(&model->configurationService() == &svc);

    // dispose() → model.dispose()：标记已释放，退订配置变更。
    CHECK_FALSE(model->isDisposed());
    CHECK(svc.listenerCount() == 1);
    input.dispose();
    CHECK(model->isDisposed());
    CHECK(svc.listenerCount() == 0); // 退订生效：listener 句柄被置空
}

TEST_CASE("settingsEditorModel.settingsGroupsCachedAndDirty")
{
    FakeConfigurationService svc;
    svc.setConfigs({makeNode(QStringLiteral("group.a"), 2)});
    Settings2EditorModel model(svc);

    // 首次读：从服务重读 + 缓存。
    const auto &groups = model.settingsGroups();
    CHECK(groups.size() == 1);
    CHECK(groups.first().properties.size() == 2);

    // 服务数据变了但没有变更事件 → 缓存不刷新（对位基准 dirty=false 直接返回缓存）。
    svc.setConfigs({makeNode(QStringLiteral("group.a"), 5)});
    CHECK(model.settingsGroups().first().properties.size() == 2);

    // 配置变更事件 → 标脏 → 下次读重取新数据。
    svc.fireChange();
    CHECK(model.settingsGroups().first().properties.size() == 5);
}

TEST_CASE("settingsEditorModel.onDidChangeGroups")
{
    FakeConfigurationService svc;
    Settings2EditorModel model(svc);

    int fired = 0;
    auto sub = model.onDidChangeGroups([&fired]() { ++fired; });

    svc.fireChange();
    CHECK(fired == 1); // 配置变更 → 发 onDidChangeGroups（对位基准 fire）

    // 订阅句柄 dispose 后不再收到通知。
    sub->dispose();
    svc.fireChange();
    CHECK(fired == 1);
}

TEST_CASE("settingsEditorModel.additionalGroupsAndDispose")
{
    FakeConfigurationService svc;
    svc.setConfigs({makeNode(QStringLiteral("group.a"), 1)});
    Settings2EditorModel model(svc);

    // setAdditionalGroups → 追加到 settingsGroups 并标脏 + fire。
    int fired = 0;
    model.onDidChangeGroups([&fired]() { ++fired; });
    model.setAdditionalGroups({makeNode(QStringLiteral("group.extra"), 3)});
    CHECK(fired == 1);
    CHECK(model.settingsGroups().size() == 2);
    CHECK(model.settingsGroups().last().id == QStringLiteral("group.extra"));

    // dispose → 退订配置变更；后续变更不再发 onDidChangeGroups。
    CHECK(svc.listenerCount() == 1);
    model.dispose();
    CHECK(model.isDisposed());
    CHECK(svc.listenerCount() == 0);
    model.dispose(); // 幂等
    CHECK(model.isDisposed());
    svc.fireChange();
    CHECK(fired == 1);
}

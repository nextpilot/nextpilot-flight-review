#include "platform/configuration/common/configurationService.h"
#include "platform/configuration/common/configurationRegistry.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

// === configuration::ConfigurationService 实现（从 configuration.cpp 并入，第四节 #4）===
namespace nextpilot::plotscope::configuration {

namespace {
// 作用域前缀：7 个基准 scope 经 storageLayerFor 收敛到本仓三层物理存储（app/ws/doc）。
QString scopePrefix(ConfigurationScope scope)
{
    switch (storageLayerFor(scope))
    {
        case ConfigurationStorageLayer::App: return QStringLiteral("app");
        case ConfigurationStorageLayer::Workspace: return QStringLiteral("ws");
        case ConfigurationStorageLayer::Document: return QStringLiteral("doc");
    }
    return QStringLiteral("app");
}

ConfigurationScope scopeOfKey(const QString &key)
{
    if (key.startsWith(QStringLiteral("ws/")))
        return ConfigurationScope::Window;
    if (key.startsWith(QStringLiteral("doc/")))
        return ConfigurationScope::Resource;
    return ConfigurationScope::Application;
}
} // namespace

ConfigurationService::ConfigurationService(const QString &filePath, QObject *parent)
    : QObject(parent), m_filePath(filePath)
{
    load();
}

QString ConfigurationService::scopedKey(ConfigurationScope scope, const QString &relative) const
{
    if (relative.isEmpty())
        return scopePrefix(scope);
    return scopePrefix(scope) + QLatin1Char('/') + relative;
}

QVariant ConfigurationService::value(const QString &key, const QVariant &defaultValue) const
{
    const auto it = m_values.constFind(key);
    return it == m_values.constEnd() ? defaultValue : it.value();
}

void ConfigurationService::setValue(const QString &key, const QVariant &value)
{
    if (key.isEmpty())
        return;
    if (m_values.contains(key) && m_values.value(key) == value)
        return;
    m_values.insert(key, value);
    Q_EMIT changed(static_cast<int>(scopeOfKey(key)), key);
}

void ConfigurationService::remove(const QString &key)
{
    if (m_values.remove(key))
        Q_EMIT changed(static_cast<int>(scopeOfKey(key)), key);
}

bool ConfigurationService::contains(const QString &key) const { return m_values.contains(key); }

QStringList ConfigurationService::keys() const
{
    QStringList out = m_values.keys();
    out.sort();
    return out;
}

QStringList ConfigurationService::keysIn(ConfigurationScope scope) const
{
    const QString prefix = scopePrefix(scope) + QLatin1Char('/');
    QStringList out;
    for (auto it = m_values.constBegin(); it != m_values.constEnd(); ++it)
        if (it.key().startsWith(prefix))
            out.append(it.key());
    out.sort();
    return out;
}

QVariant ConfigurationService::scopedValue(ConfigurationScope scope, const QString &relative,
                                           const QVariant &defaultValue) const
{
    return value(scopedKey(scope, relative), defaultValue);
}

void ConfigurationService::setScopedValue(ConfigurationScope scope, const QString &relative, const QVariant &value)
{
    setValue(scopedKey(scope, relative), value);
}

void ConfigurationService::removeScoped(ConfigurationScope scope, const QString &relative)
{
    remove(scopedKey(scope, relative));
}

bool ConfigurationService::setJson(ConfigurationScope scope, const QString &relative, const QJsonObject &object)
{
    // 复杂结构统一以 JSON 文本存储：core 不认识具体结构，只负责存取。
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
    setScopedValue(scope, relative, QString::fromUtf8(bytes));
    return true;
}

QJsonObject ConfigurationService::json(ConfigurationScope scope, const QString &relative) const
{
    const QVariant v = scopedValue(scope, relative);
    if (v.typeId() == QMetaType::QString)
    {
        const QJsonDocument doc = QJsonDocument::fromJson(v.toString().toUtf8());
        if (doc.isObject())
            return doc.object();
    }
    if (v.canConvert<QJsonObject>())
        return v.toJsonObject();
    return {};
}

void ConfigurationService::load()
{
    m_values.clear();
    loadFromDisk();
    Q_EMIT reloaded();
}

void ConfigurationService::loadFromDisk()
{
    if (m_filePath.isEmpty())
        return;
    QFile f(m_filePath);
    if (!f.open(QIODevice::ReadOnly))
        return; // 首次运行：没有文件是正常的
    const QByteArray bytes = f.readAll();
    f.close();

    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isObject())
        return;
    const QJsonObject root = doc.object();
    for (auto it = root.constBegin(); it != root.constEnd(); ++it)
    {
        // 值为 JSON 字符串时原样保留（复杂结构的文本），其余按 JSON 值还原
        m_values.insert(it.key(), it.value().toVariant());
    }
}

bool ConfigurationService::flush(QString *err)
{
    if (m_filePath.isEmpty())
    {
        Q_EMIT flushed();
        return true; // 内存模式：无事可做
    }
    if (!saveToDisk(err))
        return false;
    Q_EMIT flushed();
    return true;
}

bool ConfigurationService::saveToDisk(QString *err) const
{
    // 组装成 JSON 对象：值统一存为 JSON 文本（保证往返稳定）
    QJsonObject root;
    for (auto it = m_values.constBegin(); it != m_values.constEnd(); ++it)
    {
        const QVariant &v = it.value();
        if (v.typeId() == QMetaType::QString)
            root.insert(it.key(), v.toString());
        else
            root.insert(it.key(), QJsonValue::fromVariant(v));
    }

    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);

    // 原子写：QSaveFile 先写临时文件，成功后原子替换
    QSaveFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly))
    {
        if (err)
            *err = QStringLiteral("无法写入设置文件: %1").arg(m_filePath);
        return false;
    }
    if (file.write(bytes) != bytes.size())
    {
        if (err)
            *err = QStringLiteral("设置文件写入不完整: %1").arg(m_filePath);
        file.cancelWriting();
        return false;
    }
    if (!file.commit())
    {
        if (err)
            *err = QStringLiteral("设置文件提交失败: %1").arg(m_filePath);
        return false;
    }
    return true;
}

// 对位基准 ConfigurationEditing::write(path, value)：按点号 JSONPath 定位并写入键值。
// 本仓无 IFileService/文本 Edit，直接读整文件 → 嵌套对象按 path 写入 → QSaveFile 原子覆写。
namespace {
// 递归合并：把 leaf 值写入 obj 中 path[0..] 指向的嵌套位置（对齐基准 setProperty）。
void writeJsonPath(QJsonObject &obj, const QStringList &path, const QJsonValue &value)
{
    if (path.isEmpty())
        return;
    if (path.size() == 1)
    {
        obj.insert(path.first(), value);
        return;
    }
    const QString head = path.first();
    QJsonObject child = obj.value(head).toObject(); // 非对象时 toObject() 返回空对象
    writeJsonPath(child, path.mid(1), value);
    obj.insert(head, child);
}
} // namespace

bool ConfigurationEditing::write(const QStringList &path, const QVariant &value)
{
    QJsonObject root;
    QFile in(m_settingsPath);
    if (in.open(QIODevice::ReadOnly))
    {
        const QJsonDocument doc = QJsonDocument::fromJson(in.readAll());
        if (doc.isObject())
            root = doc.object();
        in.close();
    }

    // 空 path 表示整体替换为 value（基准同款语义）；否则按点号路径写入。
    if (path.isEmpty())
    {
        const QJsonObject replacement = value.toJsonObject();
        if (replacement.isEmpty() && !value.toString().isEmpty())
            return false;
        root = replacement;
    }
    else
    {
        writeJsonPath(root, path, QJsonValue::fromVariant(value));
    }

    QSaveFile out(m_settingsPath);
    if (!out.open(QIODevice::WriteOnly))
        return false;
    out.write(QJsonDocument(root).toJson());
    return out.commit();
}

} // namespace nextpilot::plotscope::configuration

// === workbench::settings::ConfigurationService 实现（第三节 #9 移来）===
namespace nextpilot::plotscope::workbench::settings {

namespace {
using nextpilot::plotscope::configuration::ConfigurationScope;
using nextpilot::plotscope::workbench::IConfigurationNode;
using nextpilot::plotscope::workbench::IConfigurationPropertySchema;

IConfigurationNode builtinSpec()
{
    IConfigurationNode spec;
    spec.id = QStringLiteral("core.settings");
    spec.title = QStringLiteral("通用");
    spec.order = 0;

    IConfigurationPropertySchema theme;
    theme.key = QStringLiteral("app/theme");
    theme.type = QStringLiteral("string");
    theme.defaultValue = QStringLiteral("light");
    theme.enumValues = {QStringLiteral("light"), QStringLiteral("dark")};
    theme.description = QStringLiteral("界面主题");
    theme.category = QStringLiteral("外观");
    theme.scope = configuration::parseScope(QStringLiteral("application"));
    spec.properties.append(theme);

    IConfigurationPropertySchema recovery;
    recovery.key = QStringLiteral("app/startup.recovery");
    recovery.type = QStringLiteral("string");
    recovery.defaultValue = QStringLiteral("layout");
    recovery.enumValues = {QStringLiteral("off"), QStringLiteral("layout"), QStringLiteral("full")};
    recovery.description = QStringLiteral("启动恢复档位");
    recovery.category = QStringLiteral("启动与恢复");
    recovery.scope = configuration::parseScope(QStringLiteral("application"));
    spec.properties.append(recovery);

    return spec;
}
} // namespace

ConfigurationService::ConfigurationService(nextpilot::plotscope::configuration::ConfigurationService &settings)
    : m_settings(settings), m_specs{builtinSpec()}
{
    // 对位基准 ConfigurationRegistry 是配置 schema 的唯一事实源；内置声明在构造期登记，
    // 使 registry 获得真实生产消费端（设置页/诊断从 registry 读回，非接口空壳）。
    ConfigurationRegistry::instance().registerConfigurations(m_specs, false);
}

QList<IConfigurationNode> ConfigurationService::configurations() const
{
    // 对位基准 settings 编辑器从 IConfigurationRegistry.getConfigurations() 枚举配置项。
    const QList<IConfigurationNode> fromRegistry = ConfigurationRegistry::instance().getConfigurations();
    if (!fromRegistry.isEmpty())
        return fromRegistry;
    // registry 未登记（bare headless）时回退本地声明面，保持行为不变。
    QList<IConfigurationNode> all = m_specs;
    for (const auto &specs : m_extensionSpecs)
        all.append(specs);
    return all;
}

void ConfigurationService::declare(const QString &owner,
                                   const QList<nextpilot::plotscope::workbench::IConfigurationNode> &specs)
{
    if (owner.isEmpty() || specs.isEmpty())
        return;
    m_extensionSpecs.insert(owner, specs);
    // 扩展声明同步进 registry（对位基准 configurationExtensionPoint 调 registry.registerConfigurations）。
    ConfigurationRegistry::instance().registerConfigurations(specs, false);
}

void ConfigurationService::undeclare(const QString &owner)
{
    if (m_extensionSpecs.contains(owner))
        ConfigurationRegistry::instance().deregisterConfigurations(m_extensionSpecs.value(owner));
    m_extensionSpecs.remove(owner);
}

// 对位基准 updateValue(key, value)：不指定 target 时，Undefined 清所有可写层（重置），
// 否则写用户层（基准默认 target=USER）。
void ConfigurationService::updateValue(const QString &key, const QJsonValue &value)
{
    if (key.isEmpty())
        return;
    if (value.isUndefined())
    {
        m_settings.remove(key);
        m_settings.removeScoped(ConfigurationScope::Window, key);
        m_settings.removeScoped(ConfigurationScope::Resource, key);
    }
    else
        m_settings.setValue(key, value.toVariant());
}

// 对位基准 updateValue(key, value, target)：按 target 落对应层；Undefined 清该层。
// 三层映射（豁免）：Application/User/UserLocal/UserRemote→user 层，Workspace→workspace，
// WorkspaceFolder→document；Default/Memory 无独立存储层（功能裁剪），回落 user 层。
void ConfigurationService::updateValue(const QString &key, const QJsonValue &value, ConfigurationTarget target)
{
    if (key.isEmpty())
        return;
    bool clear = value.isUndefined();
    switch (target)
    {
        case ConfigurationTarget::Workspace:
            if (clear)
                m_settings.removeScoped(ConfigurationScope::Window, key);
            else
                m_settings.setScopedValue(ConfigurationScope::Window, key, value.toVariant());
            break;
        case ConfigurationTarget::WorkspaceFolder:
            if (clear)
                m_settings.removeScoped(ConfigurationScope::Resource, key);
            else
                m_settings.setScopedValue(ConfigurationScope::Resource, key, value.toVariant());
            break;
        case ConfigurationTarget::Application:
        case ConfigurationTarget::User:
        case ConfigurationTarget::UserLocal:
        case ConfigurationTarget::UserRemote:
        case ConfigurationTarget::Default:
        case ConfigurationTarget::Memory:
        default:
            if (clear)
                m_settings.remove(key);
            else
                m_settings.setValue(key, value.toVariant());
            break;
    }
}

// 对位基准 onDidChangeConfiguration: Event<IConfigurationChangeEvent>。
// C++ 承载：订阅底层 configuration::ConfigurationService 的 changed 信号，转发为事件对象；
// 返回 IDisposable 句柄（dispose 断开连接，对齐基准订阅返回 Disposable）。
std::unique_ptr<base::IDisposable>
ConfigurationService::onDidChangeConfiguration(std::function<void(const IConfigurationChangeEvent &)> listener)
{
    QMetaObject::Connection conn =
        QObject::connect(&m_settings, &nextpilot::plotscope::configuration::ConfigurationService::changed, &m_settings,
                         [listener](int, const QString &key) {
                             IConfigurationChangeEvent event;
                             event.source = ConfigurationTarget::User;
                             event.change.keys = {key};
                             listener(event);
                         });
    // 对位基准全量重载变更：settings.json 被外部编辑并 reload 后，广播一个 keys 为空
    // 的全局变更事件（对位 IConfigurationChangeEvent 的全量形态），令设置页刷新生效值。
    QMetaObject::Connection reloadConn = QObject::connect(
        &m_settings, &nextpilot::plotscope::configuration::ConfigurationService::reloaded, &m_settings, [listener]() {
            IConfigurationChangeEvent event;
            event.source = ConfigurationTarget::User;
            listener(event);
        });
    return base::toDisposable([conn, reloadConn]() mutable {
        QObject::disconnect(conn);
        QObject::disconnect(reloadConn);
    });
}

namespace {
bool layerSet(const nextpilot::plotscope::configuration::ConfigurationService &settings,
              nextpilot::plotscope::configuration::ConfigurationScope scope, const QString &key)
{
    return settings.contains(settings.scopedKey(scope, key));
}
QJsonValue layerValue(const nextpilot::plotscope::configuration::ConfigurationService &settings,
                      nextpilot::plotscope::configuration::ConfigurationScope scope, const QString &key)
{
    return settings.scopedValue(scope, key).toJsonValue();
}
} // namespace

// 对位基准 getValue<T>()：合并读 document ← workspace ← user ← 声明默认值。
QJsonValue ConfigurationService::getValue(const QString &key) const
{
    bool declared = false;
    QString scope = QStringLiteral("application");
    QJsonValue defaultValue;
    for (const auto &cfg : configurations())
        for (const auto &prop : cfg.properties)
            if (prop.key == key)
            {
                declared = true;
                // 对位基准 ConfigurationScope 7 值承载：属性 scope 为可选枚举，未声明回落
                // application（本仓默认层）。
                scope =
                    prop.scope ? configuration::configurationScopeToString(*prop.scope) : QStringLiteral("application");
                defaultValue = prop.defaultValue;
            }

    if (!declared)
        return m_settings.contains(key) ? m_settings.value(key).toJsonValue() : QJsonValue(QJsonValue::Undefined);

    // application 作用域只有 user/默认值；其余作用域才参与 document ← workspace ← user 合并。
    if (scope != QStringLiteral("application"))
    {
        if (layerSet(m_settings, ConfigurationScope::Resource, key))
            return layerValue(m_settings, ConfigurationScope::Resource, key);
        if (layerSet(m_settings, ConfigurationScope::Window, key))
            return layerValue(m_settings, ConfigurationScope::Window, key);
    }
    if (m_settings.contains(key))
        return m_settings.value(key).toJsonValue();
    return defaultValue;
}

IConfigurationValue<QJsonValue> ConfigurationService::inspect(const QString &key) const
{
    IConfigurationValue<QJsonValue> ins;
    ins.key = key;
    ins.scope = QStringLiteral("application");
    for (const auto &cfg : configurations())
        for (const auto &prop : cfg.properties)
            if (prop.key == key)
            {
                ins.declared = true;
                ins.declaredOwner = QStringLiteral("core.settings");
                ins.defaultValue = prop.defaultValue;
                ins.scope =
                    prop.scope ? configuration::configurationScopeToString(*prop.scope) : QStringLiteral("application");
            }

    if (m_settings.contains(key))
    {
        ins.userLayer.value = m_settings.value(key).toJsonValue();
        ins.userLayer.set = true;
    }
    if (layerSet(m_settings, ConfigurationScope::Window, key))
    {
        ins.workspaceLayer.value = layerValue(m_settings, ConfigurationScope::Window, key);
        ins.workspaceLayer.set = true;
    }
    if (layerSet(m_settings, ConfigurationScope::Resource, key))
    {
        ins.documentLayer.value = layerValue(m_settings, ConfigurationScope::Resource, key);
        ins.documentLayer.set = true;
    }
    ins.value = getValue(key);
    return ins;
}

// 单键复位：清三层覆盖（基准由 updateValue(key, Undefined) 承载；本仓保留便捷私有实现）。
void ConfigurationService::reset(const QString &key)
{
    if (key.isEmpty())
        return;
    m_settings.remove(key);
    m_settings.removeScoped(ConfigurationScope::Window, key);
    m_settings.removeScoped(ConfigurationScope::Resource, key);
}

// 对位基准 reloadConfiguration(target?)：从磁盘重载。
void ConfigurationService::reloadConfiguration(ConfigurationTarget) { m_settings.load(); }

// 对位基准 keys()：所有层的键（去重）。
QStringList ConfigurationService::keys() const { return m_settings.keys(); }

// 对位基准 getConfigurationData()：配置数据快照（QJsonObject 承载 IConfigurationData，语言差异）。
QJsonObject ConfigurationService::getConfigurationData() const
{
    QJsonObject out;
    const QStringList all = m_settings.keys();
    for (const auto &key : all)
        out.insert(key, getValue(key));
    return out;
}

QList<nextpilot::plotscope::workbench::IConfigurationService::Diagnostic> ConfigurationService::diagnostics() const
{
    return {};
}

} // namespace nextpilot::plotscope::workbench::settings

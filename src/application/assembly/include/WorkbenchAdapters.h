#pragma once

// A1b 装配层适配器：把 libs 具体 Hub 包成 workbench 的强类型接口。
// 只有本文件（装配层）允许 include 具体 Hub；模块侧只见 workbench 接口。
//
// 每个 adapter 只持有被引对象的引用（不拥有），生命周期归 AppContext / 各注册表。

#include "IDatasetAccess.h"
#include "ISourceAccess.h"
#include "IIngest.h"
#include "IRecorder.h"
#include "IPlayback.h"
#include "IWorkspace.h"
#include "ICommands.h"
#include "IScriptCapabilities.h"
#include "IPanelsService.h"
#include "IRibbonService.h"
#include "IFormatHints.h"
#include "IThemeService.h"
#include "IContributionsInstaller.h"
#include "IViewsService.h"
#include "IEditorService.h"
#include "IConfigurationService.h"
#include "SettingsEditorWidget.h"
#include "IEditorProvider.h"
#include "ResourceRef.h"

#include <QRegularExpression>

#include <functional>

#include "DatasetRegistry.h"
#include "SourceRegistry.h"
#include "IngestPipeline.h"
#include "JobRecorder.h"
#include "SettingsStore.h"
#include "DerivedSeriesHub.h"
#include "InteractionHub.h"
#include "AppContext.h"
#include "Intent.h"
#include "ExtensionRegistry.h"
#include "ViewRegistry.h"

// <QDebug> 仅为 ViewsService::openView 的 qWarning 诊断；本文件的适配器均为
// header-only 内联类，openView 亦内联定义，无法挪到 .cpp，故保留（勿据此 include 扩散依赖）。
#include <QDebug>
#include <QHash>
#include <QPair>
#include <QObject>
#include <QPointer>
#include <QVariantMap>
#include <algorithm>

namespace nextpilot::plotscope::assembly {
namespace ds = nextpilot::plotscope::dataset;
namespace ctx = nextpilot::plotscope::context;
namespace intent = nextpilot::plotscope::intent;
namespace rec = nextpilot::plotscope::recording;
namespace ui = nextpilot::plotscope::uischema;
namespace wb = nextpilot::plotscope::workbench;
namespace registry = nextpilot::plotscope::registry;
namespace parser = nextpilot::plotscope::parser;
namespace foundation = nextpilot::plotscope::foundation;
namespace host = nextpilot::plotscope::host;

// ---- IDatasetAccess ----
class DatasetAccessAdapter : public QObject, public ds::IDatasetAccess
{
    Q_OBJECT
public:
    explicit DatasetAccessAdapter(ds::DatasetRegistry &hub, QObject *parent = nullptr);

    const ds::Dataset *get(ds::DatasetId id) const override;
    QVector<ds::DatasetId> ids() const override;
    int count() const override;
    ds::Dataset *getMutable(ds::DatasetId id) override;
    bool remove(ds::DatasetId id) override;

    foundation::Subscription onDidAddDocument(std::function<void(const QString &id)> l) override;
    foundation::Subscription onDidRemoveDocument(std::function<void(const QString &id)> l) override;

private:
    ds::DatasetRegistry &m_hub;
};

// ---- ISourceAccess ----
class SourceAccessAdapter : public QObject, public ds::ISourceAccess
{
    Q_OBJECT
public:
    explicit SourceAccessAdapter(ds::SourceRegistry &hub, QObject *parent = nullptr);

    const ds::DataSourceInfo *get(int id) const override;
    int sourceOfDataset(int datasetId) const override;
    QVector<int> ids() const override;
    bool remove(int id, QVector<int> *datasetIds = nullptr) override;
    int sourceByOrigin(const QString &origin) const override;
    bool setState(int id, ds::SourceState state, const QString &error = QString()) override;
    void releaseOrigin(const QString &origin) override;
    bool addDataset(int id, int datasetId) override;
    int add(ds::DataSourceInfo info) override;
    bool update(int id, const ds::DataSourceInfo &info) override;
    void demandOrigin(const QString &origin) override;
    int count() const override;

    foundation::Subscription onDidAddSource(std::function<void(const QString &id)> l) override;
    foundation::Subscription onDidChangeSource(std::function<void(const QString &id)> l) override;
    foundation::Subscription onDidRemoveSource(std::function<void(const QString &id)> l) override;

private:
    ds::SourceRegistry &m_hub;
};

// ---- IIngest ----
class IngestAdapter : public QObject, public ds::IIngest
{
    Q_OBJECT
public:
    // 管道方法转发到宿主 IngestPipeline，加载生命周期转发 AppContext 信号（评论 52436915）。
    explicit IngestAdapter(ctx::AppContext &appCtx, ctx::IngestPipeline &pipeline, QObject *parent = nullptr);

    foundation::Result<int> bindParser(int sourceId, const ds::ParserBinding &binding,
                                       ds::DatasetId preferredDatasetId = ds::kInvalidDataset) override;
    qint64 feed(int sourceId, const uint8_t *data, qint64 size) override;
    void finish(int sourceId) override;
    QVector<ds::IngestChannel> channels(int sourceId) const override;

    foundation::Subscription onDidStartLoad(std::function<void()> l) override;
    foundation::Subscription onDidFinishLoad(std::function<void(bool ok)> l) override;
    foundation::Subscription onDidReportProgress(std::function<void(int, const QString &)> l) override;

private:
    ctx::AppContext &m_appCtx;
    ctx::IngestPipeline &m_pipe;
};

// ---- IRecorder / IPlayback ----
class RecorderAdapter : public rec::IRecorder
{
public:
    explicit RecorderAdapter(intent::JobRecorder &rec) : m_rec(rec) {}
    void begin() override { m_rec.begin(); }
    void record(const intent::Intent &i) override { m_rec.record(i); }
    bool isRecording() const override { return m_rec.isRecording(); }
    void setRecording(bool on) override { m_rec.setRecording(on); }
    int size() const override { return m_rec.size(); }
    void clear() override { m_rec.clear(); }

private:
    intent::JobRecorder &m_rec;
};

class PlaybackAdapter : public rec::IPlayback
{
public:
    bool load(const QJsonObject &jobJson, foundation::Result<void> *outError = nullptr) override;
    bool isLoaded() const override { return m_loaded; }
    int size() const override { return m_job.size(); }
    const intent::Intent *at(int i) const override;
    void clear() override;

private:
    intent::Job m_job;
    bool m_loaded = false;
};

// ---- IWorkspace ----
class WorkspaceAdapter : public wb::IWorkspace
{
public:
    WorkspaceAdapter(ds::IDatasetAccess &datasets, ds::ISourceAccess &sources, ds::IIngest &ingest,
                     rec::IRecorder &recorder, rec::IPlayback &playback, ctx::SettingsStore &settings,
                     ctx::DerivedSeriesHub &derived, std::function<QVector<QPair<QString, QString>>()> driverMetas = {},
                     std::function<QList<parser::IMessageParser *>()> sourceDrivers = {},
                     std::function<QList<parser::IMessageParser *>()> messageParsers = {},
                     std::function<QStringList()> extensionIds = {},
                     std::function<QList<registry::ItemContextSpec>(const QString &)> itemContextsFor = {},
                     std::function<const registry::ReportTemplate *(const QString &)> reportTemplate = {})
        : m_datasets(datasets), m_sources(sources), m_ingest(ingest), m_recorder(recorder), m_playback(playback),
          m_settings(settings), m_derived(derived), m_driverMetas(std::move(driverMetas)),
          m_sourceDrivers(std::move(sourceDrivers)), m_messageParsers(std::move(messageParsers)),
          m_extensionIds(std::move(extensionIds)), m_itemContextsFor(std::move(itemContextsFor)),
          m_reportTemplate(std::move(reportTemplate))
    {
    }

    ds::IDatasetAccess &dataset() override { return m_datasets; }
    ds::ISourceAccess &sources() override { return m_sources; }
    ds::IIngest &ingest() override { return m_ingest; }
    rec::IRecorder &recorder() override { return m_recorder; }
    rec::IPlayback &playback() override { return m_playback; }
    // VSCode 语义：workspace.getConfiguration(<相对键>) 默认落在 user（本仓 App）层。
    // 相对键（不带 app/·ws/·doc/ 前缀）一律按 App 作用域存读，与设置面/消费方同一位置；
    // 已带作用域前缀的完整键（如 window/state、app/theme）原样透传。
    QVariant getConfiguration(const QString &key, const QVariant &def = {}) const override
    {
        return isBareKey(key) ? m_settings.scopedValue(ctx::SettingsScope::App, key, def) : m_settings.value(key, def);
    }
    void setConfiguration(const QString &key, const QVariant &value) override
    {
        if (isBareKey(key))
            m_settings.setScopedValue(ctx::SettingsScope::App, key, value);
        else
            m_settings.setValue(key, value);
    }
    bool flushConfiguration(QString *err = nullptr) override { return m_settings.flush(err); }
    void removeConfiguration(const QString &key) override
    {
        if (isBareKey(key))
            m_settings.removeScoped(ctx::SettingsScope::App, key);
        else
            m_settings.remove(key);
    }
    QStringList configurationKeys(const QString &prefix = {}) const override
    {
        const QStringList all = m_settings.keys();
        if (prefix.isEmpty())
            return all;
        QStringList out;
        for (const QString &k : all)
            if (k.startsWith(prefix))
                out.append(k);
        return out;
    }
    QVector<QPair<QString, QString>> sourceDriverMetas() const override
    {
        return m_driverMetas ? m_driverMetas() : QVector<QPair<QString, QString>>{};
    }
    QList<parser::IMessageParser *> sourceDrivers() const override
    {
        return m_sourceDrivers ? m_sourceDrivers() : QList<parser::IMessageParser *>{};
    }
    QList<parser::IMessageParser *> messageParsers() const override
    {
        return m_messageParsers ? m_messageParsers() : QList<parser::IMessageParser *>{};
    }
    QStringList extensionIds() const override { return m_extensionIds ? m_extensionIds() : QStringList{}; }
    QList<registry::ItemContextSpec> itemContextsFor(const QString &viewId) const override
    {
        return m_itemContextsFor ? m_itemContextsFor(viewId) : QList<registry::ItemContextSpec>{};
    }
    const registry::ReportTemplate *reportTemplate(const QString &id) const override
    {
        return m_reportTemplate ? m_reportTemplate(id) : nullptr;
    }
    ctx::DerivedSeriesHub &derived() override { return m_derived; }

private:
    static bool isBareKey(const QString &key)
    {
        return !key.startsWith(QStringLiteral("app/")) && !key.startsWith(QStringLiteral("ws/")) &&
               !key.startsWith(QStringLiteral("doc/"));
    }

    ds::IDatasetAccess &m_datasets;
    ds::ISourceAccess &m_sources;
    ds::IIngest &m_ingest;
    rec::IRecorder &m_recorder;
    rec::IPlayback &m_playback;
    ctx::SettingsStore &m_settings;
    ctx::DerivedSeriesHub &m_derived;
    std::function<QVector<QPair<QString, QString>>()> m_driverMetas;
    std::function<QList<parser::IMessageParser *>()> m_sourceDrivers;
    std::function<QList<parser::IMessageParser *>()> m_messageParsers;
    std::function<QStringList()> m_extensionIds;
    std::function<QList<registry::ItemContextSpec>(const QString &)> m_itemContextsFor;
    std::function<const registry::ReportTemplate *(const QString &)> m_reportTemplate;
};

// ---- IScriptCapabilities ----
// §1.2.1：把 InteractionHub 的脚本能力面抽成接口，纯转发到 hub / AppContext。
// 不新增逻辑；transforms() 从 AppContext 取（InteractionHub 不持有 TransformHub）。
class ScriptCapabilitiesAdapter : public ui::IScriptCapabilities
{
public:
    ScriptCapabilitiesAdapter(ctx::InteractionHub &hub, ctx::AppContext &appCtx, intent::IIntentExecutor &executor,
                              intent::JobRecorder *recorder, std::function<QStringList()> opsProvider = {})
        : m_hub(hub), m_appCtx(appCtx), m_executor(executor), m_recorder(recorder),
          m_opsProvider(std::move(opsProvider))
    {
    }

    void registerTransformEvaluator(TransformEvalFn fn) override { m_hub.registerTransformEvaluator(std::move(fn)); }
    bool unregisterTransformEvaluator() override { return m_hub.unregisterTransformEvaluator(); }
    bool hasTransformEvaluator() const override { return m_hub.hasTransformEvaluator(); }
    bool evalTransform(const QJsonObject &req, uint32_t cap, const QVector<double> &t, const QVector<double> &v,
                       foundation::Result<QVector<double>> &out) const override
    {
        return m_hub.evalTransform(req, cap, t, v, out);
    }

    void registerFilterOps(const ui::FilterOps &ops) override { m_hub.registerFilterOps(ops); }
    bool hasFilterOps() const override { return m_hub.hasFilterOps(); }
    const ui::FilterOps &filterOps() const override { return m_hub.filterOps(); }

    void registerMarkerOps(const ui::MarkerOps &ops) override { m_hub.registerMarkerOps(ops); }
    bool hasMarkerOps() const override { return m_hub.hasMarkerOps(); }
    const ui::MarkerOps &markerOps() const override { return m_hub.markerOps(); }

    void registerTransformScriptOps(const ui::TransformScriptOps &ops) override
    {
        m_hub.registerTransformScriptOps(ops);
    }
    bool hasTransformScriptOps() const override { return m_hub.hasTransformScriptOps(); }
    const ui::TransformScriptOps &transformScriptOps() const override { return m_hub.transformScriptOps(); }

    void registerOpCatalogue(OpCatalogueFn fn) override
    {
        // 宿主 registeredOps 是执行器侧的实时 op 清单；模块经本接口注册，
        // adapter 用宿主提供的 provider（若注入）覆盖，保证与实际执行池一致。
        m_hub.registerOpCatalogue(m_opsProvider ? m_opsProvider : std::move(fn));
    }
    QStringList opCatalogue() const override { return m_hub.opCatalogue(); }
    ui::TransformHub &transforms() override { return m_appCtx.interactions().transforms(); }

    void registerViewAction(const QString &id, ViewActionHandler handler) override
    {
        m_hub.registerViewAction(id, std::move(handler));
    }
    bool unregisterViewAction(const QString &id) override { return m_hub.unregisterViewAction(id); }
    int unregisterViewActionsWithPrefix(const QString &prefix) override
    {
        return m_hub.unregisterViewActionsWithPrefix(prefix);
    }
    bool dispatchViewAction(const QString &id, const QVariantMap &params,
                            foundation::Result<QVariant> &out) const override
    {
        return m_hub.dispatchViewAction(id, params, out);
    }
    void appendMessage(const QString &level, const QString &source, const QString &text,
                       const QString &locator = QString()) override
    {
        m_appCtx.appendMessage(level, source, text, locator);
    }
    intent::IIntentExecutor &executor() override { return m_executor; }
    intent::JobRecorder *recorder() override { return m_recorder; }
    ds::DatasetRegistry &dataHub() override
    {
        return *static_cast<ds::DatasetRegistry *>(m_appCtx.registryTree().find(registry::RegistryKind::Dataset));
    }
    ds::SourceRegistry &sourcesHub() override
    {
        return *static_cast<ds::SourceRegistry *>(m_appCtx.registryTree().find(registry::RegistryKind::Source));
    }
    ctx::InteractionHub &interactionsHub() override { return m_hub; }

private:
    ctx::InteractionHub &m_hub;
    ctx::AppContext &m_appCtx;
    intent::IIntentExecutor &m_executor;
    intent::JobRecorder *m_recorder;
    std::function<QStringList()> m_opsProvider;
};

// ---- IPanelsService（A8b-M2 裁定 52441633 §三）：壳读回包面板声明/标题动作。
// 纯接口第一基类（无 QObject），registerSingleton/getService 的 static_cast 恒安全。
class PanelsServiceAdapter : public wb::IPanelsService
{
public:
    explicit PanelsServiceAdapter(ctx::AppContext &appCtx) : m_appCtx(appCtx) {}

    QList<registry::ViewTitleActionSpec> titleActions(const QString &viewId) const override
    {
        return (*static_cast<nextpilot::plotscope::registry::ExtensionRegistry *>(
                    m_appCtx.registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension)))
            .titleActionsFor(viewId);
    }

private:
    ctx::AppContext &m_appCtx;
};

// ---- IRibbonService：壳读回 Ribbon 页/组贡献（contributes.ribbonPages/ribbonGroups）。
// 数据源只从 ExtensionRegistry contributes 表只读；不反向写任何注册表。纯接口第一基类。
class RibbonServiceAdapter : public wb::IRibbonService
{
public:
    RibbonServiceAdapter(ctx::AppContext &appCtx, registry::ViewRegistry &views) : m_appCtx(appCtx), m_views(&views) {}

    QList<registry::UiAction> dynamicActionsIn(const QString &slotId) const override
    {
        // 动态提供器（IActionProvider）登记在 ViewRegistry（声明面），读回按 slotId 取。
        QList<registry::UiAction> out;
        if (m_views)
            for (const auto &entry : m_views->actionProvidersFor(slotId))
                if (entry.provider)
                    out.append(entry.provider->actionsFor(slotId));
        return out;
    }

    QList<registry::RibbonPageDecl> ribbonPages() const override
    {
        QList<registry::RibbonPageDecl> out = registryRef().ribbonPages();
        std::sort(out.begin(), out.end(), [](const registry::RibbonPageDecl &a, const registry::RibbonPageDecl &b) {
            return a.order < b.order;
        });
        return out;
    }

    QList<registry::RibbonGroupDecl> ribbonGroupsOf(const QString &pageId) const override
    {
        QList<registry::RibbonGroupDecl> out = registryRef().ribbonGroupsOf(pageId);
        std::sort(out.begin(), out.end(), [](const registry::RibbonGroupDecl &a, const registry::RibbonGroupDecl &b) {
            return a.order < b.order;
        });
        return out;
    }

private:
    registry::ExtensionRegistry &registryRef() const
    {
        return *static_cast<registry::ExtensionRegistry *>(
            m_appCtx.registryTree().find(registry::RegistryKind::Extension));
    }

    ctx::AppContext &m_appCtx;
    registry::ViewRegistry *m_views = nullptr;
};

// ---- IFormatHints（同裁定）：壳弹"按格式打开"文件对话框的显示名/过滤串。
class FormatHintsAdapter : public wb::IFormatHints
{
public:
    explicit FormatHintsAdapter(ctx::AppContext &appCtx) : m_appCtx(appCtx) {}

    QString fileFilter(const QString &formatId) const override
    {
        auto *driver = (*static_cast<nextpilot::plotscope::registry::ExtensionRegistry *>(
                            m_appCtx.registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension)))
                           .driverForFormat(formatId);
        if (!driver)
            return QString();
        const QStringList suf = driver->suffixes();
        if (suf.isEmpty())
            return QString();
        QStringList patterns;
        for (const QString &s : suf)
            patterns << QStringLiteral("*.") + s;
        return driver->displayName() + QStringLiteral(" (") + patterns.join(QLatin1Char(' '))
               + QLatin1Char(')');
    }
    QString displayName(const QString &formatId) const override
    {
        auto *driver = (*static_cast<nextpilot::plotscope::registry::ExtensionRegistry *>(
                            m_appCtx.registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension)))
                           .driverForFormat(formatId);
        return driver ? driver->displayName() : QString();
    }
    QStringList formatIds() const override
    {
        QStringList ids;
        for (const auto *driver :
             (*static_cast<nextpilot::plotscope::registry::ExtensionRegistry *>(
                  m_appCtx.registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension)))
                 .drivers())
        {
            if (driver)
                ids << driver->id();
        }
        return ids;
    }

private:
    ctx::AppContext &m_appCtx;
};

// ---- IThemeService（同裁定）：扩展 token 全集 = 包 token + 模块 token（兜底），
// 按 id 去重（先到者优先）、按 id 升序——语义与壳原合并逻辑一致。
class ThemeServiceAdapter : public wb::IThemeService
{
public:
    explicit ThemeServiceAdapter(ctx::AppContext &appCtx) : m_appCtx(appCtx) {}

    QList<registry::ThemeTokenSpec> tokens() const override
    {
        QList<registry::ThemeTokenSpec> out =
            (*static_cast<nextpilot::plotscope::registry::ExtensionRegistry *>(
                 m_appCtx.registryTree().find(nextpilot::plotscope::registry::RegistryKind::Extension)))
                .themeTokensAll();
        std::stable_sort(
            out.begin(), out.end(),
            [](const registry::ThemeTokenSpec &a, const registry::ThemeTokenSpec &b) { return a.id < b.id; });
        return out;
    }

private:
    ctx::AppContext &m_appCtx;
};

// ---- IConfigurationService ----
// 声明面（ExtensionRegistry 的 contributes.configuration）与持久化（SettingsStore，
// app 唯一出口）之间的唯一合并/复位/诊断出口；分层 SettingsScope：user(App) ←
// workspace ← document。键空间 = 声明里的键原文（无第二命名空间：settings 与
// 消费方读同一个键；旧的 "config/<键>" 位置只作一次性迁移来源）。owner unmount 后属性从
// configurations() 消失，残留值保留但不生效 + 诊断（读时推导，不删用户数据）。

// core.settings 自带配置组（§5：零 owner 也能开设置）——装配层自数据。
// id 供 openSettings(section) 精确聚焦；title/category 是对外显示名（分组靠标题，
// id 无 VSCode 对位）。原设置对话框承载的设置项在此补齐，删壳不丢内容：
// 主题/缓存是命令（theme.set / data.clearCache），不进配置，仍走命令面板。
inline QList<registry::ConfigurationSpec> coreBuiltinConfigurations()
{
    QList<registry::ConfigurationSpec> specs;

    // 外观：theme（相对键，落盘为 app/theme——正是 ThemeManager 读的完整键）。
    // 键名不带 scope 前缀：作用域是声明的 scope 属性，不是键名的一部分。
    registry::ConfigurationSpec appearance;
    appearance.id = QStringLiteral("core.appearance");
    appearance.title = QStringLiteral("外观");
    appearance.iconId = QStringLiteral("paint");
    appearance.order = 0;
    registry::ConfigurationProperty theme;
    theme.key = QStringLiteral("theme");
    theme.type = QStringLiteral("string");
    theme.defaultValue = QStringLiteral("light");
    theme.enumValues = {QStringLiteral("light"), QStringLiteral("dark")};
    theme.enumDescriptions = {QStringLiteral("浅色"), QStringLiteral("深色")};
    theme.description = QStringLiteral("界面主题（浅色/深色）");
    theme.category = appearance.title;
    theme.scope = QStringLiteral("window");
    theme.order = 1;
    appearance.properties.append(theme);
    specs.append(appearance);

    registry::ConfigurationSpec general;
    general.id = QStringLiteral("core.general");
    general.title = QStringLiteral("通用");
    general.iconId = QStringLiteral("gear");
    general.order = 1;
    registry::ConfigurationProperty editorMode;
    editorMode.key = QStringLiteral("workbench.settings.editor");
    editorMode.type = QStringLiteral("string");
    editorMode.defaultValue = QStringLiteral("ui");
    editorMode.enumValues = {QStringLiteral("ui"), QStringLiteral("json")};
    editorMode.enumDescriptions = {QStringLiteral("图形界面"), QStringLiteral("JSON 文本")};
    editorMode.description = QStringLiteral("设置编辑器的呈现模式");
    editorMode.category = general.title;
    editorMode.scope = QStringLiteral("application");
    editorMode.order = 1;
    general.properties.append(editorMode);
    specs.append(general);

    // 时间轴：plot.time.format（原设置对话框「时间轴」页迁来）。
    registry::ConfigurationSpec timeline;
    timeline.id = QStringLiteral("core.timeline");
    timeline.title = QStringLiteral("时间轴");
    timeline.order = 2;
    registry::ConfigurationProperty timeFormat;
    timeFormat.key = QStringLiteral("plot.time.format");
    timeFormat.type = QStringLiteral("string");
    timeFormat.defaultValue = QStringLiteral("relative");
    timeFormat.enumValues = {QStringLiteral("relative"), QStringLiteral("hms"), QStringLiteral("utc")};
    timeFormat.enumDescriptions = {QStringLiteral("相对秒（12.345）"), QStringLiteral("时分秒（0:12:20）"),
                                   QStringLiteral("UTC（无 epoch 时同 hms）")};
    timeFormat.description = QStringLiteral("X 轴刻度文本格式（只改文本，不改刻度位置）");
    timeFormat.category = timeline.title;
    timeFormat.scope = QStringLiteral("window");
    timeFormat.order = 1;
    timeline.properties.append(timeFormat);
    specs.append(timeline);

    // 数据：derive.maxPoints / startup.recovery（原「数据」页迁来；
    // 解析缓存是命令 data.clearCache / data.cache.stats，不进配置）。
    registry::ConfigurationSpec data;
    data.id = QStringLiteral("core.data");
    data.title = QStringLiteral("数据");
    data.order = 3;
    registry::ConfigurationProperty deriveMax;
    deriveMax.key = QStringLiteral("derive.maxPoints");
    deriveMax.type = QStringLiteral("number");
    deriveMax.defaultValue = 0;
    deriveMax.minimum = 0.0;
    deriveMax.hasMinimum = true;
    deriveMax.maximum = 100000000.0;
    deriveMax.hasMaximum = true;
    deriveMax.description = QStringLiteral("派生通道重算上限（0=不限，n>0 限制点数）");
    deriveMax.category = data.title;
    deriveMax.scope = QStringLiteral("window");
    deriveMax.order = 1;
    data.properties.append(deriveMax);
    registry::ConfigurationProperty startupRecovery;
    startupRecovery.key = QStringLiteral("startup.recovery");
    startupRecovery.type = QStringLiteral("string");
    startupRecovery.defaultValue = QStringLiteral("layout");
    startupRecovery.enumValues = {QStringLiteral("layout"), QStringLiteral("full"), QStringLiteral("off")};
    startupRecovery.enumDescriptions = {QStringLiteral("仅布局（推荐）"), QStringLiteral("完整（含数据）"),
                                        QStringLiteral("关闭")};
    startupRecovery.description =
        QStringLiteral("上次会话恢复档（layout=只还原布局；full=连数据一起加载；off=不恢复）");
    startupRecovery.category = data.title;
    startupRecovery.scope = QStringLiteral("window");
    startupRecovery.order = 2;
    data.properties.append(startupRecovery);
    specs.append(data);

    // 导出：export.csv.maxPoints（原「数据」页迁来，scope=window 归 user+workspace）。
    registry::ConfigurationSpec exportSpec;
    exportSpec.id = QStringLiteral("core.export");
    exportSpec.title = QStringLiteral("导出");
    exportSpec.order = 4;
    registry::ConfigurationProperty exportMax;
    exportMax.key = QStringLiteral("export.csv.maxPoints");
    exportMax.type = QStringLiteral("number");
    exportMax.defaultValue = 0;
    exportMax.minimum = 0.0;
    exportMax.hasMinimum = true;
    exportMax.maximum = 100000000.0;
    exportMax.hasMaximum = true;
    exportMax.description = QStringLiteral("导出 CSV 采样上限（0=不限，n>0 均匀抽稀到 n 点且保留末点）");
    exportMax.category = exportSpec.title;
    exportMax.scope = QStringLiteral("window");
    exportMax.order = 1;
    exportSpec.properties.append(exportMax);
    specs.append(exportSpec);

    return specs;
}

class ConfigurationServiceAdapter final : public wb::IConfigurationService
{
public:
    // 写后通知钩：配置值变更由装配层转发给命令侧（如 theme（落盘 app/theme）→ theme.set，让
    // ThemeManager 经既有 themeChanged 路径生效）。配置服务自身不认识任何业务键。
    using ValueChangedHook = std::function<void(const QString &key, const QJsonValue &value)>;

    // builtinConfigurations：工作台自带配置（core.settings 的「通用」组，§5——
    // 零扩展也能开设置；core 永不 unmount，无残留语义）。
    ConfigurationServiceAdapter(ctx::SettingsStore &settings, registry::ExtensionRegistry &toolbox,
                                QList<registry::ConfigurationSpec> builtinConfigurations = {},
                                ValueChangedHook valueChanged = {})
        : m_settings(settings), m_toolbox(toolbox), m_builtin(std::move(builtinConfigurations)),
          m_valueChanged(std::move(valueChanged))
    {
        migrateLegacyNamespace();
    }

    QList<registry::ConfigurationSpec> configurations() const override
    {
        // 惰性补迁：构造期只迁当时已声明的键；扩展可能在构造后才挂载，其旧 config/<key>
        // 残留需在声明面可见时补迁。migrateLegacyNamespace 幂等（目标键已存在即跳过），
        // 放在每次读取声明面之前，覆盖 late-mount owner，不改变已迁移键。
        migrateLegacyNamespace();
        QList<registry::ConfigurationSpec> out = m_builtin;
        for (const auto &owned : m_toolbox.contributedConfigurations())
            out.append(owned.item);
        return out;
    }

    void setUserValue(const QString &key, const QJsonValue &value) override
    {
        setLayer(context::SettingsScope::App, key, value);
    }
    void setWorkspaceValue(const QString &key, const QJsonValue &value) override
    {
        setLayer(context::SettingsScope::Workspace, key, value);
    }
    void setDocumentValue(const QString &key, const QJsonValue &value) override
    {
        setLayer(context::SettingsScope::Document, key, value);
    }

    QJsonValue effectiveValue(const QString &key) const override { return inspect(key).effective; }

    wb::ConfigurationInspect inspect(const QString &key) const override
    {
        // 惰性补迁（同 configurations()）：让 effectiveValue/inspect 读取路径也覆盖
        // 构造后才挂载的 owner 的旧 config/<key> 残留；幂等，不重复迁移。
        migrateLegacyNamespace();
        wb::ConfigurationInspect ins;
        ins.key = key;
        // 声明面：ExtensionRegistry + core 内置（core.settings「通用」组）双来源。
        auto scan = [&ins, &key](const registry::ConfigurationSpec &spec, const QString &owner) {
            for (const auto &prop : spec.properties)
                if (prop.key == key)
                {
                    ins.declared = true;
                    ins.declaredOwner = owner;
                    ins.defaultValue = prop.defaultValue;
                    ins.scope = prop.scope;
                }
        };
        for (const auto &spec : m_builtin)
            scan(spec, QStringLiteral("core.settings"));
        for (const auto &owned : m_toolbox.contributedConfigurations())
            scan(owned.item, owned.owner);
        // 持久化层：SettingsStore 三层各取一次；contains 即「该层已设置」，
        // null 是合法值（对位 VSCode null 重置语义），不再用 isNull 误判。
        auto fill = [&](wb::ConfigurationLayer &layer, context::SettingsScope scope) {
            const bool set = m_settings.contains(m_settings.scopedKey(scope, storageKey(key)));
            if (!set)
                return;
            layer.value = m_settings.scopedValue(scope, storageKey(key)).toJsonValue();
            layer.set = true;
        };
        fill(ins.user, context::SettingsScope::App);
        fill(ins.workspace, context::SettingsScope::Workspace);
        fill(ins.document, context::SettingsScope::Document);
        // 合并：document ← workspace ← user ← default；scope 决定哪些层参与
        // （对位 VSCode ConfigurationScope 的 target 语义）：
        //   application/machine → user；window/machine-overridable → user+workspace；
        //   resource/language-overridable → user+workspace+document。
        // 未声明键：残留值不生效（保留数据但不参与合并），effective 恒 Undefined。
        const unsigned mask = layerMask(ins.scope);
        if (!ins.declared)
            ins.effective = QJsonValue(QJsonValue::Undefined);
        else if ((mask & 4u) && ins.document.set)
            ins.effective = ins.document.value;
        else if ((mask & 2u) && ins.workspace.set)
            ins.effective = ins.workspace.value;
        else if ((mask & 1u) && ins.user.set)
            ins.effective = ins.user.value;
        else
            ins.effective = ins.defaultValue;
        return ins;
    }

    void reset(const QString &key) override
    {
        m_settings.removeScoped(context::SettingsScope::App, storageKey(key));
        m_settings.removeScoped(context::SettingsScope::Workspace, storageKey(key));
        m_settings.removeScoped(context::SettingsScope::Document, storageKey(key));
    }

    QList<wb::IConfigurationService::Diagnostic> diagnostics() const override
    {
        migrateLegacyNamespace(); // 惰性补迁：先迁移，再按"已声明/未声明"分类诊断，避免误报。
        QList<wb::IConfigurationService::Diagnostic> out;
        // 键空间统一后，"未声明残留"无法按前缀推导（theme、window/state 同层），
        // 故只检查两种历史形态：<scope>/config/<key> 与旧的无作用域扁平键 <key>。
        QSet<QString> declared;
        for (const auto &spec : m_builtin)
            for (const auto &prop : spec.properties)
                declared.insert(prop.key);
        for (const auto &owned : m_toolbox.contributedConfigurations())
            for (const auto &prop : owned.item.properties)
                declared.insert(prop.key);
        const auto scan = [&](context::SettingsScope scope) {
            const QString legacyPrefix = m_settings.scopedKey(scope, QStringLiteral("config/"));
            for (const QString &sk : m_settings.keysIn(scope))
            {
                if (!sk.startsWith(legacyPrefix))
                    continue;
                const QString key = sk.mid(legacyPrefix.size());
                if (key.isEmpty() || declared.contains(key))
                    continue;
                out.append({key, QStringLiteral("旧 config/ 命名空间里的值 %1 不在任何 configuration 声明中，"
                                                "保留但不生效（不删用户数据）")
                                     .arg(key)});
            }
        };
        scan(context::SettingsScope::App);
        scan(context::SettingsScope::Workspace);
        scan(context::SettingsScope::Document);
        // 旧扁平键（无作用域前缀）：已声明的键会被上面一次性迁移补位，值保留 → 提示可清理。
        for (const QString &key : declared)
            if (m_settings.contains(key))
                out.append({key, QStringLiteral("旧扁平键（无作用域前缀）里的值已迁移到 app/%1，"
                                                "保留但不生效（不删用户数据）")
                                     .arg(key)});
        out.append(m_patternViolations);
        return out;
    }

private:
    // SettingsStore 相对键 = 声明键原文（scope 前缀由 SettingsStore 拼）。
    // 单一命名空间：Settings editor 写的就是消费方读的键（VSCode settings.json 同形）。
    static QString storageKey(const QString &key) { return key; }

    // 迁移：旧位置 config/<key> 有值、原键缺失 → 拷到原键（旧值保留，回滚不丢）。
    // const：只经 m_settings 引用写外部 SettingsStore，不改本对象状态；故可由
    // configurations() const 惰性调用，覆盖构造后才挂载的 owner。幂等（目标键已存在即跳过）。
    void migrateLegacyNamespace() const
    {
        QList<QString> keys;
        for (const auto &spec : m_builtin)
            for (const auto &prop : spec.properties)
                keys.append(prop.key);
        for (const auto &owned : m_toolbox.contributedConfigurations())
            for (const auto &prop : owned.item.properties)
                keys.append(prop.key);
        const auto scopes = {context::SettingsScope::App, context::SettingsScope::Workspace,
                             context::SettingsScope::Document};
        for (const QString &key : keys)
            for (const auto scope : scopes)
            {
                const QString target = m_settings.scopedKey(scope, storageKey(key));
                if (m_settings.contains(target))
                    continue;
                // 历史形态一：旧 config/ 影子命名空间（本次废除）。
                const QString legacyScoped = m_settings.scopedKey(scope, QStringLiteral("config/") + key);
                // 历史形态二：设置页迁来之前的无作用域扁平键（旧设置对话框直接 setValue）。
                const bool hasScoped = m_settings.contains(legacyScoped);
                const bool hasBare = scope == context::SettingsScope::App && m_settings.contains(key);
                if (!hasScoped && !hasBare)
                    continue;
                const QVariant v = hasScoped ? m_settings.value(legacyScoped) : m_settings.value(key);
                m_settings.setScopedValue(scope, storageKey(key), v);
            }
    }

    // 声明 scope → 参与合并的层位掩码（bit0=user bit1=workspace bit2=document），
    // 对位 VSCode ConfigurationScope 的 target 语义：application/machine 只认 user，
    // window/machine-overridable 认 user+workspace，resource/language-overridable 认三层。
    static unsigned layerMask(const QString &scope)
    {
        if (scope == QLatin1String("application") || scope == QLatin1String("machine"))
            return 1u;
        if (scope == QLatin1String("window") || scope == QLatin1String("machine-overridable"))
            return 3u;
        return 7u; // resource / language-overridable（以及未知值的保守缺省）
    }

    // string + pattern 声明：非法值不写入该层（对位 VSCode 的校验拒绝），违例进诊断。
    bool patternAccept(const registry::ConfigurationProperty &prop, const QJsonValue &value)
    {
        if (prop.pattern.isEmpty() || prop.type != QLatin1String("string") || !value.isString())
            return true;
        if (QRegularExpression(QRegularExpression::anchoredPattern(prop.pattern)).match(value.toString()).hasMatch())
            return true;
        m_patternViolations.append(
            {prop.key, QStringLiteral("值 %1 不匹配 pattern %2，未写入").arg(value.toString(), prop.pattern)});
        return false;
    }

    // 该键的声明元数据（未声明返回空属性：pattern 为空 → 直接过）。
    registry::ConfigurationProperty propertyOf(const QString &key) const
    {
        for (const auto &spec : m_builtin)
            for (const auto &prop : spec.properties)
                if (prop.key == key)
                    return prop;
        for (const auto &owned : m_toolbox.contributedConfigurations())
            for (const auto &prop : owned.item.properties)
                if (prop.key == key)
                    return prop;
        return {};
    }

    void setLayer(context::SettingsScope scope, const QString &key, const QJsonValue &value)
    {
        if (!patternAccept(propertyOf(key), value))
            return;
        const QString sk = storageKey(key);
        if (value.isUndefined())
            m_settings.removeScoped(scope, sk);
        else
            m_settings.setScopedValue(scope, sk, value.toVariant());
        // 通知装配层做命令侧联动（如主题）；配置服务本身不解释 key 语义。
        if (m_valueChanged && scope == context::SettingsScope::App)
            m_valueChanged(key, effectiveValue(key));
    }

    ctx::SettingsStore &m_settings;               // 借用：app 唯一持久化出口
    registry::ExtensionRegistry &m_toolbox;       // 借用：contributes.configuration 声明面
    QList<registry::ConfigurationSpec> m_builtin; // core.settings 自带（永不 unmount）
    ValueChangedHook m_valueChanged;              // 写后联动（装配层注入，配置服务不解释 key）
    mutable QList<wb::IConfigurationService::Diagnostic> m_patternViolations;
};

// ---- 壳内置 text 最小编辑器 ----
// 零扩展也能打开/编辑/保存纯文本；QPlainTextEdit 承载，保存经 QFile 写回 uri。
// 注册：装配层以 owner="core.text" 声明 customEditors（viewType="text"）+ 注册 provider。
class BuiltinTextEditorProvider final : public registry::IEditorProvider
{
public:
    bool canOpen(const registry::ResourceRef &ref) const override
    {
        return ref.mime == QLatin1String("text/plain") ||
               ref.uri.endsWith(QLatin1String(".txt"), Qt::CaseInsensitive);
    }
    QWidget *createEditor(const registry::ResourceRef &ref, QWidget *parent) override;
    bool save(const registry::ResourceRef &ref) override;
    // saveAs 落盘：把源内容写到 ref 给出的新目标（headless 可验）。
    bool saveAs(const registry::ResourceRef &ref) override;

private:
    static QString contentOf(const registry::ResourceRef &ref);
};

// ---- 壳内置 Settings editor provider ----
// viewType 核过 VSCode 源码：SettingsEditor2.ID = 'workbench.editor.settings2'
// （VSCode 源码：SettingsEditor2.ID = 'workbench.editor.settings2'；
// 'workbench.editor.settings' 字符串在源码中不存在，实际 ID 带 "2"）。
// owner=core.settings 经 M3-a 的 registerEditorProvider 注册，壳不特判 id。
class BuiltinSettingsEditorProvider final : public registry::IEditorProvider
{
public:
    static QString viewType() { return QStringLiteral("workbench.editor.settings2"); }
    explicit BuiltinSettingsEditorProvider(wb::IConfigurationService &svc) : m_svc(svc) {}
    bool canOpen(const registry::ResourceRef &ref) const override;
    QWidget *createEditor(const registry::ResourceRef &ref, QWidget *parent) override;

private:
    wb::IConfigurationService &m_svc;
};

} // namespace nextpilot::plotscope::assembly

#pragma once

// VSCode `IOutputService` / `IOutputChannel`（workbench/services/output/common/output.ts）
// 的 C++ 1:1 对位。此前 PlotScope 的 OutputViewPane 直接读 LogService 单消息流，
// 无通道概念——本文件补上基准的多通道注册/激活/追加契约，并让输出面板作为消费端
// 走 IOutputService 的 active channel（对位基准 OutputViewPane.showChannel）。
//
// C++ 承载差异（合法例外，登记）：
//   - URI → QString 本地路径（output channel 无文件实体，uri 承载为 "output:<id>"）。
//   - Event<T> → foundation::Event<T>（返回 IDisposable 退订，统一事件承载）。
//   - Promise → 同步返回（showChannel/saveOutputAs 等）。
//   - ILogEntry.Range/TimestampRange → 行号整数（本仓通道是纯文本行缓冲，无编辑器 Range 值类型）。
//   - saveOutputAs → 同步写 QString 文件路径；无文件对话框（headless）。
//   - LogLevel 复用 platform/log 的 log::LogLevel（基准 LogLevel 同语义）。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/log/common/logService.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

namespace nextpilot::plotscope::workbench {

// 对位基准 output.ts:146 OutputChannelUpdateMode。
enum class OutputChannelUpdateMode
{
    Append = 1,
    Replace,
    Clear,
};

// 对位基准 output.ts:152 ILogEntry。Range → 行号（C++ 承载）。
struct ILogEntry
{
    int range = 0;        // 对位 Range：本通道为行号（0 基）
    qint64 timestamp = 0; // 对位 timestamp：epoch 毫秒
    int timestampRange = 0;
    log::LogLevel logLevel = log::LogLevel::Info;
    int logLevelRange = 0;
    std::optional<QString> category;
};

// 对位基准 output.ts:161 IOutputChannel。
class IOutputChannel
{
public:
    virtual ~IOutputChannel() = default;
    virtual QString id() const = 0;
    virtual QString label() const = 0;
    virtual QString uri() const = 0;
    virtual QList<ILogEntry> getLogEntries() const = 0;
    virtual void append(const QString &text) = 0;
    virtual void clear() = 0;
    virtual void replace(const QString &text) = 0;
    virtual void update(OutputChannelUpdateMode mode, int till = 0) = 0;
    virtual void dispose() = 0;
    virtual bool isDisposed() const = 0;
    // 内容变更订阅（基准由 OutputChannelModel 的 onDidChangeContent 驱动视图刷新）。
    virtual foundation::Event<void> onDidChangeContent() const = 0;
};

// 对位基准 output.ts:214 IOutputChannelDescriptor。
struct IOutputChannelDescriptor
{
    QString id;
    QString label;
    bool log = false;
    std::optional<QString> languageId;
    std::optional<QString> source;
    std::optional<QString> extensionId;
    bool user = false;
};

// 对位基准 output.ts:245 IOutputChannelRegistry（Registry 单例形态的 C++ 承载：
// 实例由 OutputService 持有，不另设全局 Registry）。
class IOutputChannelRegistry
{
public:
    virtual ~IOutputChannelRegistry() = default;
    virtual foundation::Event<QString> onDidRegisterChannel() const = 0;
    virtual foundation::Event<IOutputChannelDescriptor> onDidRemoveChannel() const = 0;
    virtual void registerChannel(const IOutputChannelDescriptor &descriptor) = 0;
    virtual void removeChannel(const QString &id) = 0;
    virtual QList<IOutputChannelDescriptor> getChannels() const = 0;
    virtual std::optional<IOutputChannelDescriptor> getChannel(const QString &id) const = 0;
};

// 对位基准 output.ts:56 IOutputViewFilters（级别/文本过滤面）。
class IOutputViewFilters
{
public:
    virtual ~IOutputViewFilters() = default;
    virtual foundation::Event<void> onDidChange() const = 0;
    virtual QString text() const = 0;
    virtual void setText(const QString &text) = 0;
    virtual bool accepts(log::LogLevel level) const = 0;
    virtual void setLevelEnabled(log::LogLevel level, bool enabled) = 0;
    virtual QStringList categories() const = 0;
    virtual void toggleCategory(const QString &category) = 0;
    virtual bool hasCategory(const QString &category) const = 0;
};

// 对位基准 output.ts:76 IOutputService。
class IOutputService
{
public:
    virtual ~IOutputService() = default;
    virtual IOutputViewFilters &filters() = 0;
    virtual std::optional<QString> getChannel(const QString &id) const = 0; // 通道文本（同步承载）
    virtual std::optional<IOutputChannelDescriptor> getChannelDescriptor(const QString &id) const = 0;
    virtual QList<IOutputChannelDescriptor> getChannelDescriptors() const = 0;
    virtual QString getActiveChannel() const = 0;
    virtual void showChannel(const QString &id) = 0; // Promise→同步
    virtual foundation::Event<QString> onActiveOutputChannel() const = 0;
    // 通道内容变更（对位基准 OutputChannelModel.onDidChangeContent 经服务透出给视图）。
    virtual foundation::Event<void> onDidChangeContent(const QString &id) const = 0;
    virtual IOutputChannelRegistry &registry() = 0;
    // 追加一条到指定通道（对齐基准 IOutputChannel.append，作为服务门面便于消息流桥接）。
    virtual void appendToChannel(const QString &id, const QString &text, log::LogLevel level) = 0;
    // 清空指定通道（对齐基准 IOutputChannel.clear）。
    virtual void clearChannel(const QString &id) = 0;
};

// ---------- 实现（C++ 承载，对位基准 OutputChannelRegistry / OutputService / OutputViewFilters）----------

// 对位基准 OutputChannelRegistry：descriptor 注册表 + 变更事件。
class OutputChannelRegistry final : public IOutputChannelRegistry
{
public:
    foundation::Event<QString> onDidRegisterChannel() const override { return m_onRegister.event(); }
    foundation::Event<IOutputChannelDescriptor> onDidRemoveChannel() const override { return m_onRemove.event(); }

    void registerChannel(const IOutputChannelDescriptor &descriptor) override
    {
        if (!getChannel(descriptor.id))
        {
            m_channels.append(descriptor);
            m_onRegister.fire(descriptor.id);
        }
    }
    void removeChannel(const QString &id) override
    {
        for (int i = 0; i < m_channels.size(); ++i)
        {
            if (m_channels.at(i).id == id)
            {
                const IOutputChannelDescriptor removed = m_channels.takeAt(i);
                m_onRemove.fire(removed);
                return;
            }
        }
    }
    QList<IOutputChannelDescriptor> getChannels() const override { return m_channels; }
    std::optional<IOutputChannelDescriptor> getChannel(const QString &id) const override
    {
        for (const IOutputChannelDescriptor &d : m_channels)
            if (d.id == id)
                return d;
        return std::nullopt;
    }

private:
    mutable foundation::Emitter<QString> m_onRegister;
    mutable foundation::Emitter<IOutputChannelDescriptor> m_onRemove;
    QList<IOutputChannelDescriptor> m_channels;
};

// 对位基准 IOutputViewFilters：文本 + 级别开关 + category 集合。
class OutputViewFilters final : public IOutputViewFilters
{
public:
    foundation::Event<void> onDidChange() const override { return m_onChange.event(); }
    QString text() const override { return m_text; }
    void setText(const QString &text) override
    {
        if (m_text == text)
            return;
        m_text = text;
        m_onChange.fire();
    }
    bool accepts(log::LogLevel level) const override
    {
        if (level == log::LogLevel::Off)
            return false;
        const int idx = static_cast<int>(level) - 1; // Trace..Error → 0..4
        if (idx < 0 || idx >= static_cast<int>(m_levelEnabled.size()))
            return false;
        return m_levelEnabled.at(idx);
    }
    void setLevelEnabled(log::LogLevel level, bool enabled) override
    {
        if (level == log::LogLevel::Off)
            return;
        const int idx = static_cast<int>(level) - 1;
        if (idx < 0 || idx >= static_cast<int>(m_levelEnabled.size()))
            return;
        if (m_levelEnabled.at(idx) == enabled)
            return;
        m_levelEnabled[idx] = enabled;
        m_onChange.fire();
    }
    QStringList categories() const override { return m_categories; }
    void toggleCategory(const QString &category) override
    {
        if (m_categories.contains(category))
            m_categories.removeAll(category);
        else
            m_categories.append(category);
        m_onChange.fire();
    }
    bool hasCategory(const QString &category) const override { return m_categories.contains(category); }

private:
    mutable foundation::Emitter<void> m_onChange;
    QString m_text;
    QList<bool> m_levelEnabled = {true, true, true, true, true}; // Trace/Debug/Info/Warning/Error
    QStringList m_categories;
};

// OutputService：通道内容缓冲（QStringList 行）+ 激活通道管理。
// 对位基准 OutputService: 通道内容由 OutputChannelModel 承载，服务负责注册表与 active。
class OutputService final : public IOutputService
{
public:
    // 对位基准：active channel 初始为 undefined（不默认选中通道）。
    explicit OutputService(QString id = QString()) : m_active(std::move(id)) {}

    IOutputViewFilters &filters() override { return m_filters; }
    IOutputChannelRegistry &registry() override { return m_registry; }

    std::optional<QString> getChannel(const QString &id) const override
    {
        auto it = m_contents.constFind(id);
        if (it == m_contents.constEnd())
            return std::nullopt;
        return it.value();
    }
    std::optional<IOutputChannelDescriptor> getChannelDescriptor(const QString &id) const override
    {
        return m_registry.getChannel(id);
    }
    QList<IOutputChannelDescriptor> getChannelDescriptors() const override { return m_registry.getChannels(); }

    QString getActiveChannel() const override { return m_active; }
    void showChannel(const QString &id) override
    {
        if (m_active == id || !m_registry.getChannel(id))
            return;
        m_active = id;
        m_onActive.fire(id);
    }
    foundation::Event<QString> onActiveOutputChannel() const override { return m_onActive.event(); }

    void appendToChannel(const QString &id, const QString &text, log::LogLevel level) override
    {
        if (!m_registry.getChannel(id))
            return;
        QString &content = m_contents[id];
        const QString line = QStringLiteral("[%1] %2").arg(log::levelName(level), text);
        if (!content.isEmpty())
            content += QLatin1Char('\n');
        content += line;
        m_entries[id].append(ILogEntry{0, 0, 0, level, 0, std::nullopt});
        emitterFor(id)->fire();
    }

    void clearChannel(const QString &id) override
    {
        if (!m_contents.contains(id))
            return;
        m_contents[id].clear();
        m_entries[id].clear();
        emitterFor(id)->fire();
    }

    // 通道内容变更事件（供 OutputViewPane 订阅，对位 OutputChannelModel.onDidChangeContent）。
    foundation::Event<void> onDidChangeContent(const QString &id) const override { return emitterFor(id)->event(); }

private:
    // Emitter 不可拷贝，QHash 值类型不能是 Emitter 本体；用 shared_ptr 承载
    // （对位 std::function listener 快照同样以共享状态跨 owner 传递）。
    std::shared_ptr<foundation::Emitter<void>> emitterFor(const QString &id) const
    {
        auto it = m_onContent.constFind(id);
        if (it != m_onContent.constEnd())
            return it.value();
        auto emitter = std::make_shared<foundation::Emitter<void>>();
        m_onContent.insert(id, emitter);
        return emitter;
    }

    mutable foundation::Emitter<QString> m_onActive;
    OutputViewFilters m_filters;
    OutputChannelRegistry m_registry;
    QString m_active;
    QHash<QString, QString> m_contents;
    QHash<QString, QList<ILogEntry>> m_entries;
    mutable QHash<QString, std::shared_ptr<foundation::Emitter<void>>> m_onContent;
};

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位基准 output.ts:71 IOutputService createDecorator('outputService')）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::IOutputService>
    OutputService{"outputService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

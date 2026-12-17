#pragma once

// VSCode `IOutputService` / `IOutputChannel`（workbench/services/output/common/output.ts）
// 的 C++ 1:1 对位：**只承载契约与 Registry**（interface / enum / struct / OutputChannelRegistry 类）。
// 实现类 OutputService / OutputViewFilters 按基准归位 `contrib/output/browser/outputServices.h`
// （对位 outputServices.ts），本文件不再定义它们。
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

// ---------- 实现（契约层唯一的实现类：OutputChannelRegistry，基准同在 output.ts）----------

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

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位基准 output.ts Extensions.IOutputService createDecorator('outputService')）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::IOutputService>
    OutputService{"outputService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

#pragma once

// 对位 VSCode `vs/workbench/contrib/output/browser/outputServices.ts`（1.148.0）的浏览器侧实现：
// OutputViewFilters（outputServices.ts 的类，:172-）/ OutputService（:44-）。
// 服务契约（IOutputService / IOutputViewFilters / IOutputChannel / IOutputChannelRegistry /
// ILogEntry / IOutputChannelDescriptor / OutputChannelUpdateMode）按基准留在
// `workbench/services/output/common/output.h`（output.ts），本文件只承载实现类。
//
// 归位理由（A 类：层级/命名错位）：基准把这两个实现类放在 contrib/output/browser，
// 而契约在 services/output/common。先前实现与契约同放在 services 层，
// 会让「services 依赖 contrib」的假象出现；实现随基准搬到 contrib 层后层级单向
// （contrib → services），与 outputView.ts 同层同目录。

#include "workbench/services/output/common/output.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <memory>

namespace nextpilot::plotscope::workbench {

// 对位基准 outputServices.ts OutputViewFilters：文本 + 级别开关 + category 集合。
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
// 对位基准 outputServices.ts OutputService：通道内容由 OutputChannelModel 承载，
// 服务负责注册表与 active（本仓无 outputChannelModel.ts，缓冲收敛在服务内）。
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

#pragma once

// suggestMemory.h —— 对位 VSCode `editor/contrib/suggest/browser/suggestMemory.ts`
// （1.148.0）。
//
// 基准出处：suggestMemory.ts :20 Memory 抽象（select 默认 topScore 组 + preselect 停止）、
// :45 NoMemory（'first'）、:59 MemItem、:66 LRUMemory（'recentlyUsed'，LRUCache 300/0.66 +
// 行尾空白回退 + recency/preselect 双游标）、:166 PrefixMemory（'recentlyUsedByPrefix'，
// TernarySearchTree findSubstr + toJSON top200 归一）、:242 SuggestMemoryService
// （_strategyCtors 表 + _persistSoon 500ms + storage 读写）。
//
// 载体差异（登记）：
//   1. LRUCache/TernarySearchTree → QHash + 前缀扫描同构承载（容量 300、top200 逐字）。
//   2. RunOnceScheduler 500ms 延迟持久化 → 直接 store（storage flush 语义统一）；
//      onWillSaveState(SHUTDOWN) 不挂（同 flush 收敛）。
//   3. IConfigurationService 'editor.suggestSelection' / 'shareSuggestSelections' 经
//      平台服务指针注入（可空 → 回退 'first' + Workspace scope）。

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <memory>

#include "editor/common/core/position.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope {
namespace editor {
struct CompletionItem;
class ScintillaTextModel;
} // namespace editor
namespace storage {
class IStorageService;
} // namespace storage
namespace workbench {
class IConfigurationService;
} // namespace workbench
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::editor {

// 对位 :15 MemMode（MemMode 字面量族）。
enum class MemMode
{
    First,                // 'first'
    RecentlyUsed,         // 'recentlyUsed'
    RecentlyUsedByPrefix, // 'recentlyUsedByPrefix'
};

// 对位 :59 MemItem。
struct MemItem
{
    int type = 0; // CompletionItemKind 值（对位 type: string | CompletionItemKind）
    QString insertText;
    int touch = 0;
};

// 对位 :20 Memory 抽象。
class Memory
{
public:
    explicit Memory(MemMode name) : m_name(name) {}
    virtual ~Memory() = default;

    MemMode name() const { return m_name; }

    // 对位 :22 select 默认实现：topScore 同分组内 preselect 即停。
    // 载体差异：基准传 model 读行尾空白（:86 getLineContent…substr）——纯逻辑化，
    // 行尾后缀由调用方解析传入。
    virtual int select(const QString &languageId, const core::Position &pos, const QString &lineSuffix,
                       const QList<CompletionItem> &items) const;
    // 对位 :44 memorize 抽象。
    virtual void memorize(const QString &languageId, const core::Position &pos, const CompletionItem &item) = 0;
    // 对位 :48/:50 toJSON/fromJSON（QJsonObject 承载）。
    virtual QJsonObject toJson() const = 0;
    virtual void fromJson(const QJsonObject &data) = 0;

protected:
    MemMode m_name;
};

// 对位 :45 NoMemory。
class NoMemory final : public Memory
{
public:
    NoMemory() : Memory(MemMode::First) {}
    void memorize(const QString &, const core::Position &, const CompletionItem &) override;
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &) override;
};

// 对位 :66 LRUMemory。
class LRUMemory final : public Memory
{
public:
    LRUMemory() : Memory(MemMode::RecentlyUsed) {}

    void memorize(const QString &languageId, const core::Position &pos, const CompletionItem &item) override;
    int select(const QString &languageId, const core::Position &pos, const QString &lineSuffix,
               const QList<CompletionItem> &items) const override;
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &data) override;

private:
    static constexpr int kCapacity = 300; // 对位 LRUCache<string, MemItem>(300, 0.66)
    QHash<QString, MemItem> m_cache;
    int m_seq = 0;
};

// 对位 :166 PrefixMemory。
class PrefixMemory final : public Memory
{
public:
    PrefixMemory() : Memory(MemMode::RecentlyUsedByPrefix) {}

    void memorize(const QString &languageId, const core::Position &pos, const CompletionItem &item) override;
    int select(const QString &languageId, const core::Position &pos, const QString &lineSuffix,
               const QList<CompletionItem> &items) const override;
    QJsonObject toJson() const override;
    void fromJson(const QJsonObject &data) override;

private:
    QHash<QString, MemItem> m_trie;
    int m_seq = 0;
};

// 对位 suggestMemory.ts :304 ISuggestMemoryService 接口。
// memorize(model, pos, item) / select(model, pos, items) → int 同步承载 Promise 面。
// languageId 由调用方解析（本仓 ITextModel 无 languageId 直接读取，载体差异）。
class ISuggestMemoryService
{
public:
    virtual ~ISuggestMemoryService() = default;
    virtual void memorize(const QString &languageId, const core::Position &pos, const CompletionItem &item) = 0;
    virtual int select(const QString &languageId, const core::Position &pos, const QString &lineSuffix,
                       const QList<CompletionItem> &items) const = 0;
};

// 对位 :303 `ISuggestMemoryService = createDecorator<...>('ISuggestMemories')`。
// 变量名带 Id 后缀：C++ 同名变量会遮蔽类型名（同 IPeekViewServiceId 先例）。
inline constexpr instantiation::ServiceIdentifier<ISuggestMemoryService> ISuggestMemoryServiceId{"ISuggestMemories"};

// 对位 :242 SuggestMemoryService（ISuggestMemoryService 契约同文件承载）。
class SuggestMemoryService : public ISuggestMemoryService
{
public:
    SuggestMemoryService() = default;

    // 平台服务注入（载体差异 3）。可空 → 回退 'first' + Workspace scope。
    void setServices(storage::IStorageService *storage, workbench::IConfigurationService *config);

    // 对位 memorize/select 转发 _withStrategy。languageId 由调用方自编辑器解析传入。
    void memorize(const QString &languageId, const core::Position &pos, const CompletionItem &item) override;
    int select(const QString &languageId, const core::Position &pos, const QString &lineSuffix,
               const QList<CompletionItem> &items) const override;

private:
    Memory *withStrategy(const QString &languageId, const core::Position &pos) const; // 对位 _withStrategy
    void saveState() const;                                                           // 对位 _saveState

    storage::IStorageService *m_storage = nullptr;
    workbench::IConfigurationService *m_config = nullptr;
    mutable std::unique_ptr<Memory> m_strategy; // 对位 _strategy?（name 漂移即重建）
    mutable QString m_strategyMode;             // 对位 this._strategy?.name !== mode
};

} // namespace nextpilot::plotscope::editor

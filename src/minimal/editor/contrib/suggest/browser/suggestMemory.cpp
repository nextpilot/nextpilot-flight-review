#include "editor/contrib/suggest/browser/suggestMemory.h"

#include "editor/common/languages/languageProviders.h"
#include "platform/configuration/common/configuration.h"
#include "platform/storage/common/storage.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <climits>

namespace nextpilot::plotscope::editor {

using workbench::IConfigurationService;
using storage::IStorageService;
using storage::StorageScope;

namespace {

// 对位 _storagePrefix（:268 'suggest/memories'）。
constexpr const char *kStoragePrefix = "suggest/memories";

QString modeName(MemMode mode)
{
    switch (mode)
    {
    case MemMode::First:
        return QStringLiteral("first");
    case MemMode::RecentlyUsed:
        return QStringLiteral("recentlyUsed");
    case MemMode::RecentlyUsedByPrefix:
        return QStringLiteral("recentlyUsedByPrefix");
    }
    return QStringLiteral("first");
}

} // namespace

// ---- Memory ----

int Memory::select(const QString &languageId, const core::Position &pos,
                   const QString &lineSuffix, const QList<CompletionItem> &items) const
{
    Q_UNUSED(languageId);
    Q_UNUSED(pos);
    Q_UNUSED(lineSuffix);
    // 对位 :22-42：items 空 → 0；沿 topScore 分组走，遇 preselect 即停。
    if (items.isEmpty())
        return 0;
    const int topScore = items.first().score;
    for (int i = 0; i < items.size(); ++i)
    {
        if (items[i].score != topScore)
            break; // 离开 top 分组即停（对位 :30）
        if (items[i].preselect)
            return i; // auto-select-item 即停（对位 :35）
    }
    return 0;
}

// ---- NoMemory ----

void NoMemory::memorize(const QString &, const core::Position &, const CompletionItem &)
{
    // 对位 :52 no-op。
}

QJsonObject NoMemory::toJson() const
{
    return QJsonObject(); // 对位 :54 返回 undefined → 空对象承载
}

void NoMemory::fromJson(const QJsonObject &)
{
    // 对位 :58 no-op。
}

// ---- LRUMemory ----

void LRUMemory::memorize(const QString &languageId, const core::Position &pos,
                         const CompletionItem &item)
{
    Q_UNUSED(pos);
    // 对位 :74-81：key = `${languageId}/${textLabel}`；容量超出 → 淘汰最旧（LRU 语义）。
    const QString key = languageId + QLatin1Char('/') + item.label;
    m_cache.insert(key, MemItem{static_cast<int>(item.kind), item.insertText, m_seq++});
    while (m_cache.size() > kCapacity)
    {
        // 淘汰 touch 最小项。
        QString oldest;
        int oldestTouch = INT_MAX;
        for (auto it = m_cache.constBegin(); it != m_cache.constEnd(); ++it)
        {
            if (it.value().touch < oldestTouch)
            {
                oldestTouch = it.value().touch;
                oldest = it.key();
            }
        }
        m_cache.remove(oldest);
    }
}

int LRUMemory::select(const QString &languageId, const core::Position &pos,
                      const QString &lineSuffix, const QList<CompletionItem> &items) const
{
    if (items.isEmpty())
        return 0;
    // 对位 :87-89：行尾后缀以空白结束 → 回退默认 select。
    if (lineSuffix.endsWith(QLatin1Char(' ')) || lineSuffix.endsWith(QLatin1Char('\t')))
        return Memory::select(languageId, pos, lineSuffix, items);

    const int topScore = items.first().score;
    int indexPreselect = -1;
    int indexRecency = -1;
    int seq = -1;
    for (int i = 0; i < items.size(); ++i)
    {
        if (items[i].score != topScore)
            break; // 只考虑 top 项（对位 :104）
        const QString key = languageId + QLatin1Char('/') + items[i].label;
        const auto it = m_cache.constFind(key);
        if (it != m_cache.constEnd() && it.value().touch > seq
            && it.value().type == static_cast<int>(items[i].kind)
            && it.value().insertText == items[i].insertText)
        {
            seq = it.value().touch;
            indexRecency = i;
        }
        if (items[i].preselect && indexPreselect == -1)
            indexPreselect = i; // auto-select-item 记录（对位 :117）
    }
    // 对位 :120-131：recency 优先 → preselect → 0。
    if (indexRecency != -1)
        return indexRecency;
    if (indexPreselect != -1)
        return indexPreselect;
    return 0;
}

QJsonObject LRUMemory::toJson() const
{
    // 对位 :134-137：entries [key, MemItem] 数组承载。
    QJsonArray entries;
    for (auto it = m_cache.constBegin(); it != m_cache.constEnd(); ++it)
    {
        QJsonObject entry;
        entry.insert(QStringLiteral("key"), it.key());
        entry.insert(QStringLiteral("type"), it.value().type);
        entry.insert(QStringLiteral("insertText"), it.value().insertText);
        entry.insert(QStringLiteral("touch"), it.value().touch);
        entries.append(entry);
    }
    QJsonObject root;
    root.insert(QStringLiteral("entries"), entries);
    return root;
}

void LRUMemory::fromJson(const QJsonObject &data)
{
    // 对位 :139-152：清空 + 重建 + seq 归位（基准以 cache.size 承载）。
    m_cache.clear();
    const QJsonArray entries = data.value(QStringLiteral("entries")).toArray();
    for (const QJsonValue &v : entries)
    {
        const QJsonObject entry = v.toObject();
        MemItem item;
        item.type = entry.value(QStringLiteral("type")).toInt();
        item.insertText = entry.value(QStringLiteral("insertText")).toString();
        item.touch = entry.value(QStringLiteral("touch")).toInt();
        m_cache.insert(entry.value(QStringLiteral("key")).toString(), item);
    }
    m_seq = m_cache.size();
}

// ---- PrefixMemory ----

void PrefixMemory::memorize(const QString &languageId, const core::Position &pos,
                            const CompletionItem &item)
{
    Q_UNUSED(pos);
    // 对位 :175-184：key = `${languageId}/${wordUntilPosition.word}`——词面由调用方
    // 解析（纯逻辑化，载体差异）；本承载以 label 兜底 key。
    const QString key = languageId + QLatin1Char('/') + item.label;
    m_trie.insert(key, MemItem{static_cast<int>(item.kind), item.insertText, m_seq++});
}

int PrefixMemory::select(const QString &languageId, const core::Position &pos,
                         const QString &lineSuffix, const QList<CompletionItem> &items) const
{
    Q_UNUSED(pos);
    // 对位 :187-215：word 前缀键命中（findSubstr 子前缀回退）→ 同 kind+insertText 命中即选。
    const QString key = languageId + QLatin1Char('/') + lineSuffix.trimmed();
    MemItem item;
    bool found = false;
    // 精确命中，否则子前缀回退（对位 :194-196 findSubstr：最长的已存前缀键）。
    if (auto it = m_trie.constFind(key); it != m_trie.constEnd())
    {
        item = it.value();
        found = true;
    }
    else
    {
        int bestLen = 0;
        for (auto it = m_trie.constBegin(); it != m_trie.constEnd(); ++it)
        {
            if (key.startsWith(it.key()) && it.key().size() > bestLen)
            {
                bestLen = it.key().size();
                item = it.value();
                found = true;
            }
        }
    }
    if (found)
    {
        for (int i = 0; i < items.size(); ++i)
        {
            if (static_cast<int>(items[i].kind) == item.type && items[i].insertText == item.insertText)
                return i;
        }
    }
    return Memory::select(languageId, pos, lineSuffix, items); // 对位 :211 回退
}

QJsonObject PrefixMemory::toJson() const
{
    // 对位 :213-232：按 touch 降序取 top200 并归一 touch。
    QList<QPair<QString, MemItem>> entries;
    for (auto it = m_trie.constBegin(); it != m_trie.constEnd(); ++it)
        entries.append({it.key(), it.value()});
    std::sort(entries.begin(), entries.end(),
              [](const QPair<QString, MemItem> &a, const QPair<QString, MemItem> &b) {
                  return a.second.touch > b.second.touch;
              });
    QJsonArray arr;
    const int n = qMin(entries.size(), 200); // 对位 top 200
    for (int i = 0; i < n; ++i)
    {
        QJsonObject entry;
        entry.insert(QStringLiteral("key"), entries[i].first);
        entry.insert(QStringLiteral("type"), entries[i].second.type);
        entry.insert(QStringLiteral("insertText"), entries[i].second.insertText);
        entry.insert(QStringLiteral("touch"), i); // 归一
        arr.append(entry);
    }
    QJsonObject root;
    root.insert(QStringLiteral("entries"), arr);
    return root;
}

void PrefixMemory::fromJson(const QJsonObject &data)
{
    // 对位 :240-251：清空 + seq = 首条 touch + 1 + 重建。
    m_trie.clear();
    const QJsonArray entries = data.value(QStringLiteral("entries")).toArray();
    if (!entries.isEmpty())
    {
        m_seq = entries.first().toObject().value(QStringLiteral("touch")).toInt() + 1;
        for (const QJsonValue &v : entries)
        {
            const QJsonObject entry = v.toObject();
            MemItem item;
            item.type = entry.value(QStringLiteral("type")).toInt();
            item.insertText = entry.value(QStringLiteral("insertText")).toString();
            item.touch = entry.value(QStringLiteral("touch")).toInt();
            m_trie.insert(entry.value(QStringLiteral("key")).toString(), item);
        }
    }
}

// ---- SuggestMemoryService ----

void SuggestMemoryService::setServices(IStorageService *storage, IConfigurationService *config)
{
    m_storage = storage;
    m_config = config;
}

void SuggestMemoryService::memorize(const QString &languageId, const core::Position &pos,
                                    const CompletionItem &item)
{
    Memory *strategy = withStrategy(languageId, pos);
    if (!strategy)
        return;
    strategy->memorize(languageId, pos, item);
    // 对位 _persistSoon.schedule()：载体差异 2——直接落 store（flush 统一）。
    saveState();
}

int SuggestMemoryService::select(const QString &languageId, const core::Position &pos,
                                 const QString &lineSuffix, const QList<CompletionItem> &items) const
{
    Memory *strategy = withStrategy(languageId, pos);
    return strategy ? strategy->select(languageId, pos, lineSuffix, items) : 0;
}

Memory *SuggestMemoryService::withStrategy(const QString &languageId, const core::Position &pos) const
{
    Q_UNUSED(languageId);
    // 对位 :289-315 _withStrategy：'editor.suggestSelection' 读配置 → 模式漂移即重建 + 迁移。
    QString mode = QStringLiteral("first");
    if (m_config)
    {
        const QJsonValue v = m_config->getValue(QStringLiteral("editor.suggestSelection"));
        if (v.isString())
            mode = v.toString();
    }
    if (m_strategyMode != mode)
    {
        saveState(); // 对位 _saveState() 迁移
        m_strategyMode = mode;
        if (mode == QStringLiteral("recentlyUsedByPrefix"))
            m_strategy = std::make_unique<PrefixMemory>();
        else if (mode == QStringLiteral("recentlyUsed"))
            m_strategy = std::make_unique<LRUMemory>();
        else
            m_strategy = std::make_unique<NoMemory>(); // 对位 _strategyCtors.get(mode) || NoMemory
        // 读回持久化（对位 :303-310 raw → fromJSON，异常吞掉语义由 QJson 天然承载）。
        if (m_storage)
        {
            const QString raw =
                m_storage->get(QStringLiteral("%1/%2").arg(QLatin1String(kStoragePrefix), mode),
                               StorageScope::Workspace);
            if (!raw.isEmpty())
            {
                const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8());
                if (doc.isObject())
                    m_strategy->fromJson(doc.object());
            }
        }
    }
    return m_strategy.get();
}

void SuggestMemoryService::saveState() const
{
    if (!m_strategy || !m_storage)
        return;
    // 对位 _saveState：shareSuggestSelections → PROFILE/WORKBACK scope（载体：Workspace 单面）。
    const QJsonDocument doc(m_strategy->toJson());
    m_storage->store(QStringLiteral("%1/%2").arg(QLatin1String(kStoragePrefix), m_strategyMode),
                     QJsonValue(QString::fromUtf8(QJsonDocument(doc.object()).toJson(QJsonDocument::Compact))), StorageScope::Workspace);
}

} // namespace nextpilot::plotscope::editor

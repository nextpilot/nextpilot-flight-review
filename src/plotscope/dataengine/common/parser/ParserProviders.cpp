#include "ParserProviders.h"

#include "dataengine/common/format/DataFormatRegistry.h"

#include <QJsonObject>
#include <QMap>

#include <algorithm>

namespace nextpilot::plotscope::parser::parserProviders {

namespace {
// 函数内 static：避免静态初始化顺序问题（解析器 TU 的静态对象可能先于本表构造）。
// [静态纪律·合法] 进程一份、无生命周期、自注册表（PS_REGISTER_PARSER/插件 dlopen）——
// 插件生命周期=进程，静态存储是自注册机制的必要实现。
struct ProviderStore
{
    QMap<QString, ParserEntry> entries;
    QMap<QString, std::shared_ptr<void>> handles;
};

ProviderStore &store()
{
    static ProviderStore s;
    return s;
}
} // namespace

bool registerParser(const PsParserInfo &info, const PsParserVtable *vtable, const QString &provider)
{
    if (!info.id || !*info.id || !vtable)
        return false;
    if (vtable->abi_version != PS_PARSER_ABI_VERSION)
        return false;
    if (!vtable->create || !vtable->destroy || !vtable->feed)
        return false; // 必需槽位缺失

    const QString id = QString::fromUtf8(info.id);
    ParserEntry entry;
    entry.info = info;
    entry.vtable = vtable;
    entry.provider = provider;
    entry.isPlugin = false;
    if (store().entries.contains(id)) // 重复 id：先到者为准
        return false;
    store().entries.insert(id, std::move(entry));
    return true;
}

bool addPlugin(const PsParserInfo &info, const PsParserVtable *vtable, std::shared_ptr<void> pluginHandle,
               const QString &provider)
{
    if (!info.id || !*info.id || !vtable)
        return false;
    if (vtable->abi_version != PS_PARSER_ABI_VERSION)
        return false;
    if (!vtable->create || !vtable->destroy || !vtable->feed)
        return false;

    const QString id = QString::fromUtf8(info.id);
    ParserEntry entry;
    entry.info = info;
    entry.vtable = vtable;
    entry.provider = provider;
    entry.isPlugin = true;
    if (store().entries.contains(id)) // 重复 id：先到者为准
        return false;
    store().entries.insert(id, std::move(entry));
    store().handles.insert(id, std::move(pluginHandle));
    return true;
}

bool unregister(const QString &id)
{
    if (store().entries.remove(id) == 0)
        return false;
    store().handles.remove(id); // 插件句柄随之释放
    return true;
}

const ParserEntry *entry(const QString &id)
{
    auto it = store().entries.constFind(id);
    return it == store().entries.constEnd() ? nullptr : &it.value();
}

const PsParserVtable *vtable(const QString &id)
{
    const ParserEntry *e = entry(id);
    return e ? e->vtable : nullptr;
}

QStringList ids() { return store().entries.keys(); }

int count() { return store().entries.count(); }

const ParserEntry *findByExtension(const QString &suffix)
{
    if (suffix.isEmpty())
        return nullptr;
    QString key = suffix.toLower();
    if (!key.startsWith(QLatin1Char('.')))
        key.prepend(QLatin1Char('.'));

    // 精确匹配优先；同后缀多解析器时取 id 序最先者（QMap 按 key 升序稳定遍历）。
    // 用 constFind 取表内地址：values() 返回副本，返回其元素地址会悬空。
    for (auto it = store().entries.constBegin(); it != store().entries.constEnd(); ++it)
    {
        const ParserEntry *e = &it.value();
        if (!e->info.extensions || !*e->info.extensions)
            continue;
        const QStringList exts = QString::fromUtf8(e->info.extensions).split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (const QString &ext : exts)
            if (ext.trimmed().toLower() == key)
                return e;
    }
    return nullptr;
}

const ParserEntry *findBySniff(const QByteArray &head)
{
    if (head.isEmpty())
        return nullptr;
    // 与 findByExtension 同源的 constBegin 遍历，避免返回副本元素地址。
    for (auto it = store().entries.constBegin(); it != store().entries.constEnd(); ++it)
    {
        const ParserEntry *e = &it.value();
        if (!e->info.can_sniff || !e->vtable->sniff)
            continue;
        // 用一个临时实例做探测：探测不应改变解析器状态。
        void *ctx = e->vtable->create();
        if (!ctx)
            continue;
        const int32_t ok = e->vtable->sniff(ctx, reinterpret_cast<const uint8_t *>(head.constData()),
                                            static_cast<uint32_t>(head.size()));
        e->vtable->destroy(ctx);
        if (ok > 0)
            return e;
    }
    return nullptr;
}

QStringList unresolvedExtensions()
{
    QStringList out;
    for (auto it = store().entries.constBegin(); it != store().entries.constEnd(); ++it)
    {
        const ParserEntry *e = &it.value();
        if (!e->info.extensions || !*e->info.extensions)
            continue;
        const QStringList exts = QString::fromUtf8(e->info.extensions).split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (const QString &ext : exts)
        {
            const QString key = ext.trimmed().toLower();
            if (!key.isEmpty() && !findByExtension(key))
                out.append(key);
        }
    }
    return out;
}

void reset()
{
    store().entries.clear();
    store().handles.clear();
}

} // namespace nextpilot::plotscope::parser::parserProviders

namespace nextpilot::plotscope::parser {

bool registerBuiltinParser(const PsParserInfo &info, const PsParserVtable *vtable)
{
    // 两件事一次做完，各归各表（对位 VSCode：内置语言在模块顶层 `ModesRegistry.registerLanguage`
    // 声明身份，provider 走各自的 registry 注册执行体）：
    //   1. 格式身份 → DataFormatRegistry（对位 LanguagesRegistry）；
    //   2. 执行体   → parserProviders（本注册点）。
    const bool registered = parserProviders::registerParser(info, vtable, QStringLiteral("builtin"));

    QJsonObject value;
    value.insert(QStringLiteral("id"), QString::fromUtf8(info.id ? info.id : ""));
    if (info.display_name && *info.display_name)
        value.insert(QStringLiteral("displayName"), QString::fromUtf8(info.display_name));
    if (info.extensions && *info.extensions)
        value.insert(QStringLiteral("extensions"), QString::fromUtf8(info.extensions));
    dataengine::DataFormatRegistry::instance().declare(QStringLiteral("builtin"), value);
    return registered;
}

} // namespace nextpilot::plotscope::parser

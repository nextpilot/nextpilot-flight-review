#include "RecordingFormat.h"

namespace nextpilot::plotscope::rec {

// 进程一份、无生命周期、自注册的能力选项表：函数内 static 免疫跨 TU 初始化顺序。
// [静态纪律·合法] 已在本模块自带实现，不依赖已退役的 common/registry。

QList<RecordingFormat> &RecordingFormatRegistry::table()
{
    static QList<RecordingFormat> t;
    return t;
}

bool RecordingFormatRegistry::registerFormat(const RecordingFormat &format)
{
    if (format.id.isEmpty() || !format.valid())
        return false;
    for (const RecordingFormat &f : table())
        if (f.id == format.id)
            return false; // 重复 id 先到者为准
    table().append(format);
    return true;
}

bool RecordingFormatRegistry::unregisterFormat(const QString &id)
{
    for (auto it = table().begin(); it != table().end(); ++it)
    {
        if (it->id == id)
        {
            table().erase(it);
            return true;
        }
    }
    return false;
}

const RecordingFormat *RecordingFormatRegistry::format(const QString &id)
{
    for (const RecordingFormat &f : table())
        if (f.id == id)
            return &f;
    return nullptr;
}

QStringList RecordingFormatRegistry::ids()
{
    QStringList out;
    for (const RecordingFormat &f : table())
        out << f.id;
    return out;
}

void RecordingFormatRegistry::reset() { table().clear(); }

const RecordingFormat *RecordingFormatRegistry::formatByExtension(const QString &suffix)
{
    if (suffix.isEmpty())
        return nullptr;
    QString key = suffix.toLower();
    if (!key.startsWith(QLatin1Char('.')))
        key.prepend(QLatin1Char('.'));
    for (const RecordingFormat &f : table()) // 登记顺序
        if (f.extension.toLower() == key)
            return &f;
    return nullptr;
}

void RecordingFormatRegistry::installBuiltinFormats()
{
    // raw：原始字节，无损、通用、无通道结构
    RecordingFormat raw;
    raw.id = FormatId::Raw;
    raw.displayName = QStringLiteral("原始字节录制");
    raw.extension = QStringLiteral(".raw");
    raw.description = QStringLiteral("原始字节流，无损零转码；适合单通道数据源");
    raw.structured = false;
    raw.supportsSeek = false;
    registerFormat(raw);

    // mcap：带 schema/channel 的消息容器，可按 topic 选择性回放与按时间定位
    RecordingFormat mcap;
    mcap.id = FormatId::Mcap;
    mcap.displayName = QStringLiteral("MCAP 容器录制");
    mcap.extension = QStringLiteral(".mcap");
    mcap.description = QStringLiteral("带 schema/channel 的消息容器；可按 topic 选择性回放与按时间定位");
    mcap.structured = true;
    mcap.supportsSeek = true;
    registerFormat(mcap);
}

} // namespace nextpilot::plotscope::rec

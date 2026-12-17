#include "RecordingBackend.h"

namespace nextpilot::plotscope::rec {

// 进程一份、无生命周期、自注册的能力选项表：函数内 static 免疫跨 TU 初始化顺序。
// [静态纪律·合法] 已在本模块自带实现，不依赖已退役的 common/registry。

QList<RecordingBackend> &RecordingBackendRegistry::table()
{
    static QList<RecordingBackend> t;
    return t;
}

bool RecordingBackendRegistry::registerBackend(const RecordingBackend &backend)
{
    if (backend.id.isEmpty() || !backend.valid())
        return false;
    for (const RecordingBackend &b : table())
        if (b.id == backend.id)
            return false; // 重复 id 先到者为准
    table().append(backend);
    return true;
}

bool RecordingBackendRegistry::unregisterBackend(const QString &id)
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

const RecordingBackend *RecordingBackendRegistry::backend(const QString &id)
{
    for (const RecordingBackend &b : table())
        if (b.id == id)
            return &b;
    return nullptr;
}

QStringList RecordingBackendRegistry::ids()
{
    QStringList out;
    for (const RecordingBackend &b : table())
        out << b.id;
    return out;
}

void RecordingBackendRegistry::reset() { table().clear(); }

void RecordingBackendRegistry::installBuiltinBackends()
{
    // file：落盘，顺序保证、可回放、可随机定位
    RecordingBackend file;
    file.id = BackendId::File;
    file.displayName = QStringLiteral("本地文件");
    file.description = QStringLiteral("写入本地文件；顺序保证、无丢失、可回放");
    file.streaming = false;
    file.seekable = true;
    file.multiplexed = false;
    registerBackend(file);

    // udp：网络投递，天然多路复用（同一组播地址可承载不同录制流）
    RecordingBackend udp;
    udp.id = BackendId::Udp;
    udp.displayName = QStringLiteral("UDP 组播");
    udp.description = QStringLiteral("经 UDP 组播投递；支持多路复用，可能丢包");
    udp.streaming = true;
    udp.seekable = false;
    udp.multiplexed = true;
    registerBackend(udp);
}

} // namespace nextpilot::plotscope::rec

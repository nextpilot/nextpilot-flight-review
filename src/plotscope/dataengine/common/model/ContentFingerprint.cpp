#include "ContentFingerprint.h"

#include <QByteArray>
#include <QFile>
#include <QCryptographicHash>

namespace nextpilot::plotscope::dataengine {
namespace {

constexpr qint64 kHeadBytes = qint64(8) * 1024;
constexpr qint64 kTailBytes = qint64(8) * 1024;
constexpr qint64 kWindowBytes = qint64(4) * 1024;
constexpr int kMiddleWindows = 4;
// 小文件阈值 = 头 + 尾 + 中间窗口总读取量：不超过此值直接全量读。
constexpr qint64 kSmallFileLimit = kHeadBytes + kTailBytes + kWindowBytes * kMiddleWindows;

// 读一段并喂进 hash：seek 失败或读空则跳过（不影响其余采样窗）。
void feedRange(QFile &file, QCryptographicHash &hash, qint64 offset, qint64 length)
{
    if (offset < 0 || length <= 0 || !file.seek(offset))
        return;
    const QByteArray chunk = file.read(length);
    if (!chunk.isEmpty())
        hash.addData(chunk);
}

} // namespace

QString contentFingerprint(const QString &filePath, QString *err)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (err)
            *err = file.errorString();
        return QString();
    }

    const qint64 size = file.size();
    QCryptographicHash hash(QCryptographicHash::Sha256);

    if (size <= kSmallFileLimit)
    {
        // 小文件：全量读，内容变化最敏感。
        while (!file.atEnd())
        {
            const QByteArray chunk = file.read(qint64(64) * 1024);
            if (chunk.isEmpty())
                break;
            hash.addData(chunk);
        }
    }
    else
    {
        // 大文件：头 + 尾 + 中间 4 窗，读取量恒定。
        feedRange(file, hash, 0, kHeadBytes);
        feedRange(file, hash, size - kTailBytes, kTailBytes);
        for (int i = 0; i < kMiddleWindows; ++i)
        {
            // 均匀分布在 1/5、2/5、3/5、4/5 处，各取 4KB。
            const qint64 offset = size * (i + 1) / (kMiddleWindows + 1);
            feedRange(file, hash, offset, kWindowBytes);
        }
    }

    // 混入 size（8 字节小端）：区分"采样窗外相同但长度不同"的文件。
    QByteArray sizeBytes;
    sizeBytes.reserve(8);
    for (int i = 0; i < 8; ++i)
        sizeBytes.append(static_cast<char>((static_cast<quint64>(size) >> (i * 8)) & 0xFF));
    hash.addData(sizeBytes);

    // sizeBytes 已喂入，result 必非空（含空文件：8 字节全零）。
    return QString::fromLatin1(hash.result().toHex());
}

} // namespace nextpilot::plotscope::dataengine

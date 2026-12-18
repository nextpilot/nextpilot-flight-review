#include "FileIngest.h"

#include "ParserProviders.h"

#include <QFile>
#include <QFileInfo>
#include <QVector>

namespace nextpilot::plotscope::context {

namespace {

using nextpilot::plotscope::dataengine::Dataset;
using nextpilot::plotscope::dataengine::FrameColumn;
using nextpilot::plotscope::dataengine::ValueType;
namespace parserProviders = nextpilot::plotscope::parser::parserProviders;

constexpr qint64 kChunkBytes = 1 << 20;

// sink 落点：解析器吐出的批直接追加进目标数据集。
struct SinkState
{
    Dataset *dataset = nullptr;
    QString error;
};

int32_t appendBatch(void *ctx, const PsFrameBatch *batch)
{
    auto *state = static_cast<SinkState *>(ctx);
    if (!state || !state->dataset || !batch || batch->rows == 0)
        return 0;

    QVector<FrameColumn> cols;
    cols.reserve(static_cast<int>(batch->columns));
    for (uint32_t i = 0; i < batch->columns; ++i)
    {
        const PsFrameColumn &c = batch->column_data[i];
        FrameColumn fc;
        fc.name = QString::fromUtf8(c.name ? c.name : "");
        fc.unit = QString::fromUtf8(c.unit ? c.unit : "");
        fc.type = static_cast<ValueType>(static_cast<int>(c.type));
        fc.values = c.values;
        fc.nulls = c.nulls;
        cols.append(fc);
    }

    QString err;
    if (!state->dataset->appendFrame(QString::fromUtf8(batch->table ? batch->table : ""), batch->time_ns,
                                     static_cast<int>(batch->rows), cols, &err))
    {
        state->error = err;
        return -1;
    }
    return 0;
}

// 带点小写后缀，与 findByExtension 的口径一致。
QString suffixOf(const QFileInfo &info)
{
    const QString suffix = info.suffix().toLower();
    return suffix.isEmpty() ? QString() : QLatin1Char('.') + suffix;
}

QString messageOr(const PsError &err, const QString &fallback)
{
    return err.message[0] ? QString::fromUtf8(err.message) : fallback;
}

} // namespace

bool parseFileIntoDataset(const QString &path, Dataset &target, QString *err)
{
    const QFileInfo info(path);
    if (!info.isFile())
    {
        *err = QStringLiteral("不是文件: %1").arg(path);
        return false;
    }
    if (target.isNull())
    {
        *err = QStringLiteral("数据集为空: %1").arg(path);
        return false;
    }

    const QString suffix = suffixOf(info);
    const parser::ParserEntry *registered = suffix.isEmpty() ? nullptr : parserProviders::findByExtension(suffix);
    if (!registered || !registered->vtable)
    {
        *err = QStringLiteral("没有可用的解析器: %1").arg(suffix);
        return false;
    }

    const PsParserVtable *vtable = registered->vtable;
    if (vtable->abi_version != PS_PARSER_ABI_VERSION)
    {
        *err = QStringLiteral("解析器 ABI 不匹配: %1").arg(QString::fromUtf8(registered->info.id));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        *err = QStringLiteral("无法打开文件: %1").arg(path);
        return false;
    }

    void *ctx = vtable->create();
    if (!ctx)
    {
        *err = QStringLiteral("解析器实例创建失败: %1").arg(QString::fromUtf8(registered->info.id));
        return false;
    }

    SinkState state;
    state.dataset = &target;
    PsParserSink sink;
    sink.ctx = &state;
    sink.frame_batch = &appendBatch;
    sink.progress = nullptr;

    bool ok = true;
    while (ok && !file.atEnd())
    {
        const QByteArray chunk = file.read(kChunkBytes);
        if (chunk.isEmpty())
            break;
        PsError perr{};
        if (vtable->feed(ctx, reinterpret_cast<const uint8_t *>(chunk.constData()), static_cast<uint32_t>(chunk.size()),
                         &sink, &perr) != 0)
        {
            *err = messageOr(perr, state.error);
            ok = false;
        }
    }

    if (ok)
    {
        PsError perr{};
        if (vtable->finish(ctx, &sink, &perr) != 0)
        {
            *err = messageOr(perr, state.error);
            ok = false;
        }
    }

    vtable->destroy(ctx);
    if (!ok)
        return false;

    // schema 投影只刷一次：逐批刷新是 O(行数)，百万行会被拖死。
    target.refreshSchema();
    return true;
}

} // namespace nextpilot::plotscope::context
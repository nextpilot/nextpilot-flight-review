#include "plotscope/base/common/result.h"
#include "IngestOrchestrator.h"

#include "recording/Recorders.h"
#include "plotscope/base/common/ErrorCodes.h"

#include "DatasetTable.h"
#include "IngestPipeline.h"
#include "ParserProviders.h"
#include "ContentFingerprint.h"

#include <QFileInfo>

namespace nextpilot::plotscope::context {
using nextpilot::plotscope::contrib::Error;
using nextpilot::plotscope::contrib::fail;
using nextpilot::plotscope::contrib::Result;

namespace err = nextpilot::plotscope::foundation::err;
namespace dataengine = nextpilot::plotscope::dataengine;
using nextpilot::plotscope::dataengine::Dataset;
using nextpilot::plotscope::dataengine::SourceKind;
using nextpilot::plotscope::dataengine::SourceState;

using nextpilot::plotscope::parser::FileByteSource;
using nextpilot::plotscope::parser::IByteSource;
using nextpilot::plotscope::parser::ParserEntry;
namespace parserProviders = nextpilot::plotscope::parser::parserProviders;

namespace {
// 缓存路径：<源文件绝对路径>.<解析器id>.psc
//
// 为什么带解析器 id：管道路径下**每个解析器一个数据集**（扇出的各路），
// 缓存的正是"某一路解析出来的数据集"，所以粒度必须是 (源, 解析器)。
// 单路时就是 "<源文件>.psc" —— 与旧 driver 路径的缓存文件名一致。
//
// 为什么取绝对路径：源路径可能是相对路径（命令行给的），
// 缓存若也用相对路径，就会落到**当前工作目录**而不是源文件旁边 ——
// 换个目录跑同一条命令就找不到缓存，还会在 CWD 留垃圾。
QString cachePathFor(const QString &origin, const QString &parserId)
{
    const QFileInfo fi(origin);
    const QString abs = fi.absoluteFilePath();
    return QStringLiteral("%1.%2.psc").arg(abs, parserId);
}
} // namespace

IngestOrchestrator::IngestOrchestrator(DatasetTable &repo, IngestPipeline &pipeline, rec::Recorders *recorders,
                                       QObject *parent)
    : QObject(parent), m_repo(repo), m_pipeline(pipeline), m_recorders(recorders)
{
}

// ---- source 运行时数据：内联 map 的普通读写 ----

int IngestOrchestrator::addSource(dataengine::DataSourceInfo info)
{
    const int id = m_nextSourceId++;
    info.id = id;
    m_sources.insert(id, info);
    Q_EMIT sourceAdded(id);
    return id;
}

bool IngestOrchestrator::addSourceDataset(int id, int datasetId)
{
    auto it = m_sources.find(id);
    if (it == m_sources.end())
        return false;
    if (!it.value().datasetIds.contains(datasetId))
        it.value().datasetIds.append(datasetId);
    Q_EMIT sourceChanged(id);
    return true;
}

void IngestOrchestrator::bindSourceParser(int id, const dataengine::ParserBinding &binding)
{
    auto it = m_sources.find(id);
    if (it == m_sources.end())
        return;
    auto &list = it.value().parsers;
    for (dataengine::ParserBinding &b : list)
        if (b.parserId == binding.parserId)
        {
            b = binding;
            Q_EMIT sourceChanged(id);
            return;
        }
    list.append(binding);
    Q_EMIT sourceChanged(id);
}

int IngestOrchestrator::sourceCount() const { return m_sources.count(); }

QVector<int> IngestOrchestrator::sourceIds() const { return m_sources.keys().toVector(); }

const dataengine::DataSourceInfo *IngestOrchestrator::sourceInfo(int id) const
{
    auto it = m_sources.constFind(id);
    return it == m_sources.constEnd() ? nullptr : &it.value();
}

int IngestOrchestrator::sourceOfDataset(int datasetId) const
{
    if (datasetId < 0)
        return -1;
    for (auto it = m_sources.constBegin(); it != m_sources.constEnd(); ++it)
        if (it.value().datasetIds.contains(datasetId))
            return it.key();
    return -1;
}

bool IngestOrchestrator::removeSource(int id, QVector<int> *datasetIds)
{
    auto it = m_sources.constFind(id);
    if (it == m_sources.constEnd())
        return false;
    if (datasetIds)
        *datasetIds = it.value().datasetIds;
    m_sources.remove(id);
    Q_EMIT sourceRemoved(id);
    return true;
}

bool IngestOrchestrator::setSourceState(int id, dataengine::SourceState state, const QString &error)
{
    auto it = m_sources.find(id);
    if (it == m_sources.end())
        return false;
    it.value().state = state;
    it.value().error = error;
    Q_EMIT sourceChanged(id);
    return true;
}

bool IngestOrchestrator::updateSource(int id, const dataengine::DataSourceInfo &info)
{
    auto it = m_sources.find(id);
    if (it == m_sources.end())
        return false;
    dataengine::DataSourceInfo updated = info;
    updated.id = id;
    it.value() = updated;
    Q_EMIT sourceChanged(id);
    return true;
}

void IngestOrchestrator::clearSources()
{
    const auto all = m_sources.keys();
    for (int id : all)
        removeSource(id);
}

IngestOrchestrator::~IngestOrchestrator()
{
    // 逐个断开激活态连接：释放 socket 并解绑解析器/移除源，避免残留运行态源。
    const auto keys = m_connections.keys();
    for (int sid : keys)
        disconnect(sid);
}

Result<int> IngestOrchestrator::openFile(const QString &path, const QStringList &parserIds, const QString &topicFilter,
                                         const Options &options)
{
    if (path.isEmpty())
        return fail(err::Io, QStringLiteral("路径为空"));

    FileByteSource source(path);
    if (!source.valid())
        return fail(err::Io, source.error());

    return ingest(source, parserIds, topicFilter, path, options);
}

Result<int> IngestOrchestrator::openSource(IByteSource &source, const QStringList &parserIds,
                                           const QString &topicFilter, const QString &origin, const Options &options)
{
    return ingest(source, parserIds, topicFilter, origin, options);
}

Result<int> IngestOrchestrator::ingest(IByteSource &source, const QStringList &parserIds, const QString &topicFilter,
                                       const QString &origin, const Options &options)
{
    // --- 1) 定解析器：显式指定 > 按后缀 > 按内容嗅探 ---
    QStringList ids = parserIds;
    if (ids.isEmpty())
    {
        // 按后缀找（".ulg" / "ulg" 都认）
        const QString suffix = QFileInfo(origin).suffix().toLower();
        if (!suffix.isEmpty())
        {
            if (const ParserEntry *e = parserProviders::findByExtension(QStringLiteral(".") + suffix))
                ids << e->info.id;
        }
        // 后缀找不到就嗅探内容（读一小段头）
        if (ids.isEmpty())
        {
            char head[64];
            const qint64 n = source.read(head, sizeof(head));
            if (n > 0)
            {
                if (const ParserEntry *e = parserProviders::findBySniff(QByteArray(head, int(n))))
                    ids << e->info.id;
            }
        }
    }
    if (ids.isEmpty())
    {
        return fail(err::Format, QStringLiteral("没有匹配的解析器: %1").arg(origin));
    }

    // --- 1.5) 内容寻址指纹（身份与句柄分离）---
    // 只对**真实文件**来源计算：流没有稳定字节内容，指纹无意义。
    // 采样 SHA256（头8K+尾8K+中间4窗+size），读取量恒定，与文件大小无关。
    // stableId != kInvalidDataset 是录制/回放的显式身份，优先级最高，跳过内容去重。
    const bool isFileSource = !origin.isEmpty() && QFileInfo(origin).isFile();
    QString contentSha;
    if (isFileSource && options.stableId == kInvalidDataset && !options.bypassContentDedup)
    {
        QString shaErr;
        contentSha = dataengine::contentFingerprint(origin, &shaErr);
        // 指纹失败不致命：退化为"不走缓存、直接解析"，同时失去跨文件名去重。
        // 绝不用 size+mtime 冒充内容指纹——那会在同长度改写时静默返回过期数据。
        if (contentSha.isEmpty())
            contentSha.clear();
    }

    // --- 2) 建数据源（运行时实例）---
    DataSourceInfo info;
    // name 是**显示名**（文件名），origin 是完整路径——两者分开存，
    // 视图直接显示 name，不必自己猜"这是路径还是名字"（早前把完整路径塞进
    // name，导致列表里显示一长串路径还被列宽截断）。
    info.name = origin.isEmpty() ? QStringLiteral("source") : QFileInfo(origin).fileName();
    if (info.name.isEmpty())
        info.name = QStringLiteral("source");
    info.origin = origin;
    info.kind = SourceKind::File;
    info.state = SourceState::Opening;

    // 解析绑定：扇出的各路（同一份字节喂给所有解析器）。
    for (const QString &pid : ids)
    {
        ParserBinding b;
        b.parserId = pid;
        b.topic = topicFilter;
        b.active = true;
        // 解析参数透传：宿主不解释内容，由各解析器实例的 configure 消费。
        b.options = options.parserOptions;
        info.parsers << b;
    }

    const int sourceId = addSource(info);
    if (sourceId < 0)
        return fail(err::Io, QStringLiteral("数据源登记失败"));
    m_sourceId = sourceId;

    // --- 3) 绑定解析器：每个 (源, 解析器) 一个独立实例 + 独立数据集 ---
    //
    // 缓存命中的一路**不绑定解析器**：那份字节不必再解析，直接还原数据集。
    // 于是"缓存"省掉的是解析开销，不是入仓开销。
    m_datasetIds.clear();
    QVector<QString> toParse;     // 需要真正解析的解析器
    QVector<DatasetId> parsedIds; // 本次真解析产生的数据集（用于写内容指纹，不靠索引推算）
    for (const QString &pid : ids)
    {
        // 内容去重（优先于缓存）：同一份字节内容 + 同一解析器，跨文件名/路径复用已有数据集。
        // 这样"换个文件名/复制一份再打开"不会又分配一个新 id——id 由内容身份决定。
        if (!contentSha.isEmpty())
        {
            const DatasetId existing = m_repo.findByContentSha256(contentSha, pid);
            if (existing != kInvalidDataset)
            {
                m_datasetIds << existing;
                addSourceDataset(sourceId, existing);
                ++m_cacheCounters.hits;
                continue; // 整路复用，不缓存、不解析、不读字节
            }
        }

        // 缓存路径按 (源文件, 解析器) 粒度：每个通道一个数据集，各存各的。
        // 只对**文件**来源有意义（流没有稳定指纹）；指纹为空（流/录制/reload）时
        // 不走缓存，宁可重新解析，绝不用不可靠的 size+mtime 冒充内容指纹。
        const QString cachePath = (options.useCache && !contentSha.isEmpty()) ? cachePathFor(origin, pid) : QString();
        bool fromCache = false;
        if (!cachePath.isEmpty())
        {
            QString cacheErr;
            if (auto cached = Dataset::loadCache(cachePath, contentSha, &cacheErr))
            {
                // 还原的数据集要与"真解析出来的那份"同名同格式，
                // 否则同一份数据两次打开显示不同名字。
                cached->setName(QStringLiteral("src%1_%2").arg(sourceId).arg(pid));
                cached->setFormat(pid);
                cached->setContentSha256(contentSha); // 缓存还原也带身份，供下次跨文件名去重命中
                const DatasetId dsId =
                    (ids.size() == 1 && options.stableId != kInvalidDataset) ? [&] {
                        const Result<DatasetId> a = m_repo.addWithStableId(std::move(*cached), options.stableId);
                        return a ? a.value() : m_repo.add(std::move(*cached));
                    }()
                                                                             : m_repo.add(std::move(*cached));
                m_datasetIds << dsId;
                addSourceDataset(sourceId, dsId);
                fromCache = true;
                ++m_cacheCounters.hits;
            }
        }
        if (fromCache)
            continue;

        toParse << pid;
        ++m_cacheCounters.misses;

        ParserBinding b;
        b.parserId = pid;
        b.topic = topicFilter;
        b.active = true;
        // 解析参数透传：宿主不解释内容，由各解析器实例的 configure 消费。
        b.options = options.parserOptions;

        // stable id 只对**单路**有意义（一 id 对多数据集语义不成立）。
        // 多路扇出时仍按自增分配。
        const DatasetId preferred = (ids.size() == 1) ? options.stableId : kInvalidDataset;
        const Result<int> bound = m_pipeline.bindParser(sourceId, b, preferred);
        if (!bound)
        {
            removeSource(sourceId);
            return fail(bound.error().code, QStringLiteral("绑定解析器 %1 失败: %2").arg(pid, bound.error().message));
        }
        m_datasetIds << bound.value();
        parsedIds << bound.value();
        addSourceDataset(sourceId, bound.value());

        // 表名改写（宿主策略）：解析器只认字节，给不出"这张表叫什么"。
        // 单表格式由宿主命名，这里声明，管道落库时套用。
        if (!options.tableName.isEmpty())
            m_pipeline.setTableRename(sourceId, pid, options.tableName);
    }

    // 全部命中缓存：不必读字节。
    if (toParse.isEmpty())
    {
        setSourceState(sourceId, SourceState::Closed);
        // 字节态回写：缓存命中视作整份已读（数据源信息要显示"已读/总量"，
        // 早前 bytesRead 从不赋值，对话框里永远是 0）。
        if (const DataSourceInfo *cur = sourceInfo(sourceId))
        {
            const QFileInfo fi(origin);
            DataSourceInfo copy = *cur;
            copy.bytesRead = fi.size();
            copy.bytesTotal = fi.size();
            updateSource(sourceId, copy);
        }
        if (m_datasetIds.isEmpty())
        {
            removeSource(sourceId);
            return fail(err::Data, QStringLiteral("没有解析出任何数据: %1").arg(origin));
        }
        return m_datasetIds.first();
    }

    // --- 4) 读字节 -> 喂给所有活跃通道（扇出）---
    setSourceState(sourceId, SourceState::Streaming);
    QByteArray buffer;
    qint64 totalRead = 0;
    while (true)
    {
        const qint64 n = source.readChunk(buffer, 256 * 1024);
        if (n < 0)
        {
            setSourceState(sourceId, SourceState::Error, QStringLiteral("读取失败"));
            removeSource(sourceId);
            return fail(err::Io, QStringLiteral("读取失败: %1").arg(origin));
        }
        if (n == 0)
            break;

        totalRead += n;
        m_pipeline.feed(sourceId, reinterpret_cast<const uint8_t *>(buffer.constData()), n);

        if (setSourceState(sourceId, SourceState::Streaming))
        {
            // 进度不回写（高频路径不做额外工作），但保留 bytesRead 语义。
        }
        // 源已到末尾（文件）：再读一次会返回 0，循环自然结束。
        if (source.atEnd())
        {
            // 继续读一次确认没有残留（某些实现最后一读会返回 0）。
            const qint64 extra = source.readChunk(buffer, 256 * 1024);
            if (extra <= 0)
                break;
            totalRead += extra;
            m_pipeline.feed(sourceId, reinterpret_cast<const uint8_t *>(buffer.constData()), extra);
        }
    }

    // --- 5) 收尾：冲刷残留（尾半帧、索引表、参数段）+ 刷新 schema ---
    m_pipeline.finish(sourceId);

    // --- 6) 登记状态 ---
    setSourceState(sourceId, SourceState::Closed);
    // 字节态回写：文件源读完一次落定，成本可忽略；流式的高频路径仍然不回写。
    if (const DataSourceInfo *cur = sourceInfo(sourceId))
    {
        const QFileInfo fi(origin);
        DataSourceInfo copy = *cur;
        copy.bytesRead = totalRead;
        copy.bytesTotal = fi.exists() ? fi.size() : totalRead;
        updateSource(sourceId, copy);
    }
    if (m_datasetIds.isEmpty())
    {
        removeSource(sourceId);
        return fail(err::Data, QStringLiteral("没有解析出任何数据: %1").arg(origin));
    }

    // --- 6.5) 给本次真解析的数据集写入内容指纹（身份）---
    // 下次同一份内容（哪怕换了文件名/复制一份）即可按 (sha, parserId) 命中复用。
    // 缓存命中/内容去重复用的数据集已带指纹，这里只处理真解析那一段。
    if (!contentSha.isEmpty())
    {
        for (DatasetId id : parsedIds)
        {
            Dataset *parsed = m_repo.getMutable(id);
            if (parsed)
            {
                parsed->setContentSha256(contentSha);
                m_repo.syncIdentity(id); // sha 在 add 后才产生，回填到 Rust catalog 供去重 find
            }
        }
    }

    // --- 7) 写缓存：把这次解析的结果存下来，下次同一份文件直接复用 ---
    //
    // 粒度按 (源文件, 解析器)：每个通道一个数据集，各存各的。
    // 指纹与 dataset 身份共用同一个内容 SHA256：内容一改缓存自动失效，
    // size/mtime 不再参与判断（同长度改写且 mtime 回拨也能被识别）。
    // 指纹为空（流/录制/reload）时跳过写缓存，避免写出无法校验的缓存。
    if (options.useCache && !contentSha.isEmpty())
    {
        for (int i = 0; i < toParse.size(); ++i)
        {
            // m_datasetIds 的顺序：缓存命中的在前、真解析的在后，
            // 这里按 toParse 的顺序对应真解析那一段的 id。
            const int idx = m_datasetIds.size() - toParse.size() + i;
            if (idx < 0 || idx >= m_datasetIds.size())
                continue;
            const Dataset *ds = m_repo.get(m_datasetIds.at(idx));
            if (!ds)
                continue;
            const QString cachePath = cachePathFor(origin, toParse.at(i));
            QString cacheErr;
            ds->saveCache(cachePath, contentSha, &cacheErr);
            ++m_cacheCounters.writes;
            // 缓存写失败不是致命错误：只是下次要重解析。
        }
    }

    return m_datasetIds.first();
}

} // namespace nextpilot::plotscope::context

#include "IngestOrchestrator.h"

#include "DatasetTable.h"
#include "ParserProviders.h"
#include "recording/Recorders.h"

#include <QHostAddress>

#include <QHash>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>

#include <chrono>

#ifdef Q_OS_UNIX
#include <QSocketNotifier>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace nextpilot::plotscope::context {
using nextpilot::plotscope::contrib::Error;
using nextpilot::plotscope::contrib::fail;
using nextpilot::plotscope::contrib::Result;

using nextpilot::plotscope::parser::ParserEntry;
namespace parserProviders = nextpilot::plotscope::parser::parserProviders;

// ---------------------------------------------------------------------------
// 激活态源连接（并入编排器：live 与 file 是同一"源+解析绑定+数据集"编排，
// 差别只在字节驱动——同步读 vs readyRead 推送）
// ---------------------------------------------------------------------------
struct IngestOrchestrator::Connection
{
    QUdpSocket *socket = nullptr;
    QTcpSocket *tcpSocket = nullptr;
    QTcpServer *tcpServer = nullptr;
#ifdef Q_OS_UNIX
    int fd = -1;
    QSocketNotifier *notifier = nullptr;
#endif
    SourceConnectionInfo info;
    QHostAddress host;
    quint16 port = 0;
};

namespace {

// 读协议模板文件 → parser options JSON（对位老 connectTcp/connectSerial 的模板处理）。
QByteArray readTemplateOptions(const QString &templatePath)
{
    if (templatePath.isEmpty())
        return QByteArray();
    QFile f(templatePath);
    if (!f.open(QIODevice::ReadOnly))
        return QByteArray();
    return QJsonDocument(QJsonObject{{QStringLiteral("template"), QString::fromUtf8(f.readAll())}})
        .toJson(QJsonDocument::Compact);
}

// 收字节的统一出口：录制旁路（原始字节）→ pipeline 扇出 → 统计。TCP/串口共用。
void dispatchBytes(SourceConnectionInfo &info, rec::Recorders *recorders, IngestPipeline &pipeline,
                   const QByteArray &buf)
{
    if (buf.isEmpty())
        return;
    if (recorders)
    {
        const auto nowNs = static_cast<quint64>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch())
                .count());
        recorders->writeForSource(info.sourceId, buf, nowNs);
    }
    pipeline.feed(info.sourceId, reinterpret_cast<const uint8_t *>(buf.constData()), buf.size());
    info.packets += 1;
    info.bytes += buf.size();
}

} // namespace

int IngestOrchestrator::connectUdp(const QString &host, quint16 port, const QStringList &parserIds,
                                   const QString &formatHint, QString *err)
{
    QHostAddress addr(host);
    if (addr.isNull() && host != QStringLiteral("localhost"))
    {
        if (err)
            *err = QStringLiteral("无效地址: %1").arg(host);
        return -1;
    }
    if (host == QStringLiteral("localhost"))
        addr = QHostAddress::LocalHost;

    // 定解析器：显式 ids > formatHint 后缀 > csv 默认（UDP 最常见是遥测 CSV 行）。
    QStringList ids = parserIds;
    if (ids.isEmpty() && !formatHint.isEmpty())
    {
        const QString suffix = formatHint.startsWith(QLatin1Char('.')) ? formatHint : QLatin1Char('.') + formatHint;
        if (const ParserEntry *e = parserProviders::findByExtension(suffix.toLower()))
            ids << e->info.id;
    }
    if (ids.isEmpty())
    {
        if (const ParserEntry *e = parserProviders::findByExtension(QStringLiteral(".csv")))
            ids << e->info.id;
    }
    if (ids.isEmpty())
    {
        if (err)
            *err = QStringLiteral("没有可用的解析器");
        return -1;
    }

    auto &pipeline = m_pipeline;

    // 建源：kind=Stream，state=Opening（收到第一个数据报转 Streaming）。
    DataSourceInfo info;
    info.name = QStringLiteral("UDP %1:%2").arg(host).arg(port);
    info.origin = QStringLiteral("udp://%1:%2").arg(host).arg(port);
    info.kind = SourceKind::Stream;
    info.state = SourceState::Opening;
    info.replayable = false;
    for (const QString &pid : ids)
    {
        ParserBinding b;
        b.parserId = pid;
        b.topic = QString();
        b.active = true;
        info.parsers << b;
    }
    const int sourceId = addSource(info);
    if (sourceId < 0)
    {
        if (err)
            *err = QStringLiteral("数据源登记失败");
        return -1;
    }

    // 绑定解析器（每个 (源,解析器) 一个独立实例 + 独立数据集）。
    QVector<int> datasetIds;
    for (const QString &pid : ids)
    {
        ParserBinding b;
        b.parserId = pid;
        b.active = true;
        const auto bound = pipeline.bindParser(sourceId, b);
        if (!bound)
        {
            removeSource(sourceId);
            if (err)
                *err = bound.error().message;
            return -1;
        }
        addSourceDataset(sourceId, bound.value());
        datasetIds << bound.value();
    }

    // 建 socket：绑定端口接收。
    auto *link = new Connection();
    link->host = addr;
    link->port = port;
    link->info.sourceId = sourceId;
    link->info.name = info.name;
    link->info.endpoint = info.origin;
    link->info.parsers = ids;

    auto *socket = new QUdpSocket(this);
    if (!socket->bind(addr, port))
    {
        removeSource(sourceId);
        socket->deleteLater();
        if (err)
            *err = socket->errorString();
        return -1;
    }
    link->socket = socket;

    // readyRead：读一个数据报 → 先送 sink 录制旁路 → 再喂该源所有解析器（扇出）。
    // 顺序铁律：录制拿的是**原始字节**（保真、可回放），必须在解析前抄送；
    // 录制失败不阻断解析——sink 是旁路，不是主链路的闸门。
    QObject::connect(socket, &QUdpSocket::readyRead, this, [this, link, &pipeline]() {
        if (link->info.paused)
            return;
        while (link->socket->hasPendingDatagrams())
        {
            const qint64 size = link->socket->pendingDatagramSize();
            if (size <= 0)
                break;
            QByteArray buf;
            buf.resize(static_cast<int>(size));
            const qint64 n = link->socket->readDatagram(buf.data(), buf.size());
            if (n <= 0)
                break;
            // sink 旁路：把本源原始字节扇出到匹配的录制路（sourceId==-1 或 ==本源）。
            if (m_recorders)
            {
                const auto nowNs = static_cast<quint64>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                                            std::chrono::system_clock::now().time_since_epoch())
                                                            .count());
                m_recorders->writeForSource(link->info.sourceId, buf, nowNs);
            }
            pipeline.feed(link->info.sourceId, reinterpret_cast<const uint8_t *>(buf.constData()), n);
            link->info.packets += 1;
            link->info.bytes += n;
        }
        // 首个数据报后由 Opening 转 Streaming。
        if (link->info.packets > 0)
            setSourceState(link->info.sourceId, SourceState::Streaming);
    });

    m_connections.insert(sourceId, link);
    return sourceId;
}

int IngestOrchestrator::connectTcp(const QString &host, quint16 port, const QStringList &parserIds,
                                   const QString &templatePath, QString *err, QString *modeOut)
{
    if (port == 0)
    {
        if (err)
            *err = QStringLiteral("TCP 端口无效");
        return -1;
    }
    QStringList ids = parserIds;
    if (ids.isEmpty())
    {
        if (err)
            *err = QStringLiteral("请指定解析器");
        return -1;
    }
    const QByteArray parserOptions = readTemplateOptions(templatePath);
    if (!templatePath.isEmpty() && parserOptions.isEmpty())
    {
        if (err)
            *err = QStringLiteral("无法读取模板: %1").arg(templatePath);
        return -1;
    }

    auto &pipeline = m_pipeline;
    const bool listen = host.isEmpty() || host == QLatin1String("0.0.0.0");
    const QString url = QStringLiteral("tcp://%1:%2").arg(host).arg(port);

    DataSourceInfo info;
    info.name = QStringLiteral("TCP %1:%2").arg(host).arg(port);
    info.origin = url;
    info.kind = SourceKind::Stream;
    info.state = SourceState::Opening;
    info.replayable = false;
    for (const QString &pid : ids)
    {
        ParserBinding b;
        b.parserId = pid;
        b.active = true;
        b.options = parserOptions;
        info.parsers << b;
    }
    const int sourceId = addSource(info);
    if (sourceId < 0)
    {
        if (err)
            *err = QStringLiteral("数据源登记失败");
        return -1;
    }
    for (const QString &pid : ids)
    {
        ParserBinding b;
        b.parserId = pid;
        b.active = true;
        b.options = parserOptions;
        const auto bound = pipeline.bindParser(sourceId, b);
        if (!bound)
        {
            removeSource(sourceId);
            if (err)
                *err = bound.error().message;
            return -1;
        }
        addSourceDataset(sourceId, bound.value());
    }

    auto *link = new Connection();
    link->info.sourceId = sourceId;
    link->info.name = info.name;
    link->info.endpoint = url;
    link->info.parsers = ids;
    link->port = port;

    if (listen)
    {
        auto *server = new QTcpServer(this);
        if (!server->listen(QHostAddress::Any, port))
        {
            if (err)
                *err = server->errorString();
            delete server;
            removeSource(sourceId);
            delete link;
            return -1;
        }
        link->tcpServer = server;
        QObject::connect(server, &QTcpServer::newConnection, this, [this, link, server, &pipeline]() {
            while (server->hasPendingConnections())
            {
                QTcpSocket *conn = server->nextPendingConnection();
                QObject::connect(conn, &QTcpSocket::readyRead, conn, [this, link, conn, &pipeline]() {
                    if (link->info.paused)
                        return;
                    dispatchBytes(link->info, m_recorders, pipeline, conn->readAll());
                    if (link->info.packets > 0)
                        setSourceState(link->info.sourceId, SourceState::Streaming);
                });
            }
        });
    }
    else
    {
        auto *sock = new QTcpSocket(this);
        QObject::connect(sock, &QTcpSocket::readyRead, sock, [this, link, sock, &pipeline]() {
            if (link->info.paused)
                return;
            dispatchBytes(link->info, m_recorders, pipeline, sock->readAll());
            if (link->info.packets > 0)
                setSourceState(link->info.sourceId, SourceState::Streaming);
        });
        sock->connectToHost(host, port);
        link->tcpSocket = sock;
    }
    if (modeOut)
        *modeOut = listen ? QStringLiteral("listen") : QStringLiteral("client");
    m_connections.insert(sourceId, link);
    return sourceId;
}

int IngestOrchestrator::connectSerial(const QString &device, int baud, const QStringList &parserIds,
                                      const QString &templatePath, QString *err)
{
#ifndef Q_OS_UNIX
    if (err)
        *err = QStringLiteral("串口前端目前只在 Linux/Unix 上实现");
    return -1;
#else
    static const QHash<int, int> kBaud = [] {
        QHash<int, int> m{{9600, B9600},   {19200, B19200},   {38400, B38400},
                          {57600, B57600}, {115200, B115200}, {230400, B230400}};
#ifdef B460800
        m.insert(460800, B460800);
#endif
#ifdef B921600
        m.insert(921600, B921600);
#endif
        return m;
    }();
    if (!kBaud.contains(baud))
    {
        if (err)
            *err = QStringLiteral("不支持的波特率: %1").arg(baud);
        return -1;
    }
    QStringList ids = parserIds;
    if (ids.isEmpty())
    {
        if (err)
            *err = QStringLiteral("请指定解析器");
        return -1;
    }
    const QByteArray parserOptions = readTemplateOptions(templatePath);
    if (!templatePath.isEmpty() && parserOptions.isEmpty())
    {
        if (err)
            *err = QStringLiteral("无法读取模板: %1").arg(templatePath);
        return -1;
    }

    // 先开设备再登记源：打不开就不在树里留假源。
    const int fd = ::open(device.toUtf8().constData(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0)
    {
        if (err)
            *err = QStringLiteral("打开串口失败: %1").arg(device);
        return -1;
    }
    struct termios tio{};
    if (::tcgetattr(fd, &tio) == 0)
    {
        ::cfmakeraw(&tio);
        ::cfsetispeed(&tio, static_cast<speed_t>(kBaud.value(baud)));
        ::cfsetospeed(&tio, static_cast<speed_t>(kBaud.value(baud)));
        tio.c_cflag |= (CLOCAL | CREAD);
        tio.c_cc[VMIN] = 0;
        tio.c_cc[VTIME] = 0;
        ::tcsetattr(fd, TCSANOW, &tio);
    }

    auto &pipeline = m_pipeline;
    const QString url = QStringLiteral("serial://%1:%2").arg(device).arg(baud);
    DataSourceInfo info;
    info.name = device;
    info.origin = url;
    info.kind = SourceKind::Stream;
    info.state = SourceState::Opening;
    info.replayable = false;
    for (const QString &pid : ids)
    {
        ParserBinding b;
        b.parserId = pid;
        b.active = true;
        b.options = parserOptions;
        info.parsers << b;
    }
    const int sourceId = addSource(info);
    if (sourceId < 0)
    {
        ::close(fd);
        if (err)
            *err = QStringLiteral("数据源登记失败");
        return -1;
    }
    for (const QString &pid : ids)
    {
        ParserBinding b;
        b.parserId = pid;
        b.active = true;
        b.options = parserOptions;
        const auto bound = pipeline.bindParser(sourceId, b);
        if (!bound)
        {
            ::close(fd);
            removeSource(sourceId);
            if (err)
                *err = bound.error().message;
            return -1;
        }
        addSourceDataset(sourceId, bound.value());
    }

    auto *link = new Connection();
    link->info.sourceId = sourceId;
    link->info.name = info.name;
    link->info.endpoint = url;
    link->info.parsers = ids;
    link->fd = fd;
    auto *notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
    link->notifier = notifier;
    QObject::connect(notifier, &QSocketNotifier::activated, this, [this, link, fd, &pipeline]() {
        if (link->info.paused)
            return;
        char buf[8192];
        while (true)
        {
            const ssize_t n = ::read(fd, buf, sizeof buf);
            if (n <= 0)
                break;
            dispatchBytes(link->info, m_recorders, pipeline, QByteArray(buf, static_cast<int>(n)));
        }
        if (link->info.packets > 0)
            setSourceState(link->info.sourceId, SourceState::Streaming);
    });
    m_connections.insert(sourceId, link);
    return sourceId;
#endif
}

bool IngestOrchestrator::pause(int sourceId, bool paused)
{
    auto it = m_connections.find(sourceId);
    if (it == m_connections.end())
        return false;
    (*it)->info.paused = paused;
    setSourceState(sourceId, paused ? SourceState::Paused : SourceState::Streaming);
    return true;
}

bool IngestOrchestrator::disconnect(int sourceId)
{
    auto it = m_connections.find(sourceId);
    if (it == m_connections.end())
        return false;
    // 先取走所有权再逐项释放：Connection 是普通 struct（非 QObject、无 parent），
    // 不 delete 就是每次连接泄漏一个（socket 有 parent 能回收，Connection 本身不会）。
    Connection *conn = *it;
    m_connections.erase(it);
    if (conn->socket)
        conn->socket->deleteLater();
    if (conn->tcpSocket)
        conn->tcpSocket->deleteLater();
    if (conn->tcpServer)
        conn->tcpServer->deleteLater();
#ifdef Q_OS_UNIX
    // 竞态防御：先停 notifier 再关 fd——deleteLater 是延迟删除，事件循环处理删除前
    // notifier 仍可能携带已关闭的 fd 被激活。
    if (conn->notifier)
        conn->notifier->setEnabled(false);
    if (conn->fd >= 0)
        ::close(conn->fd);
    if (conn->notifier)
        conn->notifier->deleteLater();
#endif
    for (const QString &pid : conn->info.parsers)
        m_pipeline.unbindParser(sourceId, pid);
    removeSource(sourceId);
    delete conn;
    return true;
}

QVariantList IngestOrchestrator::stats() const
{
    QVariantList out;
    for (auto it = m_connections.constBegin(); it != m_connections.constEnd(); ++it)
    {
        const SourceConnectionInfo &s = (*it)->info;
        out.append(QVariantMap{{QStringLiteral("id"), s.sourceId},
                               {QStringLiteral("name"), s.name},
                               {QStringLiteral("origin"), s.endpoint},
                               {QStringLiteral("packets"), s.packets},
                               {QStringLiteral("bytes"), s.bytes},
                               {QStringLiteral("dropped"), s.dropped},
                               {QStringLiteral("paused"), s.paused},
                               {QStringLiteral("parsers"), s.parsers},
                               {QStringLiteral("error"), s.error}});
    }
    return out;
}

const SourceConnectionInfo *IngestOrchestrator::connection(int sourceId) const
{
    auto it = m_connections.constFind(sourceId);
    return it == m_connections.constEnd() ? nullptr : &(*it)->info;
}

} // namespace nextpilot::plotscope::context

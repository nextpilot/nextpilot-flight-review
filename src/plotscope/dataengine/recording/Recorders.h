#pragma once

// 录制录制路管理（sink 层）：进程级持有所有录制路，每路 = 格式 × 后端的一个 Recorder。
//
// 架构定位（对齐 PlotScope 数据流 source → parse → dataset → sink）：
//   sink 是数据流的出口——把已解析数据或原始字节送到文件/UDP 等目的地。
//   本类是老 DataManagerPanel data.record.list / data.record.* 意图的 1:1 迁移，
//   但走 VSCode 命令面（commandsRegistry），不依赖已退役的 intent/executor。
//
// 正交组合：一路录制由 (formatId, backendId, endpoint) 唯一确定：
//   format  = raw（保真字节流）/ mcap（带 channel 与时间戳的容器）
//   backend = file（落盘）/ udp（组播投递）
// 多路互不干扰——同一数据源可同时 raw→file、mcap→udp。
//
// 生命周期归 DataEngineService（进程级），装卸 contribution 不影响进行中的录制。

#include "Recorder.h"
#include "platform/instantiation/common/instantiation.h"

#include <QHash>
#include <QString>
#include <QVariantList>
#include <QVector>

namespace nextpilot::plotscope::rec {

// 一路录制的元信息（data.record.list 的一条）。
struct RecorderInfo
{
    int id = -1;
    // 绑定源：-1 = 录制所有源的字节；>=0 = 只录该 sourceId 的流。
    // 老面板「录制随连接配置」语义：录制与数据源关联，断源即断录。
    int sourceId = -1;
    QString formatId;
    QString backendId;
    QString endpoint;
    QString topic;     // 写入用的默认通道名（mcap 用）
    qint64 bytes = 0;  // 已写字节数
    bool open = false; // 录制器是否仍打开
};

// 录制录制路管理器：**所有权归 ps_recording 模块**（经 DI 注册 rec::kRecordersService，
// 对位 VSCode contrib 持有自己的领域服务），dataload 只是引用——命令面
// data.record.start/stop/list/write 经 accessor.get(kRecordersService) 消费。
class Recorders final
{
public:
    Recorders();
    ~Recorders();

    // 开一路录制。formatId/backendId 必须是已注册的格式/后端（内置 raw/mcap × file/udp）。
    // sourceId: -1 录所有源；>=0 只录指定源（老面板「随连接配置」语义）。
    // 成功返回录制路 id（>=0），失败返回 -1 并填 err。
    int start(const QString &formatId, const QString &backendId, const QString &endpoint,
              const QString &topic = QStringLiteral("/data"), QString *err = nullptr, int sourceId = -1);

    // 源字节旁路：把一个源收到的字节扇出到所有匹配的录制路（sourceId==-1 或 ==该源）。
    // 返回成功写入的路数；单路失败不阻断其它路与 pipeline.feed。
    int writeForSource(int sourceId, const QByteArray &payload, quint64 timeNs, QString *err = nullptr);

    // 写一条带通道与时间戳的消息（mcap 保留 channel/time；raw 忽略）。
    bool writeMessage(int id, const QByteArray &payload, quint64 timeNs, QString *err = nullptr);

    // 写原始字节（raw 保真；mcap 走默认通道）。
    bool writeBytes(int id, const QByteArray &data, QString *err = nullptr);

    // 停止并关闭一路录制。
    bool stop(int id, QString *err = nullptr);

    // 停止全部（DataEngineService 析构/测试清理用）。
    void stopAll();

    // data.record.list：所有录制路快照（老面板 updateLiveStatus 的录制段）。
    QVariantList list() const;

    // 可选录制格式/后端（供 UI 选择器）。每项 {id, displayName, description}。
    // 注册表查询封在模块内，消费方只依赖本契约头。
    QVariantList formatOptions() const;
    QVariantList backendOptions() const;

    // 只读元信息。
    const RecorderInfo *info(int id) const;

private:
    struct Entry;
    QHash<int, Entry *> m_entries;
    int m_nextId = 1;
};

// 对位 VSCode `createDecorator<Recorders>('recorders')`：领域模块自有服务。
inline constexpr instantiation::ServiceIdentifier<Recorders> kRecordersService{"recorders"};

} // namespace nextpilot::plotscope::rec

#pragma once

#include <QString>
#include "base/common/uri.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/log/common/fileLog.h"
#include "base/common/lifecycle.h"
#include <QStringList>
#include <QVector>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

// 进程级消息流：底部面板条（终端 / 输出 / 问题 / 调试控制台）的唯一数据源。
//
// 为什么需要它：在它之前，脚本 print/app.log 只写进控制台自己的 QPlainTextEdit，
// 状态栏失败提示只走 statusBar，二者互不可见——于是"输出""问题"这类面板即便
// 建出来也是空工作台，只能各自去偷别的视图的私有 widget。这里把消息收敛成纯数据
// （字符串 + 级别 + 时间戳），headless 与 GUI 共用、可订阅、可序列化。
//
// 铁律：**纯数据，不含 QWidget**（与 Workbench 同一约束）；实例归 Workbench，
// 不做全局单例，测试之间互不污染。环形缓冲上限见 kMaxMessages。
namespace nextpilot::plotscope::log {

// 对位 VSCode `LogLevel`（vs/platform/log/common/log.ts:32）：数值越大越严重；
// Off 关闭日志。用于日志门面的级别阈值判定（canLog，log.ts:60）。
enum class LogLevel
{
    Off = 0,
    Trace,
    Debug,
    Info,
    Warning,
    Error,
};

// 对位 VSCode `LoggerGroup`（vs/platform/log/common/log.ts:228）：logger 分组描述。
// 基准为 type 别名，两个只读字段；id / name。
struct LoggerGroup
{
    QString id;
    QString name;
};

// 对位 VSCode `ILoggerResource`（vs/platform/log/common/log.ts:285）：已注册 logger
// 的描述面。字段与基准逐名对位（resource / id 必填，其余可选）。
struct ILoggerResource
{
    foundation::URI resource;
    QString id;
    std::optional<QString> name;
    std::optional<LogLevel> logLevel;
    std::optional<bool> hidden;
    std::optional<QString> when;
    std::optional<QString> extensionId;
    std::optional<LoggerGroup> group;
};

// 级别字符串 ↔ 枚举：Message.level 沿用字符串（视图着色），门面方法按枚举记录。
// 对位基准级别的规范名（trace/debug/info/warning/error）。
QString levelName(LogLevel level);
LogLevel levelFromName(const QString &name);

// 面板消息条目。基准 log.ts 没有这层结构（它只有 LogLevel/ILogger/ILoggerResource，
// 消息文本由 ILogger.log(level, message) 直写），这条纯数据消息流是本仓承载；
// 基准 base/common/worker/webWorker.ts:87 另有同名 `Message`，是 web worker 消息，与本结构无关。
struct Message
{
    QString level;   // info / warn / error / debug（视图按级别过滤与着色）
    QString source;  // 产生方自报：脚本 / 外壳 / 调试 ...
    QString text;    // 正文（可能多行）
    QString locator; // 可点击定位：脚本为 "name:line"，其它留空
    qint64 ts = 0;   // epoch 毫秒
};

class LogService
{
public:
    // 上限 2000 条：足够覆盖一次长跑的脚本输出，又不至于让内存随运行时长无界增长。
    // 溢出时丢最旧的一条（环形缓冲），不做丢弃计数提示——面板另有截断提示。
    static constexpr int kMaxMessages = 2000;

    // 对位基准 LogService 构造时持有一个 ILogger；本仓默认挂写到 defaultLogFilePath()
    // 的 FileLogger，保证 flush() 恒有真实落盘语义。
    LogService();

    void append(const Message &message);
    void append(const QString &level, const QString &source, const QString &text, const QString &locator = QString());

    const QVector<Message> &all() const { return m_messages; }

    // 按级别过滤（空列表 = 全部）。问题面板取 {"warn","error"}。
    QVector<Message> filtered(const QStringList &levels) const;

    void clear() { m_messages.clear(); }
    int size() const { return m_messages.size(); }

    // 基准 ILogger 门面（log.ts:16/233）：级别阈值 + trace/debug/info/warn/error。
    // 门面方法把级别规范化为 levelName() 后写进同一条消息流（输出/问题/调试面板共用）。
    LogLevel getLevel() const { return m_level; }
    void setLevel(LogLevel level);

    // 对位基准 iconRegistry.ts:96 同类 Event 模式：订阅返回 IDisposable 撤销句柄。
    std::unique_ptr<base::IDisposable> onDidChangeLogLevel(std::function<void(LogLevel)> listener);

    bool canLog(LogLevel messageLevel) const;

    void trace(const QString &text, const QString &source = QStringLiteral("log"));
    void debug(const QString &text, const QString &source = QStringLiteral("log"));
    void info(const QString &text, const QString &source = QStringLiteral("log"));
    void warn(const QString &text, const QString &source = QStringLiteral("log"));
    void error(const QString &text, const QString &source = QStringLiteral("log"));

    // 对位基准 logService.ts:54-56 `flush(): void { this.logger.flush(); }`：
    // 门面把 flush 转发给底层 ILogger（FileLogger 真正落盘）。无 logger 时等价于
    // 基准 NullLogger.flush() 的空实现（非欠账）。
    void flush();

    // 注入底层 logger（对位基准 LogService 构造函数持有 `private readonly logger: ILogger`）。
    // 默认构造挂一个写默认路径的 FileLogger；测试可注入 NullLogger 或指向临时路径的 FileLogger。
    // 返回旧的 logger 供调用方接管生命周期。
    std::shared_ptr<ILogger> setLogger(std::shared_ptr<ILogger> logger);
    ILogger *logger() const { return m_logger.get(); }

private:
    QVector<Message> m_messages;
    LogLevel m_level = LogLevel::Info; // 对位 DEFAULT_LOG_LEVEL（log.ts:41）
    std::vector<std::pair<std::size_t, std::function<void(LogLevel)>>> m_listeners;
    std::size_t m_nextListenerId = 0;
    // 对位基准 LogService.logger（log.ts:14）：底层落盘接缝。门面 append 时同时喂它，
    // flush 转发它。共享指针便于 setLogger 归还所有权与测试替换。
    std::shared_ptr<ILogger> m_logger;
};

} // namespace nextpilot::plotscope::log

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::log::LogService> LogService{
    "logService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

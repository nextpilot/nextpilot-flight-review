#include "log/common/fileLog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

namespace nextpilot::plotscope::log {

QString defaultLogFilePath()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
        base = QDir::tempPath();
    return QDir(base).filePath(QStringLiteral("logs/plotscope.log"));
}

FileLogger::FileLogger(QString filePath) : m_filePath(std::move(filePath)) {}

FileLogger::~FileLogger()
{
    // 对位基准 FileLogger 生命周期结束前 delayer 会触发一次 flush；这里保证析构不丢缓冲。
    flush();
}

void FileLogger::log(const QString &level, const QString &message)
{
    // 对位基准 fileLog.ts:57-59 的格式：${timestamp} [${level}] ${message}\n。
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    m_buffer += ts;
    m_buffer += QStringLiteral(" [%1] ").arg(level);
    m_buffer += message;
    m_buffer += QLatin1Char('\n');
}

void FileLogger::flush()
{
    if (m_buffer.isEmpty())
        return; // 对位基准 fileLog.ts:35-37：buffer 为空直接返回。

    const QFileInfo fi(m_filePath);
    if (fi.absoluteDir().mkpath(fi.absolutePath()) == false && !fi.absoluteDir().exists())
        return; // 目录建不出来则放弃本次落盘（headless 下无写权限是合法降级）。

    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        return;
    QTextStream out(&file);
    out << m_buffer;
    out.flush();
    file.flush();
    m_buffer.clear();
}

} // namespace nextpilot::plotscope::log

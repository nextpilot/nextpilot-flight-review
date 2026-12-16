#include "workingCopyBackupService.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstdint>

namespace nextpilot::plotscope::workbench {

namespace {

// 对位基准 PREAMBLE_META_SEPARATOR=' ' / PREAMBLE_END_MARKER='\n'（workingCopyBackupService.ts:225-227）。
// 基准注释明确：分隔符选空格，是因为空格在 URI 中会被 toString() 转义（%20），故 preamble 内
// 资源段不含裸空格。本仓 resource 是裸路径（QFileDialog 返回值可含空格），createPreamble 时
// 需同样把空格转义，才能保证“第一个空格=分隔符”的解析约定成立。
constexpr char kPreambleSeparator = ' ';
constexpr char kPreambleEndMarker = '\n';

constexpr const char *kSpaceEscape = "%20";
QByteArray preambleResource(const QString &resource)
{
    // 对位 URI.toString() 的空格转义；其余字符本仓按裸路径原样承载。
    return QString(resource).replace(QLatin1Char(' '), QLatin1String(kSpaceEscape)).toUtf8();
}
QString unescapePreambleResource(const QByteArray &raw)
{
    return QString::fromUtf8(raw).replace(QLatin1String(kSpaceEscape), QStringLiteral(" "));
}
// 本仓 resource 用本地路径/自定义 scheme 字符串承载（无 VSCode URI 类型），scheme 提取同 uri.h：
// 第一个 ':' 之前为 scheme；无冒号按 "file" 处理（对位基准 Schemas.file）。
QString schemeOf(const QString &resource)
{
    const int colon = resource.indexOf(QLatin1Char(':'));
    return colon > 0 ? resource.left(colon) : QStringLiteral("file");
}

// 对位基准 base/common/hash.ts：numberHash(val,h)=((h<<5)-h+val)|0（h*31+val, 保留 int32）。
// JS 位运算结果是有符号 32 位；C++ 用 uint32_t 回绕后转 int32_t 复现同一数值。
qint32 numberHash(qint32 val, qint32 h)
{
    const quint32 wrapped = static_cast<quint32>(h) * 31u + static_cast<quint32>(val);
    return static_cast<qint32>(wrapped);
}

// 对位基准 stringHash(s,0)：初值 numberHash(149417,0)，逐 UTF-16 code unit 累进。
// QChar::unicode() 与 JS charCodeAt() 同为 UTF-16 code unit（0..65535 无符号）。
// 用 quint16 与 charCodeAt() 逐字一致（>=0x8000 的 code unit 不变负）。
qint32 stringHash(const QString &s)
{
    qint32 h = numberHash(149417, 0);
    for (int i = 0; i < s.size(); ++i)
        h = numberHash(static_cast<qint32>(static_cast<quint16>(s.at(i).unicode())), h);
    return h;
}

// 对位基准 hashString(str) = hash(str).toString(16)（有符号数按无符号 16 进制输出）。
QString hashString(const QString &str) { return QString::number(static_cast<quint32>(stringHash(str)), 16); }

} // namespace

WorkingCopyBackupService &WorkingCopyBackupService::instance()
{
    static WorkingCopyBackupService service;
    return service;
}

WorkingCopyBackupService::WorkingCopyBackupService() = default;

void WorkingCopyBackupService::setBackupHomeProvider(BackupHomeProvider provider)
{
    m_backupHomeProvider = std::move(provider);
}

QString WorkingCopyBackupService::backupWorkspaceHome() const
{
    return m_backupHomeProvider ? m_backupHomeProvider() : QString();
}

QString WorkingCopyBackupService::hashIdentifier(const IWorkingCopyIdentifier &identifier)
{
    // 对位基准 hashIdentifier（workingCopyBackupService.ts:645）：逐字移植基准字符串哈希。
    // typeId 非空 → typeIdHash = hashString(typeId) 作为 path 段 join 到 resource，再 hashPath；
    // typeId 空 → 直接 hashPath(resource)（向后兼容老备份）。
    // hashPath：file/untitled scheme 用 fsPath、其余用 toString——本仓 resource 以 QString 承载，
    // 二者都退化为 resource 字符串本身（语言差异，结果一致）。
    QString path = identifier.resource;
    if (!identifier.typeId.isEmpty())
    {
        const QString typeIdHash = hashString(identifier.typeId);
        path = path + QLatin1Char('/') + typeIdHash; // joinPath(resource, typeIdHash)
    }
    return hashString(path);
}

QString WorkingCopyBackupService::backupFilePath(const IWorkingCopyIdentifier &identifier) const
{
    // 对位基准 toBackupResource（:562）：joinPath(backupWorkspaceHome, resource.scheme, hashIdentifier)。
    const QString home = backupWorkspaceHome();
    if (home.isEmpty())
        return QString();
    return QDir(home).filePath(schemeOf(identifier.resource) + QLatin1Char('/') + hashIdentifier(identifier));
}

QByteArray WorkingCopyBackupService::createPreamble(const IWorkingCopyIdentifier &identifier)
{
    // 对位基准 createPreamble（:341）：`${resource}${SEP}${JSON.stringify({...meta, typeId})}${END}`，
    // SEP=' '、END='\n'（JSON 后直接接换行，无额外空格；常量见 :225-227）。
    QJsonObject meta;
    meta.insert(QStringLiteral("typeId"), identifier.typeId);
    const QByteArray metaJson = QJsonDocument(meta).toJson(QJsonDocument::Compact);
    QByteArray preamble = preambleResource(identifier.resource);
    preamble.append(kPreambleSeparator);
    preamble.append(metaJson);
    preamble.append(kPreambleEndMarker);
    return preamble;
}

bool WorkingCopyBackupService::backup(const IWorkingCopyIdentifier &identifier, const QByteArray &content,
                                      int versionId)
{
    (void)versionId; // C++ 备份文件内容即版本，无独立 versionId（对位基准可选参数）
    const QString path = backupFilePath(identifier);
    if (path.isEmpty())
        return false;
    QDir().mkpath(QFileInfo(path).absolutePath()); // 确保 scheme 子目录存在
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    // 对位基准 backup：preamble + content 一次写入（C++ 无原子 rename，Qt QFile 直接落盘）。
    const QByteArray payload = createPreamble(identifier) + content;
    return file.write(payload) == payload.size();
}

bool WorkingCopyBackupService::resolve(const IWorkingCopyIdentifier &identifier, IResolvedWorkingCopyBackup &out) const
{
    const QString path = backupFilePath(identifier);
    if (path.isEmpty())
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QByteArray raw = file.readAll();
    // 对位基准 resolve（:482）：找 '\n' 结束符；缺失视为文件损坏（崩溃写入中断），返回 undefined。
    const int end = raw.indexOf(kPreambleEndMarker);
    if (end < 0)
        return false;
    const QByteArray preamble = raw.left(end);
    const int sep = preamble.indexOf(kPreambleSeparator);
    if (sep < 0)
        return false;
    out.meta = preamble.mid(sep + 1); // JSON{meta,typeId}
    out.value = raw.mid(end + 1);     // 去掉 preamble 的原始内容
    return true;
}

bool WorkingCopyBackupService::hasBackupSync(const IWorkingCopyIdentifier &identifier, int versionId) const
{
    (void)versionId;
    const QString path = backupFilePath(identifier);
    return !path.isEmpty() && QFileInfo::exists(path);
}

QVector<IWorkingCopyIdentifier> WorkingCopyBackupService::getBackups() const
{
    QVector<IWorkingCopyIdentifier> result;
    const QString home = backupWorkspaceHome();
    if (home.isEmpty())
        return result;
    // 对位基准 getBackups（:411）：遍历 <home>/<scheme>/* 备份文件，读 preamble 解析 identifier。
    QDir homeDir(home);
    for (const QString &schemeDir : homeDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
    {
        QDir dir(homeDir.filePath(schemeDir));
        for (const QString &name : dir.entryList(QDir::Files))
        {
            QFile file(dir.filePath(name));
            if (!file.open(QIODevice::ReadOnly))
                continue;
            const QByteArray raw = file.readAll();
            const int end = raw.indexOf(kPreambleEndMarker);
            const int sep = end > 0 ? raw.left(end).indexOf(kPreambleSeparator) : -1;
            if (sep <= 0)
                continue; // preamble 损坏，跳过（对位基准 coalesce 丢弃 undefined）
            IWorkingCopyIdentifier id;
            id.resource = unescapePreambleResource(raw.left(sep));
            const QJsonObject meta = QJsonDocument::fromJson(raw.mid(sep + 1, end - sep - 1)).object();
            id.typeId = meta.value(QStringLiteral("typeId")).toString();
            result.append(id);
        }
    }
    return result;
}

bool WorkingCopyBackupService::discardBackup(const IWorkingCopyIdentifier &identifier)
{
    const QString path = backupFilePath(identifier);
    return !path.isEmpty() && QFile::exists(path) && QFile::remove(path);
}

bool WorkingCopyBackupService::discardBackups(const QVector<IWorkingCopyIdentifier> &except)
{
    // 对位基准 discardBackups（:345）：except 非空时保留这些，否则清空。
    for (const IWorkingCopyIdentifier &id : getBackups())
    {
        bool keep = false;
        for (const IWorkingCopyIdentifier &e : except)
            if (e == id)
            {
                keep = true;
                break;
            }
        if (!keep)
            discardBackup(id);
    }
    return true;
}

} // namespace nextpilot::plotscope::workbench

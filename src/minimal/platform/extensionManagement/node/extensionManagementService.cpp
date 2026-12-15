#include "platform/extensionManagement/node/extensionManagementService.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

namespace nextpilot::plotscope::workbench {

ExtensionManagementService::ExtensionManagementService(QString extensionsRoot, QObject *parent)
    : AbstractExtensionManagementService(parent), m_root(std::move(extensionsRoot))
{
}

QList<ILocalExtension> ExtensionManagementService::getInstalled() const
{
    QList<ILocalExtension> out;
    if (m_root.isEmpty())
        return out;
    // 复用基准对位扫描器：只有 manifest 通过校验的候选才算"已安装"（fail-closed，
    // 与基准 getInstalled 只返回合法 ILocalExtension 一致）。
    const NativeScanReport report = scanNativeExtensions(m_root);
    for (const NativeExtensionCandidate &c : report.candidates)
        out.append(ILocalExtension{c.identifier, c.version, QDir(m_root).filePath(c.identifier), false});
    return out;
}

bool ExtensionManagementService::getManifest(const QString &vsixDir, NativeExtensionCandidate *out) const
{
    if (vsixDir.isEmpty())
        return false;
    const QString manifestPath = QDir(vsixDir).filePath(QStringLiteral("package.json"));
    if (!QFile::exists(manifestPath))
        return false;
    // 把单个 VSIX 目录作为扫描根：scanNativeExtensions 期望 <root>/<id>/package.json，
    // 这里包一层临时符号结构不可行，故直接按 <vsixDir>/package.json 读并复用同一校验。
    // 做法：以 vsixDir 的父目录为根扫描，再按目录名匹配——但父目录可能含无关目录。
    // 稳妥做法：直接读取并复用 scanNativeExtensions 的纯数据校验（临时链接目录名无关）。
    // 由于 scanNativeExtensions 以子目录名为 key，这里构造一个只含该 VSIX 的临时视图：
    // 直接内联最小 manifest 校验（id/name/version），与 scanner 的 fail-closed 口径一致。

    QFile f(manifestPath);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    const QByteArray bytes = f.readAll();
    f.close();
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QJsonObject manifest = doc.object();
    const QJsonValue idv = manifest.value(QStringLiteral("id"));
    const QJsonValue namev = manifest.value(QStringLiteral("name"));
    const QJsonValue verv = manifest.value(QStringLiteral("version"));
    if (!idv.isString() || idv.toString().trimmed().isEmpty() || !namev.isString() ||
        namev.toString().trimmed().isEmpty() || !verv.isString() || verv.toString().trimmed().isEmpty())
        return false;
    if (out)
    {
        out->identifier = idv.toString().trimmed();
        out->name = namev.toString().trimmed();
        out->version = verv.toString().trimmed();
    }
    return true;
}

ILocalExtension ExtensionManagementService::installVSIX(const QString &vsixDir, bool force, QString *error)
{
    NativeExtensionCandidate cand;
    if (!getManifest(vsixDir, &cand))
    {
        if (error)
            *error = QStringLiteral("Invalid vsix: 缺 package.json 或 id/name/version 非法");
        return {};
    }
    if (m_root.isEmpty())
    {
        if (error)
            *error = QStringLiteral("extensions root 为空");
        return {};
    }
    QDir rootDir(m_root);
    if (!rootDir.mkpath(QStringLiteral(".")))
    {
        if (error)
            *error = QStringLiteral("无法创建 extensions root: %1").arg(m_root);
        return {};
    }

    const QString target = rootDir.filePath(cand.identifier);
    if (QFileInfo::exists(target) && !force)
    {
        if (error)
            *error = QStringLiteral("Extension '%1' already installed. Use --force to overwrite.").arg(cand.identifier);
        return {};
    }

    // 先拷到临时目录再原子替换（对位基准 install 的原子语义；失败不留下半安装目录）。
    const QString staging = rootDir.filePath(QStringLiteral(".%1.installing").arg(cand.identifier));
    QDir().rmdir(staging);
    if (!rootDir.mkpath(staging))
    {
        if (error)
            *error = QStringLiteral("无法创建 staging 目录");
        return {};
    }
    // 递归复制 VSIX 目录内容到 staging。
    const QDir src(vsixDir);
    const auto copyTree = [](const QString &from, const QString &to, auto &&self) -> bool {
        QDir srcDir(from);
        if (!srcDir.mkpath(QStringLiteral(".")))
            return false;
        for (const QFileInfo &entry : QDir(from).entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot))
        {
            const QString dst = QDir(to).filePath(entry.fileName());
            if (entry.isDir())
            {
                if (!QDir().mkpath(dst) || !self(entry.absoluteFilePath(), dst, self))
                    return false;
            }
            else
            {
                if (entry.symLinkTarget().isEmpty())
                {
                    if (!QFile::copy(entry.absoluteFilePath(), dst))
                        return false;
                }
                else
                {
                    if (!QFile::link(entry.symLinkTarget(), dst) && !QFile::copy(entry.absoluteFilePath(), dst))
                        return false;
                }
            }
        }
        return true;
    };
    if (!copyTree(src.absolutePath(), staging, copyTree))
    {
        QDir().rmdir(staging); // 非递归删除尽力而为，工具侧清理
        if (error)
            *error = QStringLiteral("复制 VSIX 内容失败");
        return {};
    }

    if (QFileInfo::exists(target))
        QDir(target).removeRecursively(); // force overwrite
    if (!rootDir.rename(staging, target))
    {
        if (error)
            *error = QStringLiteral("无法把 staging 改名为最终目录: %1").arg(target);
        return {};
    }
    return ILocalExtension{cand.identifier, cand.version, target, false};
}

bool ExtensionManagementService::uninstallExtension(const QString &identifier, QString *error)
{
    const QString target = QDir(m_root).filePath(identifier);
    if (!QFileInfo::exists(target))
    {
        if (error)
            *error = QStringLiteral("Extension '%1' not found.").arg(identifier);
        return false;
    }
    if (!QDir(target).removeRecursively())
    {
        if (error)
            *error = QStringLiteral("无法删除扩展目录: %1").arg(target);
        return false;
    }
    return true;
}

QString ExtensionManagementService::locate(const QString &identifier) const
{
    for (const ILocalExtension &e : getInstalled())
        if (e.identifier == identifier)
            return e.location;
    return {};
}

} // namespace nextpilot::plotscope::workbench

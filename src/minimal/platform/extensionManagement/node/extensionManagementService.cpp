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
    // 单目录 manifest 读取归扫描器（对位基准 scanExtensionManifest）；本层只负责把
    // 「装之前先知道装的是什么」这件事接到安装编排上。
    return scanNativeExtensionManifest(vsixDir, out);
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

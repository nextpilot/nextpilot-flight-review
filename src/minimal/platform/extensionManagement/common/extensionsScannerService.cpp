#include "platform/extensionManagement/common/extensionsScannerService.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QLibrary>
#include <QRegularExpression>
#include <QSet>
#include <QSharedPointer>

#include <cstring>

namespace nextpilot::plotscope::workbench {
namespace {

// 严格 SemVer：MAJOR.MINOR.PATCH，纯数字，禁止前导零。
const QRegularExpression &semVerRegex()
{
    static const QRegularExpression re(QStringLiteral("^(0|[1-9]\\d*)\\.(0|[1-9]\\d*)\\.(0|[1-9]\\d*)$"));
    return re;
}

// 判断 candidate 是否仍在 canonicalRoot 内：candidate 先 canonical（解析符号链接与 ..），
// 再要求等于根或以 "根/" 开头。canonical 失败（文件不存在/不可解析）视为越界。
bool isInsideRoot(const QString &candidatePath, const QString &canonicalRoot)
{
    const QString canonical = QFileInfo(candidatePath).canonicalFilePath();
    if (canonical.isEmpty())
        return false;
    if (canonical == canonicalRoot)
        return true;
    return canonical.startsWith(canonicalRoot + QLatin1Char('/'));
}

QStringList readActivationEvents(const QJsonObject &manifest)
{
    QStringList out;
    const QJsonValue v = manifest.value(QStringLiteral("activationEvents"));
    if (!v.isArray())
        return out;
    for (const QJsonValue &item : v.toArray())
        if (item.isString() && !item.toString().isEmpty())
            out.append(item.toString());
    return out;
}

bool isKnownRole(const QString &role)
{
    for (const char *known : kNativeRoles)
        if (role == QLatin1String(known))
            return true;
    return false;
}

// ${os}-${arch} 占位符解析。宿主按本机 os/arch 替换；token 不在冻结矩阵内时
// 返回空串（调用方 fail-closed 记 issue），绝不把未解析的 ${os} 原样传下去。
QString resolvePlatformToken(const QString &raw, bool *ok)
{
    *ok = true;
#if defined(Q_OS_WIN)
    const QString os = QStringLiteral("windows");
#elif defined(Q_OS_MAC)
    const QString os = QStringLiteral("darwin");
#else
    const QString os = QStringLiteral("linux");
#endif
#if defined(Q_PROCESSOR_X86_64)
    const QString arch = QStringLiteral("x86_64");
#elif defined(Q_PROCESSOR_ARM_64)
    const QString arch = QStringLiteral("aarch64");
#else
    *ok = false; // 本机架构不在冻结 token 表内
    return raw;
#endif
    bool osKnown = false;
    for (const char *t : kPlatformOsTokens)
        if (os == QLatin1String(t))
            osKnown = true;
    bool archKnown = false;
    for (const char *t : kPlatformArchTokens)
        if (arch == QLatin1String(t))
            archKnown = true;
    if (!osKnown || !archKnown)
    {
        *ok = false;
        return raw;
    }
    QString out = raw;
    out.replace(QStringLiteral("${os}"), os);
    out.replace(QStringLiteral("${arch}"), arch);
    // 仍残留任意未解析占位符（含 ${toolchain} 等矩阵外 token）= fail-closed。
    // 必须检测 "${" 而非枚举 ${os}/${arch}，否则坏 token 原样落成字面路径被放行
    // （字面目录存在时绕过校验且诊断误报"库不存在"）。
    if (out.contains(QStringLiteral("${")))
    {
        *ok = false;
        return raw;
    }
    return out;
}

} // namespace

NativeScanReport scanNativeExtensions(const QString &root)
{
    NativeScanReport report;
    if (root.isEmpty())
        return report;

    QDir rootDir(root);
    if (!rootDir.exists())
        return report; // 空根 / 不存在都合法：零扩展底座

    const QString canonicalRoot = QFileInfo(rootDir.absolutePath()).canonicalFilePath();
    if (canonicalRoot.isEmpty())
    {
        report.issues.append(ParseIssue{QStringLiteral("root"), QStringLiteral("扩展根无法规范化: %1").arg(root)});
        return report;
    }

    QStringList seenIds; // 重复 id：先到者保留，后到者记 issue 跳过
    const QFileInfoList entries = rootDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable, QDir::Name);
    for (const QFileInfo &dirInfo : entries)
    {
        const QString manifestPath = dirInfo.absoluteFilePath() + QStringLiteral("/package.json");
        if (!QFile::exists(manifestPath))
            continue; // 非扩展目录，跳过
        report.scannedDirs.append(dirInfo.absoluteFilePath());
        const QString dirKey = dirInfo.fileName();

        QFile f(manifestPath);
        if (!f.open(QIODevice::ReadOnly))
        {
            report.issues.append(ParseIssue{dirKey, QStringLiteral("package.json 打不开")});
            continue;
        }
        // manifest 大小有界（防御性上限，防止超大文件耗尽内存）。
        constexpr qint64 kManifestMaxBytes = 1LL * 1024 * 1024;
        if (f.size() > kManifestMaxBytes)
        {
            f.close();
            report.issues.append(ParseIssue{dirKey, QStringLiteral("package.json 过大 (>1MB)，跳过")});
            continue;
        }
        const QByteArray bytes = f.readAll();
        f.close();

        QJsonParseError perr;
        const QJsonDocument doc = QJsonDocument::fromJson(bytes, &perr);
        if (perr.error != QJsonParseError::NoError || !doc.isObject())
        {
            report.issues.append(ParseIssue{dirKey, QStringLiteral("package.json 非法: %1").arg(perr.errorString())});
            continue;
        }
        const QJsonObject manifest = doc.object();

        // ---- id ----
        const QJsonValue idv = manifest.value(QStringLiteral("id"));
        if (!idv.isString() || idv.toString().trimmed().isEmpty())
        {
            report.issues.append(ParseIssue{dirKey + QStringLiteral(".id"), QStringLiteral("缺 id，跳过")});
            continue;
        }
        const QString id = idv.toString().trimmed();
        // 注意：此处只查重、不登记；seenIds 在候选完全通过校验后才追加，
        // 否则被跳过的坏扩展会占住 id，导致后面合法的同 id 扩展被误判重复（双输）。

        // ---- name ----
        const QJsonValue namev = manifest.value(QStringLiteral("name"));
        if (!namev.isString() || namev.toString().trimmed().isEmpty())
        {
            report.issues.append(ParseIssue{dirKey + QStringLiteral(".name"), QStringLiteral("缺 name，跳过")});
            continue;
        }

        // ---- version：严格 SemVer ----
        const QJsonValue verv = manifest.value(QStringLiteral("version"));
        if (!verv.isString() || verv.toString().trimmed().isEmpty())
        {
            report.issues.append(ParseIssue{dirKey + QStringLiteral(".version"), QStringLiteral("缺 version，跳过")});
            continue;
        }
        const QString version = verv.toString().trimmed();
        if (!semVerRegex().match(version).hasMatch())
        {
            report.issues.append(
                ParseIssue{dirKey + QStringLiteral(".version"),
                           QStringLiteral("version 非严格 SemVer(MAJOR.MINOR.PATCH): %1").arg(version)});
            continue;
        }

        NativeExtensionCandidate candidate;
        candidate.identifier = id;
        candidate.name = namev.toString().trimmed();
        candidate.version = version;
        candidate.activationEvents = readActivationEvents(manifest);

        // ---- main：唯一入口路径（可选）----
        const QJsonValue mainv = manifest.value(QStringLiteral("main"));
        if (!mainv.isUndefined())
        {
            if (!mainv.isString() || mainv.toString().trimmed().isEmpty())
            {
                report.issues.append(
                    ParseIssue{dirKey + QStringLiteral(".main"), QStringLiteral("main 非空字符串，跳过")});
                continue;
            }
            bool tokenOk = true;
            const QString mainRaw = resolvePlatformToken(mainv.toString().trimmed(), &tokenOk);
            if (!tokenOk)
            {
                report.issues.append(
                    ParseIssue{dirKey + QStringLiteral(".main"),
                               QStringLiteral("main 含矩阵外 ${os}-${arch} token: %1").arg(mainv.toString())});
                continue;
            }
            QString mainPath = mainRaw;
            if (QDir::isRelativePath(mainRaw))
                mainPath = dirInfo.absoluteFilePath() + QLatin1Char('/') + mainRaw;
            else
                mainPath = QDir::cleanPath(mainRaw);
            if (!QFileInfo::exists(mainPath) || !isInsideRoot(mainPath, canonicalRoot))
            {
                report.issues.append(ParseIssue{dirKey + QStringLiteral(".main"),
                                                QStringLiteral("库不存在或越出扩展根: %1").arg(mainRaw)});
                continue;
            }
            candidate.mainFilePath = QFileInfo(mainPath).canonicalFilePath();
        }

        // ---- contributes：可选，交给 parseManifestContributes() ----
        const QJsonValue contribv = manifest.value(QStringLiteral("contributes"));
        if (!contribv.isUndefined())
        {
            if (!contribv.isObject())
            {
                report.issues.append(
                    ParseIssue{dirKey + QStringLiteral(".contributes"), QStringLiteral("contributes 非对象，跳过")});
                continue;
            }
            ParseResult parsed = parseManifestContributes(contribv.toObject(), id);
            for (const ParseIssue &issue : parsed.issues)
                report.issues.append(
                    ParseIssue{dirKey + QStringLiteral(".contributes.") + issue.keyPath, issue.message});
            candidate.contributes = parsed.doc;
            candidate.rawContributions = parsed.rawContributions;
        }

        // ---- capabilities.native：可选 ----
        const QJsonValue capv = manifest.value(QStringLiteral("capabilities"));
        if (!capv.isUndefined())
        {
            if (!capv.isObject())
            {
                report.issues.append(
                    ParseIssue{dirKey + QStringLiteral(".capabilities"), QStringLiteral("capabilities 非对象，跳过")});
                continue;
            }
            const QJsonValue natv = capv.toObject().value(QStringLiteral("native"));
            if (!natv.isUndefined())
            {
                if (!natv.isObject())
                {
                    report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native"),
                                                    QStringLiteral("capabilities.native 非对象，跳过")});
                    continue;
                }
                const QJsonObject nat = natv.toObject();

                // abi：逐字等于 ps.native.v1。
                const QJsonValue abiv = nat.value(QStringLiteral("abi"));
                if (!abiv.isString() || abiv.toString() != QLatin1String(kNativeAbiName))
                {
                    report.issues.append(ParseIssue{
                        dirKey + QStringLiteral(".capabilities.native.abi"),
                        QStringLiteral("abi 不支持（期望 %1）: %2")
                            .arg(QLatin1String(kNativeAbiName), abiv.isString() ? abiv.toString() : QString())});
                    continue;
                }

                // providers：非空数组，每项 {id, role}；id 独立于扩展 id。
                const QJsonValue provsv = nat.value(QStringLiteral("providers"));
                if (!provsv.isArray())
                {
                    report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native.providers"),
                                                    QStringLiteral("providers 非数组，跳过")});
                    continue;
                }
                QList<NativeProviderDecl> providers;
                QStringList seenProviderIds; // providers[] 内 id 去重（重复 {id,role} 会导致重复匹配/重复 probe）
                bool providersOk = true;
                for (const QJsonValue &pv : provsv.toArray())
                {
                    if (!pv.isObject())
                    {
                        providersOk = false;
                        report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native.providers"),
                                                        QStringLiteral("providers 条目非对象，跳过")});
                        break;
                    }
                    const QJsonObject po = pv.toObject();
                    const QString pid = po.value(QStringLiteral("id")).toString().trimmed();
                    const QString prole = po.value(QStringLiteral("role")).toString().trimmed();
                    if (pid.isEmpty())
                    {
                        providersOk = false;
                        report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native.providers"),
                                                        QStringLiteral("provider 缺 id，跳过")});
                        break;
                    }
                    if (pid == id)
                    {
                        providersOk = false;
                        report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native.providers"),
                                                        QStringLiteral("provider id 不得与扩展 id 相同: %1").arg(pid)});
                        break;
                    }
                    if (seenProviderIds.contains(pid))
                    {
                        providersOk = false;
                        report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native.providers"),
                                                        QStringLiteral("provider id 重复: %1").arg(pid)});
                        break;
                    }
                    if (!isKnownRole(prole))
                    {
                        providersOk = false;
                        report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native.providers"),
                                                        QStringLiteral("未知角色: %1，跳过").arg(prole)});
                        break;
                    }
                    seenProviderIds.append(pid);
                    providers.append(NativeProviderDecl{pid, prole});
                }
                if (!providersOk || providers.isEmpty())
                    continue;

                // 纯声明扩展不允许带 capabilities.native（声明了原生能力就必须有入口库）。
                if (candidate.mainFilePath.isEmpty())
                {
                    report.issues.append(ParseIssue{dirKey + QStringLiteral(".capabilities.native"),
                                                    QStringLiteral("声明了 capabilities.native 但缺 main，跳过")});
                    continue;
                }

                candidate.hasNative = true;
                candidate.native.abi = abiv.toString();
                candidate.native.providers = providers;
            }
        }

        // 重复 id 判定后置：只有完全通过校验的候选才登记 id（先到者保留）。
        if (seenIds.contains(id))
        {
            report.issues.append(
                ParseIssue{dirKey + QStringLiteral(".id"), QStringLiteral("重复 id %1，跳过后者").arg(id)});
            continue;
        }
        seenIds.append(id);

        report.candidates.append(candidate);
    }
    return report;
}

namespace {

// 库常驻注册表：QLibrary 实例永不析构（析构才触发 unload，不析构即事实禁 dlclose）。
// 有意泄漏的单例惯用法：函数内 static 会在进程退出时经 __cxa_atexit 析构并触发
// dlclose，因此必须绕过退出析构——new 出去永不 delete。
// 进程生命周期内存活是冻结契约，不是泄漏。
QList<QSharedPointer<QLibrary>> &residentLibraries()
{
    static QList<QSharedPointer<QLibrary>> &libs = *new QList<QSharedPointer<QLibrary>>;
    return libs;
}

// ---- 外部 vtable 数据的安全读取边界（坏库不得挂死工作台）----
// next 链与 roles 数组完全来自外部 .so，可能成环/缺 NULL 结尾：
//   - 链遍历上限 kMaxChainNodes，配合已访问集合判环；
//   - roles 数组上限 kMaxRoles；C 字符串读取一律带长度上限（strnlen/strncmp）。
// 彻底防住恶意指针只能靠独立进程，但"坏数据 fail-closed"边界先在进程内做到。
constexpr int kMaxChainNodes = 64;
constexpr int kMaxRoles = 32;
constexpr int kMaxAbiChars = 64;
constexpr int kMaxIdChars = 128;

// abi 逐字比对（带长度上限：缺 NUL 结尾的字符串不会越界读出界外）。
bool abiEquals(const char *abi) { return abi && std::strncmp(abi, PS_NATIVE_ABI_NAME, kMaxAbiChars) == 0; }

// 有界长度（strnlen 是 POSIX 而非 C++ 标准，自带实现）。
int boundedLen(const char *s, int max)
{
    for (int i = 0; i < max; ++i)
        if (s[i] == '\0')
            return i;
    return max;
}

QString boundedId(const char *id)
{
    if (!id)
        return QString();
    return QString::fromUtf8(id, boundedLen(id, kMaxIdChars));
}

// 有界 C 字符串与 QString 比较：不调用 strlen，缺 NUL 结尾也只读到 max 为止。
bool boundedEquals(const char *s, const QString &target)
{
    return s && QString::fromUtf8(s, boundedLen(s, kMaxIdChars)) == target;
}

// vtable 结点的 roles 数组（NULL 结尾）是否包含 role；带条数上限。
// 注意：不能用 QLatin1String(node->roles[i])，其构造隐含 strlen 会无界读。
bool nodeHasRole(const ps_native_vtable_v1 *node, const QString &role)
{
    if (!node->roles)
        return false;
    for (int i = 0; i < kMaxRoles && node->roles[i]; ++i)
        if (boundedEquals(node->roles[i], role))
            return true;
    return false;
}

// 收集并校验整条 vtable 链（安全遍历的唯一入口）：
//   1. 步数上限 + 已访问集合，环/超长链直接 fail-closed；
//   2. 每个结点先读 struct_size（唯一允许在最前读的字段），确认下限后才读
//      abi/provider_id/roles/next，避免"只有 struct_size 的截断 vtable"越界读。
bool collectChain(const ps_native_vtable_v1 *head, QList<const ps_native_vtable_v1 *> &nodes, QString &error)
{
    QSet<const void *> visited;
    for (const ps_native_vtable_v1 *node = head; node; node = node->next)
    {
        if (visited.contains(node))
        {
            error = QStringLiteral("vtable 链成环（外部数据非法）");
            return false;
        }
        visited.insert(node);
        if (nodes.size() >= kMaxChainNodes)
        {
            error = QStringLiteral("vtable 链过长（>%1 结点，疑似成环）").arg(kMaxChainNodes);
            return false;
        }
        // 先验 struct_size，再读其余字段——顺序不可颠倒（截断 vtable 防越界）。
        if (node->struct_size < sizeof(ps_native_vtable_v1))
        {
            error = QStringLiteral("struct_size 过小: %1 < %2").arg(node->struct_size).arg(sizeof(ps_native_vtable_v1));
            return false;
        }
        if (!abiEquals(node->abi))
        {
            error = QStringLiteral("abi 不匹配（期望 %1）").arg(QLatin1String(PS_NATIVE_ABI_NAME));
            return false;
        }
        nodes.append(node);
    }
    return true;
}

} // namespace

NativeLoadResult loadNativeProvider(const QString &libraryPath, const QList<NativeProviderDecl> &expectedProviders)
{
    NativeLoadResult result;
    if (libraryPath.isEmpty() || expectedProviders.isEmpty())
    {
        result.error = QStringLiteral("加载参数为空");
        return result;
    }

    auto lib = QSharedPointer<QLibrary>::create(libraryPath);
    if (!lib->load())
    {
        result.error = QStringLiteral("库加载失败: %1").arg(lib->errorString());
        return result;
    }
    residentLibraries().append(lib); // 常驻：无论成败，已加载的库永不卸载

    auto factory = reinterpret_cast<ps_native_create_fn>(lib->resolve(kNativeCreateSymbol));
    if (!factory)
    {
        result.error =
            QStringLiteral("缺少工厂符号 %1: %2").arg(QLatin1String(kNativeCreateSymbol), lib->errorString());
        return result;
    }

    const ps_native_vtable_v1 *head = factory();
    if (!head)
    {
        result.error = QStringLiteral("工厂返回空");
        return result;
    }

    // 链收集 + 每结点 struct_size/abi 校验（带环检测，一次遍历完成原校验 1/2）。
    QList<const ps_native_vtable_v1 *> nodes;
    if (!collectChain(head, nodes, result.error))
        return result;

    // manifest providers[] 与链上 (id, role) 匹配，多缺都 fail-closed。
    QList<const ps_native_vtable_v1 *> matched;
    for (const NativeProviderDecl &decl : expectedProviders)
    {
        const ps_native_vtable_v1 *hit = nullptr;
        for (const ps_native_vtable_v1 *node : nodes)
        {
            if (node->provider_id && boundedId(node->provider_id) == decl.id && nodeHasRole(node, decl.role))
            {
                hit = node;
                break;
            }
        }
        if (!hit)
        {
            result.error = QStringLiteral("vtable 链上找不到 provider(id=%1, role=%2)").arg(decl.id, decl.role);
            return result;
        }
        matched.append(hit);
    }
    for (const ps_native_vtable_v1 *node : nodes)
    {
        bool declared = false;
        const QString nodeId = boundedId(node->provider_id);
        for (const NativeProviderDecl &decl : expectedProviders)
            if (!nodeId.isEmpty() && nodeId == decl.id)
                declared = true;
        if (!declared)
        {
            result.error = QStringLiteral("vtable 有 manifest 未声明的 provider: %1").arg(nodeId);
            return result;
        }
    }

    // probe 自检（v1 唯一槽位，必须存在且返回 0）。
    for (int i = 0; i < expectedProviders.size(); ++i)
    {
        const ps_native_vtable_v1 *node = matched[i];
        if (!node->probe)
        {
            result.error = QStringLiteral("provider %1 缺 probe 槽位").arg(boundedId(node->provider_id));
            return result;
        }
        const int32_t code = node->probe(node->instance);
        if (code != 0)
        {
            result.error = QStringLiteral("provider %1 probe 自检失败: %2").arg(boundedId(node->provider_id)).arg(code);
            return result;
        }
        result.providers.append(NativeProvider{node, expectedProviders[i].id});
    }
    return result;
}

bool scanNativeExtensionManifest(const QString &extensionDir, NativeExtensionCandidate *out)
{
    if (extensionDir.isEmpty())
        return false;
    const QString manifestPath = QDir(extensionDir).filePath(QStringLiteral("package.json"));
    if (!QFile::exists(manifestPath))
        return false;
    // 安装前置只读身份三项：安装要落 <root>/<id>，装之前必须知道 id/name/version；
    // capabilities / contributes / 平台占位符等完整校验留给 scanNativeExtensions。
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

} // namespace nextpilot::plotscope::workbench

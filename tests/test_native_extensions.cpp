// 原生外部扩展验收：扫描 / 校验 / 加载 / 无工厂激活。
// 覆盖冻结契约的全部 fail-closed 分支：
//   空目录、坏 manifest、严格 SemVer、路径越界、矩阵外 token、
//   重复 id（先到者保留）、abi 不匹配、未知角色、provider id 冲突、
//   缺失工厂符号、providers 与 vtable 链不匹配、无工厂纯声明扩展激活。
#include "platform/extensionManagement/common/extensionsScannerService.h"   // 扫描/加载契约
#include "workbench/services/extensions/browser/extensionsScannerService.h" // 宿主侧 provider 占位贡献
#include "platform/extensionManagement/common/extensionManagementCLI.h"
#include "platform/extensionManagement/node/extensionManagementService.h"
#include "platform/instantiation/common/instantiationService.h"
#include "workbench/services/extensions/common/extensionsRegistry.h"
#include "workbench/services/extensions/browser/extensionService.h"
#include "platform/extensions/common/extensions.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include <cstdio>
#include <cstdlib>

#include "doctest_compat.h"

#ifndef PS_FIXTURE_SAMPLE_LIB
#error "需要 PS_FIXTURE_SAMPLE_LIB（native parser fixture 库路径）"
#endif
#ifndef PS_FIXTURE_NOSYM_LIB
#error "需要 PS_FIXTURE_NOSYM_LIB（缺符号 fixture 库路径）"
#endif
#ifndef PS_FIXTURE_CYCLE_LIB
#error "需要 PS_FIXTURE_CYCLE_LIB（vtable 自环 fixture 库路径）"
#endif
#ifndef PS_NATIVE_EXT_SAMPLE_DIR
#error "需要 PS_NATIVE_EXT_SAMPLE_DIR（checked-in 示例 manifest 目录）"
#endif

namespace {

using namespace nextpilot::plotscope;
using nextpilot::plotscope::workbench::NativeScanReport;

// 本机平台目录（与扫描器 resolvePlatformToken 同一套构建矩阵判定）。
QString platformSubdir()
{
#if defined(Q_OS_WIN)
    const char *os = "windows";
#elif defined(Q_OS_MAC)
    const char *os = "darwin";
#else
    const char *os = "linux";
#endif
#if defined(Q_PROCESSOR_X86_64)
    const char *arch = "x86_64";
#elif defined(Q_PROCESSOR_ARM_64)
    const char *arch = "aarch64";
#else
    return QString(); // 本机不在冻结矩阵内（扫描器会 fail-closed，测试不装配 native 用例）
#endif
    return QStringLiteral("%1-%2").arg(QLatin1String(os), QLatin1String(arch));
}

bool writeFile(const QString &path, const QString &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return f.write(content.toUtf8()) >= 0;
}

bool copyDir(const QString &src, const QString &dst)
{
    QDir().mkpath(dst);
    const QFileInfoList entries = QDir(src).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &e : entries)
    {
        if (e.isDir())
        {
            if (!copyDir(e.absoluteFilePath(), dst + QLatin1Char('/') + e.fileName()))
                return false;
        }
        else if (!QFile::copy(e.absoluteFilePath(), dst + QLatin1Char('/') + e.fileName()))
        {
            return false;
        }
    }
    return true;
}

// 统计 issue keyPath 里含子串的条数。
int countIssue(const NativeScanReport &report, const QString &fragment)
{
    int n = 0;
    for (const auto &issue : report.issues)
        if (issue.keyPath.contains(fragment) || issue.message.contains(fragment))
            ++n;
    return n;
}

QString manifestWithMain(const QString &id, const QString &mainField)
{
    return QStringLiteral("{\"id\":\"%1\",\"name\":\"n\",\"version\":\"1.0.0\",\"main\":\"%2\"}").arg(id, mainField);
}

void testEmptyRoots()
{
    const NativeScanReport missing = workbench::scanNativeExtensions(QStringLiteral("/nonexistent/ext-root"));
    CHECK(missing.candidates.isEmpty() && missing.issues.isEmpty());
    QTemporaryDir tmp;
    const NativeScanReport empty = workbench::scanNativeExtensions(tmp.path());
    CHECK(empty.candidates.isEmpty() && empty.issues.isEmpty());
}

// checked-in 两个示例扩展装配进临时根：纯声明 + native（库按本机平台目录落位，
// 文件名取 fixture 产物实际名字——产物已统一为 lib*.so，与 manifest 一致）。
void assembleSampleRoot(const QString &root)
{
    CHECK(copyDir(QStringLiteral(PS_NATIVE_EXT_SAMPLE_DIR) + QStringLiteral("/declarative.acme"),
                  root + QStringLiteral("/acme.demo")));
    CHECK(copyDir(QStringLiteral(PS_NATIVE_EXT_SAMPLE_DIR) + QStringLiteral("/native.sample"),
                  root + QStringLiteral("/sample.native")));
    const QString subdir = platformSubdir();
    CHECK(!subdir.isEmpty());
    const QString binDir = root + QStringLiteral("/sample.native/bin/") + subdir;
    QDir().mkpath(binDir);
    const QString fixtureName = QFileInfo(QString(PS_FIXTURE_SAMPLE_LIB)).fileName();
    CHECK(fixtureName == QStringLiteral("libps_fixture_native_sample.so"));
    CHECK(QFile::copy(QStringLiteral(PS_FIXTURE_SAMPLE_LIB), binDir + QLatin1Char('/') + fixtureName));
}

void testSampleRoot()
{
    QTemporaryDir tmp;
    const QString root = tmp.path();
    assembleSampleRoot(root);

    const NativeScanReport report = workbench::scanNativeExtensions(root);
    CHECK(report.issues.isEmpty());
    CHECK(report.candidates.size() == 2);

    const workbench::NativeExtensionCandidate *declarative = nullptr;
    const workbench::NativeExtensionCandidate *native = nullptr;
    for (const auto &cand : report.candidates)
    {
        if (cand.identifier == QStringLiteral("acme.demo"))
            declarative = &cand;
        if (cand.identifier == QStringLiteral("sample.native"))
            native = &cand;
    }
    CHECK(declarative && native);

    // 纯声明示例：contributes 已解析，无 native。
    CHECK(declarative->contributes.commands.size() == 1);
    CHECK(declarative->contributes.commands.first().command == QStringLiteral("acme.demo.hello"));
    CHECK(!declarative->hasNative && declarative->mainFilePath.isEmpty());

    // native 示例：main 规范化 + providers 校验通过。
    CHECK(native->hasNative);
    CHECK(QFileInfo::exists(native->mainFilePath));
    CHECK(native->mainFilePath.contains(QStringLiteral("bin/") + platformSubdir()));
    CHECK(native->native.providers.size() == 1);
    CHECK(native->native.providers.first().id == QStringLiteral("sample.parser"));
    CHECK(native->native.providers.first().role == QStringLiteral("parser"));

    // 加载：四项校验通过（probe 在 loadNativeProvider 内部已调且须返回 0）。
    const workbench::NativeLoadResult loaded =
        workbench::loadNativeProvider(native->mainFilePath, native->native.providers);
    CHECK(loaded.error.isEmpty());
    CHECK(loaded.providers.size() == 1);
    CHECK(loaded.providers.first().providerId == QStringLiteral("sample.parser"));
    CHECK(loaded.providers.first().vtable != nullptr);
    CHECK(loaded.providers.first().vtable->probe != nullptr);
    CHECK(loaded.providers.first().vtable->probe(loaded.providers.first().vtable->instance) == 0);

    // 宿主侧占位贡献可构造（生命周期挂到激活面）。
    workbench::NativeProviderContribution contribution(loaded.providers);
    int touchCount = 0;
    (void)touchCount;
}

void testManifestFailures()
{
    QTemporaryDir tmp;
    const QString root = tmp.path();
    const QString manifest = QStringLiteral("{\n  \"id\": \"%1\",\n  \"name\": \"%2\",\n  \"version\": \"%3\"%4\n}\n");
    auto putExt = [&](const QString &dir, const QString &body) {
        return writeFile(root + QStringLiteral("/") + dir + QStringLiteral("/package.json"), body);
    };

    // 缺 id
    CHECK(putExt(QStringLiteral("bad1"), QStringLiteral("{\"name\":\"n\",\"version\":\"1.0.0\"}")));
    // 缺 version
    CHECK(putExt(QStringLiteral("bad2"), QStringLiteral("{\"id\":\"e2\",\"name\":\"n\"}")));
    // 非严格 SemVer
    CHECK(putExt(QStringLiteral("bad3"),
                 manifest.arg(QStringLiteral("e3"), QStringLiteral("n"), QStringLiteral("1.2"), QString())));
    CHECK(putExt(QStringLiteral("bad4"),
                 manifest.arg(QStringLiteral("e4"), QStringLiteral("n"), QStringLiteral("01.2.3"), QString())));
    // 坏 JSON
    CHECK(putExt(QStringLiteral("bad5"), QStringLiteral("{\"id\": \"e5\", ")));
    // main 越界（.. 逃出扩展根）
    CHECK(
        putExt(QStringLiteral("bad6"), manifest.arg(QStringLiteral("e6"), QStringLiteral("n"), QStringLiteral("1.0.0"),
                                                    QStringLiteral(",\n  \"main\": \"../evil.so\""))));
    // main 矩阵外 token：库真实放在字面目录 ${toolchain}/x.so —— 拦截必须来自
    // token 检测而非"文件不存在"，否则该分支零覆盖。
    CHECK(
        putExt(QStringLiteral("bad7"), manifest.arg(QStringLiteral("e7"), QStringLiteral("n"), QStringLiteral("1.0.0"),
                                                    QStringLiteral(",\n  \"main\": \"${toolchain}/x.so\""))));
    CHECK(writeFile(root + QStringLiteral("/bad7/${toolchain}/x.so"), "fake lib"));
    // 缺 name
    CHECK(putExt(QStringLiteral("bad8"), QStringLiteral("{\"id\":\"e8\",\"version\":\"1.0.0\"}")));

    const NativeScanReport report = workbench::scanNativeExtensions(root);
    CHECK(report.candidates.isEmpty());
    CHECK(report.scannedDirs.size() == 8);
    CHECK(countIssue(report, QStringLiteral("bad1")) == 1); // 缺 id
    CHECK(countIssue(report, QStringLiteral("bad2")) == 1); // 缺 version
    CHECK(countIssue(report, QStringLiteral("bad3")) == 1); // SemVer
    CHECK(countIssue(report, QStringLiteral("bad4")) == 1); // 前导零
    CHECK(countIssue(report, QStringLiteral("bad5")) == 1); // JSON
    CHECK(countIssue(report, QStringLiteral("bad6")) == 1); // 越界
    CHECK(countIssue(report, QStringLiteral("bad7")) == 1); // token
    CHECK(countIssue(report, QStringLiteral("bad8")) == 1); // 缺 name
}

void testNativeCapabilityFailures()
{
    QTemporaryDir tmp;
    const QString root = tmp.path();
    QDir().mkpath(root + QStringLiteral("/bin"));
    CHECK(QFile::copy(QStringLiteral(PS_FIXTURE_SAMPLE_LIB), root + QStringLiteral("/bin/real.so")));

    auto putExt = [&](const QString &dir, const QString &body) {
        return writeFile(root + QStringLiteral("/") + dir + QStringLiteral("/package.json"), body);
    };
    const QString header = QStringLiteral("{\n  \"id\": \"%1\",\n  \"name\": \"n\",\n  \"version\": \"1.0.0\",\n"
                                          "  \"main\": \"../bin/real.so\",\n  \"capabilities\": {\"native\": %2}\n}\n");

    // abi 不支持
    CHECK(putExt(
        QStringLiteral("n1"),
        header.arg(QStringLiteral("n1"),
                   QStringLiteral("{\"abi\": \"ps.data.v1\", \"providers\": [{\"id\":\"p1\",\"role\":\"parser\"}]}"))));
    // 未知角色
    CHECK(
        putExt(QStringLiteral("n2"),
               header.arg(QStringLiteral("n2"),
                          QStringLiteral(
                              "{\"abi\": \"ps.native.v1\", \"providers\": [{\"id\":\"p2\",\"role\":\"streamer\"}]}"))));
    // provider id 与扩展 id 冲突
    CHECK(putExt(QStringLiteral("n3"),
                 header.arg(QStringLiteral("n3"),
                            QStringLiteral(
                                "{\"abi\": \"ps.native.v1\", \"providers\": [{\"id\":\"n3\",\"role\":\"parser\"}]}"))));
    // providers 缺失
    CHECK(
        putExt(QStringLiteral("n4"), header.arg(QStringLiteral("n4"), QStringLiteral("{\"abi\": \"ps.native.v1\"}"))));
    // 纯声明却带 capabilities.native（缺 main 不可，这里给了 main 应通过）——先放一个正确样例确认装配
    CHECK(putExt(
        QStringLiteral("n5"),
        header.arg(
            QStringLiteral("n5"),
            QStringLiteral("{\"abi\": \"ps.native.v1\", \"providers\": [{\"id\":\"p5\",\"role\":\"transform\"}]}"))));
    // providers[] 内重复 id（同一 vtable 结点会被重复匹配/重复 probe，必须扫描期拦下）
    CHECK(putExt(QStringLiteral("n6"),
                 header.arg(QStringLiteral("n6"),
                            QStringLiteral("{\"abi\": \"ps.native.v1\", \"providers\": [{\"id\":\"p6\",\"role\":"
                                           "\"parser\"},{\"id\":\"p6\",\"role\":\"parser\"}]}"))));

    const NativeScanReport report = workbench::scanNativeExtensions(root);
    CHECK(report.candidates.size() == 1); // 只有 n5 通过
    CHECK(report.candidates.first().identifier == QStringLiteral("n5"));
    CHECK(report.candidates.first().native.providers.first().role == QStringLiteral("transform"));
    CHECK(countIssue(report, QStringLiteral("n1")) == 1);
    CHECK(countIssue(report, QStringLiteral("n2")) == 1);
    CHECK(countIssue(report, QStringLiteral("n3")) == 1);
    CHECK(countIssue(report, QStringLiteral("n4")) == 1);
    CHECK(countIssue(report, QStringLiteral("n6")) == 1);
    CHECK(countIssue(report, QStringLiteral("provider id 重复")) == 1);
}

void testDuplicateId()
{
    QTemporaryDir tmp;
    const QString root = tmp.path();
    const QString body = QStringLiteral("{\"id\":\"dup\",\"name\":\"n\",\"version\":\"1.0.0\"}");
    CHECK(writeFile(root + QStringLiteral("/first/package.json"), body));
    CHECK(writeFile(root + QStringLiteral("/second/package.json"), body));
    const NativeScanReport report = workbench::scanNativeExtensions(root);
    CHECK(report.candidates.size() == 1); // 先到者保留
    CHECK(report.scannedDirs.first().endsWith(QStringLiteral("/first")));
    CHECK(countIssue(report, QStringLiteral("second")) == 1);
}

// seenIds 后置语义（坏扩展不得占 id）：第一个同 id 扩展因坏 main 被跳过，
// 第二个合法同 id 扩展必须正常通过，不被"重复 id"误杀。
void testSeenIdNotClaimedBySkipped()
{
    QTemporaryDir tmp;
    const QString root = tmp.path();
    const QString goodBody =
        QStringLiteral("{\"id\":\"x.id\",\"name\":\"n\",\"version\":\"1.0.0\",\"contributes\":{}}");
    // 先到者：id 相同但 main 越界 → 整个扩展被跳过，不得登记 id。
    CHECK(writeFile(root + QStringLiteral("/skipped/package.json"),
                    manifestWithMain(QStringLiteral("x.id"), QStringLiteral("../evil.so"))));
    // 后到者：同 id、合法。
    CHECK(writeFile(root + QStringLiteral("/good/package.json"), goodBody));
    const NativeScanReport report = workbench::scanNativeExtensions(root);
    CHECK(report.candidates.size() == 1);
    CHECK(report.candidates.first().identifier == QStringLiteral("x.id"));
    CHECK(countIssue(report, QStringLiteral("重复 id")) == 0);
}

void testLoaderFailures()
{
    using namespace nextpilot::plotscope::workbench;
    const QList<NativeProviderDecl> good = {
        NativeProviderDecl{QStringLiteral("sample.parser"), QStringLiteral("parser")}};

    // 缺失工厂符号
    const NativeLoadResult nosym = loadNativeProvider(QStringLiteral(PS_FIXTURE_NOSYM_LIB), good);
    CHECK(!nosym.error.isEmpty());
    CHECK(nosym.error.contains(QLatin1String("ps_native_create")));

    // 文件不存在
    const NativeLoadResult missing = loadNativeProvider(QStringLiteral("/nonexistent/libx.so"), good);
    CHECK(!missing.error.isEmpty());
    CHECK(missing.error.contains(QStringLiteral("库加载失败")));

    // providers 与 vtable 链不匹配（role 对不上）
    const QList<NativeProviderDecl> wrongRole = {
        NativeProviderDecl{QStringLiteral("sample.parser"), QStringLiteral("transform")}};
    const NativeLoadResult mismatch = loadNativeProvider(QStringLiteral(PS_FIXTURE_SAMPLE_LIB), wrongRole);
    CHECK(!mismatch.error.isEmpty());
    CHECK(mismatch.error.contains(QStringLiteral("找不到 provider")));

    // providers 与 vtable 链不匹配（id 对不上）
    const QList<NativeProviderDecl> wrongId = {
        NativeProviderDecl{QStringLiteral("other.parser"), QStringLiteral("parser")}};
    const NativeLoadResult mismatch2 = loadNativeProvider(QStringLiteral(PS_FIXTURE_SAMPLE_LIB), wrongId);
    CHECK(!mismatch2.error.isEmpty());
    CHECK(mismatch2.error.contains(QStringLiteral("找不到 provider")));

    // vtable next 自环：必须 fail-closed 报错，绝不能挂死。
    const QList<NativeProviderDecl> cycleDecl = {
        NativeProviderDecl{QStringLiteral("cycle.parser"), QStringLiteral("parser")}};
    const NativeLoadResult cycled = loadNativeProvider(QStringLiteral(PS_FIXTURE_CYCLE_LIB), cycleDecl);
    CHECK(!cycled.error.isEmpty());
    CHECK(cycled.error.contains(QStringLiteral("成环")));
}

void testNoFactoryActivation()
{
    using namespace nextpilot::plotscope::workbench;
    instantiation::InstantiationService services;
    ExtensionService ext(services);

    // 机制层验证：先按基准 `registerExtensionPoint` 登记一个测试扩展点，再由扩展在 manifest
    // 的 contributes 同名键下写声明。机制不认识字段语义，只把原始声明按 IExtensionPointUser
    // （description + value + collector）交给该点的 handler。
    // 业务键（如数据格式）由各自声明方登记自己的扩展点，机制层不预置任何产品键。
    ExtensionPoint *acmePoint =
        ExtensionsRegistry.registerExtensionPoint(IExtensionPointDescriptor{QStringLiteral("test.acmePoint"), {}});

    // 声明方持 handler：每次收到全量 user 集 + 本次增删（基准 IExtensionPointHandler 形状）。
    QList<IExtensionPointUser> users;
    QList<IExtensionPointUser> added;
    QList<IExtensionPointUser> removed;
    const std::unique_ptr<base::IDisposable> acmeHandler = acmePoint->setHandler(
        [&users, &added, &removed](const QList<IExtensionPointUser> &current, const ExtensionPointUserDelta &delta) {
            users = current;
            added.append(delta.added());
            removed.append(delta.removed());
        });
    CHECK(users.isEmpty()); // 还没有任何扩展声明该键

    // 纯声明扩展：无工厂注册（冻结契约：无工厂路径必须可用）。
    IExtensionDescription desc;
    desc.identifier = QStringLiteral("acme.demo");
    desc.name = QStringLiteral("Acme Demo");
    desc.version = QStringLiteral("1.0.0");
    desc.isBuiltin = false;
    desc.activationEvents = {QStringLiteral("onStartupFinished")}; // 激活时机照常声明
    ICommand cmd;
    cmd.command = QStringLiteral("acme.demo.hello");
    cmd.title = QStringLiteral("Acme: Hello");
    desc.contributes.commands.append(cmd);

    // 原始 contributes 挂在 desc.rawContributions（对位 IExtensionDescription 从 manifest
    // 继承的 contributes；解析后的结构体在 desc.contributes）。
    QJsonObject formatValue;
    formatValue.insert(QStringLiteral("id"), QStringLiteral("acme-fmt"));
    formatValue.insert(QStringLiteral("extensions"), QStringLiteral(".acme"));
    desc.rawContributions.insert(QStringLiteral("test.acmePoint"), QJsonArray{formatValue});

    CHECK(ext.registerExtension(desc, {}));
    CHECK(ext.registeredCount() == 1);

    // 声明随登记进机制：一条 user，value 是 contributes 该键的原始声明值（本用例声明成数组）。
    CHECK(users.size() == 1);
    CHECK(users.first().description.identifier == QStringLiteral("acme.demo"));
    CHECK(users.first().value.isArray());
    CHECK(users.first().value.toArray().first().toObject().value(QStringLiteral("id")).toString() ==
          QStringLiteral("acme-fmt"));
    CHECK(added.size() == 1);

    const QHash<QString, QString> skipped = ext.activateByEvent(QStringLiteral("onStartupFinished"), {});
    CHECK(skipped.isEmpty()); // 无工厂扩展不得记 skipped
    CHECK(ext.isActivated(QStringLiteral("acme.demo")));
    CHECK(ext.getActivatedExtensions().contains(QStringLiteral("acme.demo")));

    // 重复触发同一激活事件：不得重复 append（幂等）。
    const QHash<QString, QString> skipped2 = ext.activateByEvent(QStringLiteral("onStartupFinished"), {});
    CHECK(skipped2.isEmpty());
    CHECK(ext.getActivatedExtensions().count(QStringLiteral("acme.demo")) == 1);

    // unregister 后描述集合变化，该点重算：user 集空，被删扩展进 removed。
    CHECK(ext.unregisterExtension(QStringLiteral("acme.demo")));
    CHECK(users.isEmpty());
    CHECK(removed.size() == 1);
    CHECK(removed.first().description.identifier == QStringLiteral("acme.demo"));

    // 反证：空 id 仍拒绝。
    IExtensionDescription bad;
    bad.identifier.clear();
    CHECK(!ext.registerExtension(bad, {}));

    // 摘掉 handler：扩展点留在进程表里，不能让捕获局部变量的回调悬空。
    acmeHandler->dispose();
}

// ExtensionManagementCLI 5 个公开方法对位基准契约（本地 VSIX 承载）。
// install → getInstalled → locate → update(semver.gt) → uninstall 全链路。
void testExtensionManagementCLI()
{
    using namespace nextpilot::plotscope::workbench;
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString root = QDir(tmp.path()).filePath(QStringLiteral("extensions"));
    const QString vsixV1 = QDir(tmp.path()).filePath(QStringLiteral("vsix/acme.hello"));
    const QString vsixV2 = QDir(tmp.path()).filePath(QStringLiteral("vsix2/acme.hello"));

    QJsonObject manifestV1;
    manifestV1.insert(QStringLiteral("id"), QStringLiteral("acme.hello"));
    manifestV1.insert(QStringLiteral("name"), QStringLiteral("Hello"));
    manifestV1.insert(QStringLiteral("version"), QStringLiteral("1.0.0"));
    CHECK(writeFile(vsixV1 + QStringLiteral("/package.json"), QString::fromUtf8(QJsonDocument(manifestV1).toJson())));
    QJsonObject manifestV2 = manifestV1;
    manifestV2.insert(QStringLiteral("version"), QStringLiteral("1.1.0"));
    CHECK(writeFile(vsixV2 + QStringLiteral("/package.json"), QString::fromUtf8(QJsonDocument(manifestV2).toJson())));

    // 服务层：getManifest 校验 + install 原子落盘。
    ExtensionManagementService service(root);
    NativeExtensionCandidate cand;
    CHECK(service.getManifest(vsixV1, &cand));
    CHECK(cand.identifier == QStringLiteral("acme.hello"));
    CHECK(!service.getManifest(QStringLiteral("/nonexistent/vsix"), &cand));
    CHECK(service.install(vsixV1, false).isValid());
    CHECK(service.getInstalled().size() == 1);
    // 非 force 重装同名失败；force 成功。
    CHECK(!service.install(vsixV1, false).isValid());
    CHECK(service.install(vsixV1, true).isValid());

    // CLI locateExtension：安装路径即 root/<id>。
    CHECK(service.locate(QStringLiteral("acme.hello")) == QDir(root).filePath(QStringLiteral("acme.hello")));
    CHECK(service.locate(QStringLiteral("acme.missing")).isEmpty());
    CHECK(ExtensionManagementCLI::locateExtension(service, {QStringLiteral("acme.hello")}) == 0);

    // CLI updateExtensions：仅有更高版本 VSIX 时升级。
    CHECK(ExtensionManagementCLI::updateExtensions(service, {vsixV1}) == 0); // 同版本不升级
    const auto afterNoop = service.getInstalled();
    CHECK(afterNoop.size() == 1 && afterNoop.first().version == QStringLiteral("1.0.0"));
    CHECK(ExtensionManagementCLI::updateExtensions(service, {vsixV2}) == 0);
    const auto afterUpdate = service.getInstalled();
    CHECK(afterUpdate.size() == 1 && afterUpdate.first().version == QStringLiteral("1.1.0"));

    // CLI installExtensions / uninstallExtensions 退出码语义。
    CHECK(ExtensionManagementCLI::installExtensions(service, {vsixV1}, false) == 1); // 同名冲突失败
    CHECK(ExtensionManagementCLI::uninstallExtensions(service, {QStringLiteral("acme.hello")}) == 0);
    CHECK(service.getInstalled().isEmpty());
    CHECK(ExtensionManagementCLI::uninstallExtensions(service, {QStringLiteral("acme.hello")}) == 1); // 未装失败
}

} // namespace

TEST_CASE("test native extensions")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);

    testEmptyRoots();
    testSampleRoot();
    testManifestFailures();
    testNativeCapabilityFailures();
    testDuplicateId();
    testSeenIdNotClaimedBySkipped();
    testLoaderFailures();
    testNoFactoryActivation();
    testExtensionManagementCLI();

    std::printf("[native-extensions] all checks passed\n");
}

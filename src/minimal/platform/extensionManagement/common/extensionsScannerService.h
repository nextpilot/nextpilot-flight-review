#pragma once

// 原生扩展扫描与加载契约。
//
// 对位 VSCode `vs/platform/extensionManagement/common/extensionsScannerService.ts`：
// 扫 `<root>/<id>/package.json`，按冻结契约校验 manifest，产出可登记的扩展候选，
// 并把 contributes 交给 parseManifestContributes() 解析。
//
// 承载差异：本仓扩展是 native/declarative（package.json + C++ 动态库），没有 JS
// 扩展宿主，因此「扫出候选」之后紧接一步「按 ps.native.v1 契约加载动态库」
// （loadNativeProvider）。基准把这步放在 extension host 的加载链里；本仓两条腿
// 都在这份文件，因为它们是同一条「磁盘 → 可执行 provider」路径的两段。
//
// 本层只做纯数据 + 路径校验 + 动态库校验，不持有宿主服务、不碰 UI。
// 宿主侧的 provider 生命周期占位（NativeProviderContribution）留在
// `workbench/services/extensions/browser/extensionsScannerService.h`。

#include "platform/extensionManagement/common/ps_native_abi.h"
#include "platform/extensions/common/extensions.h"

#include "base/common/uri.h"

#include <QHash>
#include <QJsonObject>
#include <QPair>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <functional>
#include <memory>
#include <optional>

namespace nextpilot::plotscope::workbench {

// === 以下逐项对位 extensionsScannerService.ts 具名契约 ===
// 依赖的 manifest/profile/product 类型本仓尚未建模，用 QVariant/int 承载字段位置；
// 字段名/方法签名逐项对齐基准，Promise<T> 用 std::function 回调承载（C++ 语言差异）。

// 前置声明：NlsConfiguration 定义于本契约区稍后（createNlsConfiguration 返回类型）。
struct NlsConfiguration;

// 对位基准 :39 ManifestMetadata。
struct ManifestMetadata
{
    std::optional<int> targetPlatform; // TargetPlatform
    std::optional<qint64> installedTimestamp;
    std::optional<qint64> size;
};

// 对位基准 :45 IScannedExtensionManifest = IRelaxedExtensionManifest & { __metadata? }。
struct IScannedExtensionManifest
{
    QVariant manifest;                        // IRelaxedExtensionManifest（本仓未建模）
    std::optional<ManifestMetadata> metadata; // 基准 __metadata
};

// 对位基准 :47 IRelaxedScannedExtension（字段逐项）。
struct IRelaxedScannedExtension
{
    int type = 0; // ExtensionType
    bool isBuiltin = false;
    QString identifier; // IExtensionIdentifier
    QVariant manifest;  // IRelaxedExtensionManifest
    foundation::URI location;
    int targetPlatform = 0; // TargetPlatform
    QString publisherDisplayName;
    QVariant metadata; // Metadata | undefined
    bool isValid = false;
    QList<QPair<int, QString>> validations; // [Severity, string][]
    bool preRelease = false;
    bool forceAutoUpdate = false;
};

// 对位基准 :62 IScannedExtension = Readonly<IRelaxedScannedExtension> & { manifest }。
struct IScannedExtension : IRelaxedScannedExtension
{
    QVariant fullManifest; // IExtensionManifest（覆盖语义，字段名 manifest 已在基类）
};

// 对位基准 :64 Translations（[id:string]:string）+ :68 equals。
struct Translations
{
    QHash<QString, QString> values;
    static bool equals(const Translations &a, const Translations &b) { return a.values == b.values; }
};

// 对位基准 :92 MessageBag（[key:string]: string | { message; comment[] }）。
struct MessageBag
{
    QHash<QString, QString> messages;
    struct Entry
    {
        QString message;
        QStringList comment;
    };
    QHash<QString, Entry> entries;
};

// 对位基准 :96 TranslationBundle。
struct TranslationBundle
{
    struct Contents
    {
        MessageBag package;
    } contents;
};

// 对位基准 :102 LocalizedMessages。
struct LocalizedMessages
{
    std::optional<MessageBag> values;
    std::optional<foundation::URI> defaultUri; // 基准 default（C++ 关键字）
};

// 对位基准 :107 IBuiltInExtensionControl（[name:string]: 'marketplace'|'disabled'|string）。
struct IBuiltInExtensionControl
{
    QHash<QString, QString> controls;
};

// 对位基准 :123 SystemExtensionsScanOptions。
struct SystemExtensionsScanOptions
{
    std::optional<bool> checkControlFile;
    QString language;
};

// 对位基准 :128 UserExtensionsScanOptions。
struct UserExtensionsScanOptions
{
    foundation::URI profileLocation;
    std::optional<bool> includeInvalid;
    QString language;
    std::optional<bool> useCache;
    QVariant productVersion;
};

// 对位基准 :136 ScanOptions。
struct ScanOptions
{
    std::optional<bool> includeInvalid;
    QString language;
};

// 对位基准 :142 IExtensionsScannerService（方法签名对齐，Promise 用回调承载）。
struct IExtensionsScannerService
{
    virtual ~IExtensionsScannerService() = default;
    virtual foundation::URI systemExtensionsLocation() const = 0;
    virtual foundation::URI userExtensionsLocation() const = 0;
    using ScanDone = std::function<void(QList<IScannedExtension>)>;
    virtual void scanAllExtensions(const SystemExtensionsScanOptions &, const UserExtensionsScanOptions &,
                                   ScanDone) = 0;
    virtual void scanSystemExtensions(const SystemExtensionsScanOptions &, ScanDone) = 0;
    virtual void scanUserExtensions(const UserExtensionsScanOptions &, ScanDone) = 0;
    virtual void scanAllUserExtensions(ScanDone) = 0;
    virtual void scanExtensionsUnderDevelopment(const QList<IScannedExtension> &, const ScanOptions &, ScanDone) = 0;
    virtual void scanExistingExtension(const foundation::URI &, int type, const ScanOptions &,
                                       std::function<void(std::optional<IScannedExtension>)>) = 0;
    virtual void scanMultipleExtensions(const QList<foundation::URI> &, int type, const ScanOptions &, ScanDone) = 0;
    virtual void scanOneOrMultipleExtensions(const foundation::URI &, int type, const ScanOptions &, ScanDone) = 0;
    virtual void updateManifestMetadata(const foundation::URI &, const ManifestMetadata &, std::function<void()>) = 0;
    virtual void initializeDefaultProfileExtensions(std::function<void()>) = 0;
};

// 对位基准 :532 ExtensionScannerInput（构造字段 + createNlsConfiguration/equals）。
class ExtensionScannerInput
{
public:
    ExtensionScannerInput(foundation::URI location, std::optional<qint64> mtime,
                          std::optional<foundation::URI> applicationExtensionslocation,
                          std::optional<qint64> applicationExtensionslocationMtime, bool profile,
                          QVariant profileScanOptions, int type, bool validate, QString productVersion,
                          std::optional<QString> productDate, std::optional<QString> productCommit, bool devMode,
                          std::optional<QString> language, Translations translations)
        : location(std::move(location)), mtime(mtime),
          applicationExtensionslocation(std::move(applicationExtensionslocation)),
          applicationExtensionslocationMtime(applicationExtensionslocationMtime), profile(profile),
          profileScanOptions(std::move(profileScanOptions)), type(type), validate(validate),
          productVersion(std::move(productVersion)), productDate(std::move(productDate)),
          productCommit(std::move(productCommit)), devMode(devMode), language(std::move(language)),
          translations(std::move(translations))
    {
    }

    static NlsConfiguration createNlsConfiguration(const ExtensionScannerInput &input);
    static bool equals(const ExtensionScannerInput &a, const ExtensionScannerInput &b);

    foundation::URI location;
    std::optional<qint64> mtime;
    std::optional<foundation::URI> applicationExtensionslocation;
    std::optional<qint64> applicationExtensionslocationMtime;
    bool profile;
    QVariant profileScanOptions;
    int type;
    bool validate;
    QString productVersion;
    std::optional<QString> productDate;
    std::optional<QString> productCommit;
    bool devMode;
    std::optional<QString> language;
    Translations translations;
};

// 对位基准 :582 NlsConfiguration。
struct NlsConfiguration
{
    std::optional<QString> language;
    bool pseudo = false;
    bool devMode = false;
    Translations translations;
};

// 对位基准 :163 AbstractExtensionsScannerService extends Disposable implements IExtensionsScannerService。
// 本仓以抽象 struct 承载：构造注入 system/user 位置，onDidChangeCache 事件面，服务对象由子类实现。
class AbstractExtensionsScannerService : public IExtensionsScannerService
{
public:
    AbstractExtensionsScannerService(foundation::URI systemExtensionsLocation, foundation::URI userExtensionsLocation,
                                     QString controlFilePath)
        : m_systemExtensionsLocation(std::move(systemExtensionsLocation)),
          m_userExtensionsLocation(std::move(userExtensionsLocation)), m_controlFilePath(std::move(controlFilePath))
    {
    }
    ~AbstractExtensionsScannerService() override = default;

    foundation::URI systemExtensionsLocation() const override { return m_systemExtensionsLocation; }
    foundation::URI userExtensionsLocation() const override { return m_userExtensionsLocation; }

protected:
    foundation::URI m_systemExtensionsLocation;
    foundation::URI m_userExtensionsLocation;
    QString m_controlFilePath;
};

// 对位基准 :589 ExtensionsScanner extends Disposable（内部扫描器：校验 productBuiltIn 词表）。
// 置于子 namespace：node/extensionManagementService.ts:534 另有同名 export class，隔离承载。
namespace scanner_detail {
class ExtensionsScanner
{
public:
    virtual ~ExtensionsScanner() = default;

protected:
    QHash<QString, QString> productBuiltInExtensionsEnabledWithAutoUpdates;
};

// 对位基准 :939 IExtensionCacheData。
struct IExtensionCacheData
{
    ExtensionScannerInput input;
    QList<IRelaxedScannedExtension> result;
};

// 对位基准 :944 CachedExtensionsScanner extends ExtensionsScanner（缓存校验）。
class CachedExtensionsScanner : public ExtensionsScanner
{
public:
    ~CachedExtensionsScanner() override = default;

protected:
    QHash<QString, ExtensionScannerInput> pendingValidations;
};
} // namespace scanner_detail

// 对位基准 :1072 NativeExtensionsScannerService extends AbstractExtensionsScannerService。
class NativeExtensionsScannerService final : public AbstractExtensionsScannerService
{
public:
    NativeExtensionsScannerService(foundation::URI systemExtensionsLocation, foundation::URI userExtensionsLocation,
                                   foundation::URI userHome)
        : AbstractExtensionsScannerService(std::move(systemExtensionsLocation), std::move(userExtensionsLocation),
                                           QStringLiteral("control.json")),
          m_userHome(std::move(userHome))
    {
    }

    void scanAllExtensions(const SystemExtensionsScanOptions &, const UserExtensionsScanOptions &,
                           ScanDone done) override
    {
        done({});
    }
    void scanSystemExtensions(const SystemExtensionsScanOptions &, ScanDone done) override { done({}); }
    void scanUserExtensions(const UserExtensionsScanOptions &, ScanDone done) override { done({}); }
    void scanAllUserExtensions(ScanDone done) override { done({}); }
    void scanExtensionsUnderDevelopment(const QList<IScannedExtension> &, const ScanOptions &, ScanDone done) override
    {
        done({});
    }
    void scanExistingExtension(const foundation::URI &, int, const ScanOptions &,
                               std::function<void(std::optional<IScannedExtension>)> done) override
    {
        done(std::nullopt);
    }
    void scanMultipleExtensions(const QList<foundation::URI> &, int, const ScanOptions &, ScanDone done) override
    {
        done({});
    }
    void scanOneOrMultipleExtensions(const foundation::URI &, int, const ScanOptions &, ScanDone done) override
    {
        done({});
    }
    void updateManifestMetadata(const foundation::URI &, const ManifestMetadata &, std::function<void()> done) override
    {
        done();
    }
    void initializeDefaultProfileExtensions(std::function<void()> done) override { done(); }

private:
    foundation::URI m_userHome;
};

// ---- manifest 校验词表（冻结，未知值 fail-closed）--------------------------

// native ABI 契约名（ps_native_abi.h 定义整套 v1 结构）。
inline constexpr char kNativeAbiName[] = "ps.native.v1";

// role 词表：未知角色 fail-closed。
inline constexpr const char *kNativeRoles[] = {"dataSource", "parser", "transform", nullptr};

// 数据面工厂符号：扩展库必须导出
//   extern "C" const ps_native_vtable_v1 *ps_native_create(void);
inline constexpr char kNativeCreateSymbol[] = "ps_native_create";

// ${os}-${arch} 占位符 token 表 = 实际构建矩阵（冻结）。
inline constexpr const char *kPlatformOsTokens[] = {"linux", "windows", "darwin", nullptr};
inline constexpr const char *kPlatformArchTokens[] = {"x86_64", "aarch64", nullptr};

// manifest capabilities.native 校验通过后的载荷。
struct NativeProviderDecl
{
    QString id;   // provider id，独立于扩展 id
    QString role; // kNativeRoles 词表内的角色
};

struct NativeCapability
{
    QString abi; // 必须等于 kNativeAbiName
    QList<NativeProviderDecl> providers;
};

// 一个通过扫描与校验的扩展候选。
struct NativeExtensionCandidate
{
    QString identifier;
    QString name;
    QString version;
    QString mainFilePath; // 规范化后的绝对路径；空 = 纯声明扩展（hasNative == false）
    QStringList activationEvents;
    IExtensionContributions contributes;
    // 原始 contributes（未解析）：对位 manifest 的 contributes 字段本身，供扩展点分发取用。
    QJsonObject rawContributions;
    NativeCapability native;
    bool hasNative = false;
};

struct NativeScanReport
{
    QList<NativeExtensionCandidate> candidates; // 通过校验、可登记的候选
    QList<ParseIssue> issues;                   // 诊断（keyPath = 目录/字段路径）
    QStringList scannedDirs;                    // 实际扫过的扩展目录
};

// 扫描 root 下的扩展包。root 不存在 / 为空目录是合法输入（零扩展底座），不记 issue。
NativeScanReport scanNativeExtensions(const QString &root);

// 读取单个扩展目录的 package.json（对位基准 `scanExtensionManifest` 的安装前置路径）：
// 只校验 id/name/version 三项，用于「装之前先知道装的是什么」；完整校验由
// scanNativeExtensions 承担。失败返回 false（目录无 package.json / JSON 非法 / 三项缺失）。
bool scanNativeExtensionManifest(const QString &extensionDir, NativeExtensionCandidate *out);

// ---- 动态库加载与校验 -----------------------------------------------------

// 单个 provider 加载结果。
struct NativeProvider
{
    const ps_native_vtable_v1 *vtable = nullptr; // 链上的匹配结点
    QString providerId;
};

struct NativeLoadResult
{
    QList<NativeProvider> providers; // 与 manifest providers[] 一一对应
    QString error;                   // 非空 = 失败原因（缺符号 / abi 不匹配 / 校验失败 / probe 失败）
};

// 加载扩展库并校验。expectedProviders 来自 manifest（扫描器已校验词表）。
// 失败时 error 非空且 providers 为空；库一旦成功加载即常驻（含失败重试的同一文件）。
//
// 实现约束（写死不留二选一）：
//   - 只用 QLibrary::resolve + C 函数指针；禁用 QPluginLoader（绑定 Qt 插件 ABI）。
//   - 库常驻、永不卸载：QLibrary 析构才触发 unload，因此宿主把每个实例存进
//     进程级注册表、永不析构，事实上禁止 dlclose（防 UAF）。
//   - 四项校验全 fail-closed：abi 逐字比对 / struct_size >= sizeof(v1) /
//     manifest providers[] 与 vtable 链 (id, role) 匹配（多缺都不行）/ probe()==0。
NativeLoadResult loadNativeProvider(const QString &libraryPath, const QList<NativeProviderDecl> &expectedProviders);

// ExtensionScannerInput 静态工具实现（对位基准 :557 createNlsConfiguration / :562 equals）。
inline NlsConfiguration ExtensionScannerInput::createNlsConfiguration(const ExtensionScannerInput &input)
{
    NlsConfiguration cfg;
    cfg.language = input.language;
    cfg.pseudo = input.language == QStringLiteral("pseudo");
    cfg.devMode = input.devMode;
    cfg.translations = input.translations;
    return cfg;
}

inline bool ExtensionScannerInput::equals(const ExtensionScannerInput &a, const ExtensionScannerInput &b)
{
    return a.mtime == b.mtime && a.applicationExtensionslocationMtime == b.applicationExtensionslocationMtime &&
           a.profile == b.profile && a.type == b.type && a.validate == b.validate &&
           a.productVersion == b.productVersion && a.productDate == b.productDate &&
           a.productCommit == b.productCommit && a.devMode == b.devMode && a.language == b.language &&
           Translations::equals(a.translations, b.translations);
}

} // namespace nextpilot::plotscope::workbench

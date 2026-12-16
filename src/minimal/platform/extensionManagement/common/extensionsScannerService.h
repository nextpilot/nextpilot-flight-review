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

#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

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

} // namespace nextpilot::plotscope::workbench

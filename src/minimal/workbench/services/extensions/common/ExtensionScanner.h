#pragma once

// A0-M7d 原生外部扩展扫描：扫 <root>/<id>/package.json，按 IKZ621 冻结契约校验
// manifest，并把 contributes 交给 parseContributes() 解析。
//
// 物理形态（一个扩展包，三层能力共用一份 manifest）：
//   extensions/<id>/
//   ├─ package.json          # 唯一 manifest
//   ├─ ui/*.uischema.json    # 可选（本卡不收 views[].ui，UI Schema 另卡）
//   └─ bin/<os>-<arch>/*.so  # 可选，数据面原生库（main 唯一入口）
//
// manifest 校验（fail-closed：单条失败只记 issue 并跳过该扩展，不影响其余）：
//   - id / name：非空字符串。
//   - version：严格 SemVer（MAJOR.MINOR.PATCH，纯数字，禁止前导零）。
//   - main：唯一入口路径（可选；无 = 纯声明扩展），支持 ${os}-${arch} 占位符，
//     token 表 = 实际构建矩阵；文件必须存在且 canonical 后仍在扫描根内。
//   - contributes：可选；存在则必须为对象，交 parseContributes() 解析。
//     不收 views[].ui 字段（由 parseContributes 按未知键记 issue）。
//   - capabilities.native：可选；abi 必须逐字等于 kNativeAbiName（"ps.native.v1"），
//     providers[] 每项 {id, role}：id 非空且不等于扩展 id，role 落在 kNativeRoles 词表。
//   - 重复 id：同根下先到者保留，后到者记 issue 跳过。
//
// 本扫描器只做纯数据 + 路径校验，不做 dlopen（加载归 NativeExtensionLoader）。

#include "workbench/common/contributions/ContributionParser.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

// native ABI 契约名（ps_native_abi.h 定义整套 v1 结构）。
inline constexpr char kNativeAbiName[] = "ps.native.v1";

// role 词表（冻结）：未知角色 fail-closed。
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
    ContributesDoc contributes;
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

} // namespace nextpilot::plotscope::workbench

#pragma once

// 原生扩展加载器（冻结契约的实现侧）。
//
// 实现约束（讨论收敛，写死不留二选一）：
//   - 只用 QLibrary::resolve + C 函数指针；禁用 QPluginLoader（绑定 Qt 插件 ABI）。
//   - 库常驻、永不卸载：QLibrary 析构才触发 unload，因此宿主把每个实例存进
//     进程级注册表、永不析构——事实上禁止 dlclose（对齐 A2 契约，防 UAF）。
//   - 四项校验全 fail-closed：abi 逐字比对 / struct_size >= sizeof(v1) /
//     manifest providers[] 与 vtable 链 (id, role) 匹配（多缺都不行）/ probe()==0。
//
// 本文件是宿主侧 C++ 粘合层；ps_native_vtable_v1 等 C 类型不跨出 loader。
// NativeProviderContribution 只是"宿主里替 provider 占位"的 IWorkbenchContribution，
// 让 ExtensionService 的激活路径持有 provider 生命周期；它本身不跨 C ABI。

#include "workbench/services/extensions/common/extensions.h"
#include "workbench/services/extensions/common/ps_native_abi.h"
#include "workbench/common/contributions.h"
#include "base/common/lifecycle.h"

#include <QString>

namespace nextpilot::plotscope::workbench {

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
NativeLoadResult loadNativeProvider(const QString &libraryPath, const QList<NativeProviderDecl> &expectedProviders);

// 宿主侧占位贡献：持有已加载 provider 的生命周期，直到工作台回收。
// v1 没有卸载槽：dispose 不做任何库/实例释放（库常驻契约）。
class NativeProviderContribution final : public IWorkbenchContribution, public nextpilot::plotscope::base::IDisposable
{
public:
    explicit NativeProviderContribution(QList<NativeProvider> providers) : m_providers(std::move(providers)) {}

    // 数据调用归数据面（另卡）；本贡献只负责生命周期占位，装配在构造期完成，无 initialize。
    // IDisposable：库常驻契约，dispose 不做库/实例释放。
    void dispose() override;

    const QList<NativeProvider> &providers() const { return m_providers; }

private:
    QList<NativeProvider> m_providers;
};

} // namespace nextpilot::plotscope::workbench

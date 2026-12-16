#pragma once

// 宿主侧原生 provider 生命周期占位。
//
// 实现约束（讨论收敛，写死不留二选一）：
//   - 只用 QLibrary::resolve + C 函数指针；禁用 QPluginLoader（绑定 Qt 插件 ABI）。
//   - 库常驻、永不卸载：QLibrary 析构才触发 unload，因此宿主把每个实例存进
//     进程级注册表、永不析构——事实上禁止 dlclose（防 UAF）。
//   - 四项校验全 fail-closed：abi 逐字比对 / struct_size >= sizeof(v1) /
//     manifest providers[] 与 vtable 链 (id, role) 匹配（多缺都不行）/ probe()==0。
//
// 扫描与加载契约（scanNativeExtensions / loadNativeProvider 及其数据结构）在
// `platform/extensionManagement/common/extensionsScannerService.h`——那层是纯数据
// 与动态库校验，不碰宿主服务。
//
// 本文件只剩一件事：把「宿主里替 provider 占位」做成 IWorkbenchContribution，
// 让 ExtensionService 的激活路径持有 provider 生命周期。它本身不跨 C ABI。

#include "platform/extensionManagement/common/extensionsScannerService.h"
#include "workbench/common/contributions.h"

#include "base/common/lifecycle.h"

#include <QList>
#include <QString>

namespace nextpilot::plotscope::workbench {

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

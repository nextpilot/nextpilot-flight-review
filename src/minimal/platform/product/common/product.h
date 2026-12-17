#pragma once

// 产品配置（对位 VSCode `src/vs/platform/product/common/product.ts`）。
//
// 基准 product.ts 只有 `IPackageConfiguration`（package.json 的版本/依赖面）与
// `getDependencyVersion`；PlotScope 的产品身份 spec（ProductPanelPlacement /
// IProductConfiguration，见文件头历史）同名不同物、基准 home 在 base/common/product.ts，
// 故已归位到 base/common/product.h 的 `product` 命名空间，本头不再重复声明。
//
// 「工作台不能认产品名」的约束不变：凡是「这个产品叫什么、默认摆哪些视图、装哪些模块」
// 的知识全部落在产品 spec 里，由组合根（exe / 装配层）填好后注入工作台；工作台代码里
// 不允许出现产品常量分支。本文件只放产品配置数据面（值语义），无 QWidget、无运行态。

#include "base/common/product.h" // product::IProductConfiguration / product::ProductPanelPlacement

#include <QString>
#include <QVariant>
#include <optional>

namespace nextpilot::plotscope::product {

// 对位基准 product.ts:10 IPackageConfiguration（package.json 的版本/依赖面）。
struct IPackageConfiguration
{
    QString version;
    std::optional<QString> copilotRuntimeVersion;
    std::optional<QVariant> dependencies; // Readonly<Record<string,string>>
};

} // namespace nextpilot::plotscope::product

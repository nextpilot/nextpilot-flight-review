#pragma once

// 绘图命令层入口：Ribbon 页/组展示元数据 + 33 个绘图命令（页面/布局/显示/交互/
// 播放/导出/图表类型）的注册与撤销，单一入口 registerPlotRibbon。
// 只碰命令总线、菜单注册表与当前激活的 PlotEditorWidget；导出类命令的文件选择
// 走 IFileDialogService 契约，不直连 QFileDialog。
//
// 拆分自原 PlotEditorContribution.cpp（编辑器注册与命令/Ribbon 装配两种职责）：
// 编辑器注册、语义色与状态栏留在 editors/PlotEditorContribution.cpp。

#include "base/common/lifecycle.h"

#include <memory>
#include <vector>

namespace nextpilot::plotscope {
namespace instantiation {
class ServicesAccessor;
}
namespace plot {
class PlotEditorProvider;
} // namespace plot
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::plot {

// 注册绘图 Ribbon 页/组 + 全部绘图命令与菜单项，返回 token（贡献 dispose 时逐个
// dispose 精确撤销，随后按 owner 整批撤命令展示元数据与菜单展示元数据）。
// provider：handler 经它取当前激活绘图页（值捕获；贡献撤销 token 先于释放 provider）。
std::vector<std::unique_ptr<nextpilot::plotscope::base::IDisposable>>
registerPlotRibbon(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor, PlotEditorProvider *provider);

} // namespace nextpilot::plotscope::plot

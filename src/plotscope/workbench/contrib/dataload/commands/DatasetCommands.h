#pragma once

// 数据命令层入口：38 个数据命令（表打开/源管理/导出/派生/实时/录制/工作区…）的
// handler 全集与注册入口。只碰命令总线与领域服务（经 serviceFrom(accessor) 取数），
// 不持有 widget；弹对话框走 DataDialogs 的入口（对话框归视图层）。
//
// 拆分自原 2034 行 DataExplorerContribution.cpp（命令层与视图装配两种职责）：
// 视图装配留在 DataExplorerContribution.cpp，两层经 DataExplorerShared.h 的命令 id
// 契约解耦——widget 只发命令，不 include 本文件。

#include "base/common/lifecycle.h"

#include <QVector>
#include <memory>

class QVariant;
class QString;

namespace nextpilot::plotscope {
namespace instantiation {
class ServicesAccessor;
}
namespace workbench {
class IEditorService;
}
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::contrib::data {

// 注册全部数据命令到 commandsRegistry，返回 token（贡献 dispose 时逐个 dispose 精确撤销）。
// editors：打开表格/激活通道要用（值捕获进 handler lambda）。
QVector<std::shared_ptr<nextpilot::plotscope::base::IDisposable>>
registerDataExplorerCommands(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor,
                             nextpilot::plotscope::workbench::IEditorService *editors);

} // namespace nextpilot::plotscope::contrib::data

#pragma once

// DataExplorer 视图层入口：数据源树 widget 工厂 + views 声明。
// 从 DataExplorerContribution.cpp 拆出，供贡献层装配视图时使用。

#include "workbench/common/views.h"
#include "workbench/services/editor/common/editorService.h"

class QWidget;

namespace nextpilot::plotscope::dataengine {
class IDataEngineService;
class IModelService;
}
namespace nextpilot::plotscope::notification {
class INotificationService;
}
namespace nextpilot::plotscope::dialogs {
class IFileDialogService;
}
namespace nextpilot::plotscope::workbench {
class IContextMenuService;
}

namespace nextpilot::plotscope::contrib::data {

// 构造数据源树 widget。editors 可为 nullptr（仅双击降级开表时用到）；parent 为停靠宿主。
// service/notify 由调用方经契约解析后传入，widget 不读进程级全局函数；notify 可为 nullptr（headless）。
// contextMenu 由贡献层经 DI 注入：右键统一走工作台 IContextMenuService（对位基准 showContextMenu，
// 业务菜单项组装为 base::IAction[]/SubmenuAction，不再用自造 QMenu）。
QWidget *createDataSourceTree(nextpilot::plotscope::workbench::IEditorService *editors,
                              nextpilot::plotscope::dataengine::IDataEngineService *service,
                              nextpilot::plotscope::dataengine::IModelService *models,
                              nextpilot::plotscope::notification::INotificationService *notify,
                              nextpilot::plotscope::dialogs::IFileDialogService *fileDialogs,
                              nextpilot::plotscope::workbench::IContextMenuService *contextMenu, QWidget *parent);

// headless/单测便捷重载：未注入右键服务（widget 正常展示，右键交互为 no-op）。
inline QWidget *createDataSourceTree(nextpilot::plotscope::workbench::IEditorService *editors,
                                     nextpilot::plotscope::dataengine::IDataEngineService *service,
                                     nextpilot::plotscope::dataengine::IModelService *models,
                                     nextpilot::plotscope::notification::INotificationService *notify,
                                     nextpilot::plotscope::dialogs::IFileDialogService *fileDialogs, QWidget *parent)
{
    return createDataSourceTree(editors, service, models, notify, fileDialogs, nullptr, parent);
}

// 数据集树容器的 viewsContainers/views 声明（对位 VSCode contributes.views）。
nextpilot::plotscope::workbench::IExtensionContributions declaredViews();

} // namespace nextpilot::plotscope::contrib::data

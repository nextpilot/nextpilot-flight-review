#pragma once

// 产品身份描述（一份 spec 定义一个产品）。
//
// 为什么工作台不能认产品名：
//   工作台（ps_workbench_browser）是可复用骨架，同一套工作台要能起完整产品与空工作台第二产品。
//   凡是"这个产品叫什么、默认摆哪些视图、装哪些模块"的知识，全部收进本结构，
//   由组合根（exe / 装配层）填好后注入工作台；工作台代码里**不允许出现产品常量分支**
// （没有 `if (product == "bare")` 这类判断）。
//
// 本文件只放产品身份数据与工厂声明（值语义），无 QWidget、无运行态，headless 可用；不反向依赖 workbench。

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <optional>

namespace nextpilot::plotscope::product {

// 默认布局里的一条视图占位：装配时打开哪个 view。
//   · viewId 为空：该区只放空态占位，不打开任何视图；
//   · 视图未声明/未注册时打开返回 nullptr，工作台安全跳过，不算错误；
//   · raiseAfter：装配后把该视图置前（如完整产品默认停在终端页签）。
// 面板类型字段为 viewId；落区字段退场——落区只来自
// contributes.viewsContainers[].area（工作台 openView 按声明解析），占位不带落区。
struct ProductPanelPlacement
{
    QString viewId;
    QString title; // 可选标题覆盖；空 = 取视图自注册标题
    bool raiseAfter = false;
};

// 一份产品的完整身份：工作台只从这里取身份文案、默认布局与模块清单。
struct IProductConfiguration
{
    // 产品稳定标识（小写 id，如 "plotscope" / "plotscope-minimal"）；默认文件名等派生值用它。
    QString id;
    // 显示名：窗口标题 / 关于页主名。
    QString displayName;
    // 版本号（空 = 不显示版本）。
    QString version;
    // 工作区文件夹（VSCode `--folder-uri` / 位置参数对位）；空 = 无工作区，由使用方回退。
    // 只由组合根填值，不经过 JSON 反序列化，缺省即空字符串。
    QString workspaceFolder;
    // 报告默认标题（空 = 回落 displayName）。
    QString reportTitle;
    // 关于页的用途说明（19b：身份文案归产品，工作台零硬编码业务描述）。
    // 空 = 关于页只显示名称与版本，不显示用途段。
    QString aboutText;
    // 默认视图布局：工作台按此清单依次请求视图；空清单 = 全空态占位。
    QList<ProductPanelPlacement> defaultPanels;
    // 模块清单（mod.* id）：装配层据此装载模块；工作台不遍历、不解析。
    QStringList moduleIds;
};

// 对位基准 product.ts:10 IPackageConfiguration（package.json 的版本/依赖面）。
struct IPackageConfiguration
{
    QString version;
    std::optional<QString> copilotRuntimeVersion;
    std::optional<QVariant> dependencies; // Readonly<Record<string,string>>
};

} // namespace nextpilot::plotscope::product

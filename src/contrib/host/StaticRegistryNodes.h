#pragma once

// M2.8 R4：static 注册表的**节点宿主**（host 层持有——libs 边界守卫禁止 Meyers
// 单例进 libs；docs/roadmap/M2.8-Registry整改.md §2.6 拍板 4「static 注册表由 host
// 装配时显构造上树」）。
//
// 各节点的数据全部读各自注册表的纯值存储；QObject 实例只在 host 装配期（main 内）
// 构造，静态初始化期不触达。生命周期归组合根（QObject 父子树），树侧只存
// QPointer 弱引用，析构自动摘除——树不托管 static 节点生命周期（红线 4）。
//
// count/keys 每次调用实时读表：静态表装满后只读，将来接 M3 插件运行期增删时
// 节点视图自动跟随，无需信号（diag 面板刷新即见最新）。

#include "ParserService.h"
#include "RecordingBackend.h"
#include "RecordingFormat.h"
#include "RegistryNode.h"
#include "RegistryTree.h"

#include <QStringList>

namespace nextpilot::plotscope::host {

// 解析器节点：解析器清单经节点间接可枚举（diag.registries 用）。
// 混合表视图——builtin 静态自注册 + M3 插件运行期增删，实时读表。
class ParserNode : public nextpilot::plotscope::workbench::RegistryNode
{
public:
    explicit ParserNode(nextpilot::plotscope::workbench::RegistryTree &tree, QObject *parent = nullptr)
        : RegistryNode(tree, nextpilot::plotscope::workbench::RegistryKind::Parser, QStringLiteral("解析器"), parent)
    {
    }

    int count() const override { return nextpilot::plotscope::parser::ParserService::count(); }
    QStringList keysAsStrings() const override { return nextpilot::plotscope::parser::ParserService::ids(); }
};

// 录制格式节点：格式清单经节点间接可枚举（diag.registries 用）。
class RecordingFormatNode : public nextpilot::plotscope::workbench::RegistryNode
{
public:
    explicit RecordingFormatNode(nextpilot::plotscope::workbench::RegistryTree &tree, QObject *parent = nullptr)
        : RegistryNode(tree, nextpilot::plotscope::workbench::RegistryKind::RecordingFormat, QStringLiteral("录制格式"),
                       parent)
    {
    }

    int count() const override { return nextpilot::plotscope::rec::RecordingFormatRegistry::count(); }
    QStringList keysAsStrings() const override { return nextpilot::plotscope::rec::RecordingFormatRegistry::keys(); }
};

// 录制后端节点：后端清单经节点间接可枚举（diag.registries 用）。
class RecordingBackendNode : public nextpilot::plotscope::workbench::RegistryNode
{
public:
    explicit RecordingBackendNode(nextpilot::plotscope::workbench::RegistryTree &tree, QObject *parent = nullptr)
        : RegistryNode(tree, nextpilot::plotscope::workbench::RegistryKind::RecordingBackend,
                       QStringLiteral("录制后端"), parent)
    {
    }

    int count() const override { return nextpilot::plotscope::rec::RecordingBackendRegistry::count(); }
    QStringList keysAsStrings() const override { return nextpilot::plotscope::rec::RecordingBackendRegistry::keys(); }
};

} // namespace nextpilot::plotscope::host

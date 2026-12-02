#pragma once

// 视图/容器声明登记表。对位 VSCode `ViewsRegistry`
// （`src/vs/workbench/common/views.ts`，`class ViewsRegistry extends Disposable`）：
// registerViewContainer / deregisterViewContainer / registerViews / deregisterViews /
// getViewContainers / getViews。
//
// 仓内差异（不把未实现的能力写成已有）：
// - VSCode 按 `ViewContainerLocation` 建位置索引、支持 `registerViews2` 批量登记；
//   本仓声明随 `ContributesDoc` 整份登记，位置由 `ContributedViewContainer.area` 字段表达，
//   不单独维护 location 表。
// - VSCode 的 `ViewDescriptorService`（容器/视图位置、可见性、`moveViewToLocation`）本仓
//   没有消费者，未引入（不造空壳）。

#include "workbench/common/contributions/ContributionParser.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

class ViewsRegistry
{
public:
    // 跨 owner 全局 id 唯一（容器 id / view id）。与既有声明冲突时返回 false 并告警。
    bool validate(const ContributesDoc &doc, const QString &owner) const;

    // 调用方负责先 validate：这里不再重复校验，避免同一冲突告警两次。
    void declare(const ContributesDoc &doc, const QString &owner);

    // 按 owner 整批撤（VSCode `deregisterViews` / `deregisterViewContainer` 的整批形状）。
    void undeclare(const QString &owner);

    QList<ContributedViewContainer> containersOf(const QString &owner) const;
    QList<ContributedView> viewsOf(const QString &owner) const;
    QList<ContributedViewContainer> allContainers() const { return m_containers; }
    QList<ContributedView> allViews() const { return m_views; }
    // 容器内视图，按 order 升序、同 order 按 id 稳定排序。
    QList<ContributedView> viewsIn(const QString &containerId) const;
    QStringList declaredOwners() const { return m_ownerOrder; }

private:
    QList<ContributedViewContainer> m_containers;
    QList<ContributedView> m_views;
    QList<QString> m_ownerOrder;
};

} // namespace nextpilot::plotscope::workbench

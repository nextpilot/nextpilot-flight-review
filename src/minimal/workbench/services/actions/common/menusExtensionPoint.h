#pragma once

// menusExtensionPoint.h —— 对位 VSCode workbench/services/actions/common/menusExtensionPoint.ts。
// 已按基准归位到 workbench/services/actions/common（PR534 后 A 类清零批次）。
// 唯一职责：place key（contributes.menus 的键原串）→ MenuId（不透明 id）的映射表。
// 基准里这张表是 place→MenuId 的唯一真源（menusExtensionPoint.ts:82 explorer/context、
// :93 editor/title/context）；registerContributedMenus 与 place 白名单都以它求值，
// 不再各写一份枚举。MenuId 值取 actions.h 的 MenuId 静态成员（对位基准 new MenuId('...')）。
// actions.h 仍在 platform/actions/common（对位基准 platform/actions/common/actions.ts），此处
// 按基准跨层向下依赖 L1 机制库，不构成倒挂。

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

// place key 原串 → MenuId 不透明 id；未知 place 返回空串。
QString menuIdForPlace(const QString &place);

// place 白名单（对位基准菜单扩展点登记的 place 集合）：已知 place 才进 menuRegistry。
bool isKnownMenuPlace(const QString &place);

// 全部已知 place（供诊断/白名单求值，避免两处手写枚举）。
QStringList knownMenuPlaces();

} // namespace nextpilot::plotscope::workbench

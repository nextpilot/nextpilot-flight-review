#pragma once

// menusExtensionPoint.h —— 对位 VSCode workbench/services/actions/common/menusExtensionPoint.ts。
// 已按基准归位到 workbench/services/actions/common（PR534 后 A 类清零批次）。
// 基准唯一职责：place key（contributes.menus 的键原串）→ MenuId（不透明 id）的映射表，
// 由 registerContributedMenus 与 place 校验共同以求值，不再各写一份枚举。
//
// 表的承载位置见 platform/actions/common/actions.h 的说明：声明层要认 place，
// 表随 MenuId 放在 platform/actions/common，本文件只保留基准路径与 include 语义，
// 让 workbench 侧消费者继续按基准路径取这三个函数。

#include "platform/actions/common/actions.h"

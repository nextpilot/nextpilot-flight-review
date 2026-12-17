#pragma once

// menuService.h —— 对位 VSCode `src/vs/platform/actions/common/menuService.ts`
// （1.148.0，commit 661626d0）的类声明 home。
//
// 基准出处：menuService.ts:20 `export class MenuService extends Disposable implements IMenuService`。
// 基准本文件只定义实现类、不定义接口：`IMenuService` 的 home 是 actions.ts:437-470，
// 因此本头 include actions.h 取接口与 MenuItemAction，不反向把接口搬到这里。
//
// 承载差异（登记）：
//   1. 基准的 `createMenu` 直接返回 `IMenu`（IDisposable + getActions + onDidChange）；
//      C++ 侧 IMenu 由 unique_ptr 持有（RAII 析构对位 IDisposable.dispose）。
//   2. 基准 MenuService 的事件面（onDidChange / onDidChangeMenu）由 MenuInfo 的订阅承载，
//      本仓 ContextMenuService 每次按 menuId 现场求值，故类声明只有两个纯虚覆盖。

#include "platform/actions/common/actions.h"

#include <memory>

namespace nextpilot::plotscope::workbench {

namespace actions {

// 对位基准 menuService.ts:20 `class MenuService extends Disposable implements IMenuService`。
// 服务实现随基准 home 落本文件，注册在 workbench.common.main.cpp。
class MenuService final : public IMenuService
{
public:
    std::unique_ptr<IMenu> createMenu(const QString &menuId, commands::IContextKeyService *context) override;
    QList<MenuItemAction> getMenuActions(const QString &menuId, commands::IContextKeyService *context) override;
};

} // namespace actions

} // namespace nextpilot::plotscope::workbench

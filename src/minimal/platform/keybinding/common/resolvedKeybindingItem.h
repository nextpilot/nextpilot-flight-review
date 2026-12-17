#pragma once

// 对位 VSCode `src/vs/platform/keybinding/common/resolvedKeybindingItem.ts`（VSCode 1.148.0）。
//
// 语言映射：
//   - `ResolvedKeybinding | undefined` → `std::shared_ptr<const base::ResolvedKeybinding>` 空指针承载 undefined。
//   - `string | null`（command / extensionId）→ `std::optional<QString>`。
//   - `any`（commandArgs）→ `QVariant`。
//   - `ContextKeyExpression` → `contextkey::ContextKeyExpression`。
//   - `chords: string[]`：基准同时接 `getDispatchChords()` 与 `getSingleModifierDispatchChords()`
//     （后者的元素是 `'ctrl' | 'shift' | 'alt' | 'meta'` 字符串字面量联合），两侧都落成 `QStringList`
//     （单修饰键字面量按枚举名转成同样的串）。

#include "base/common/keybindings.h"
#include "platform/contextkey/common/contextkey.h"

#include <QVariant>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::keybinding {

// 对位 resolvedKeybindingItem.ts:10 ResolvedKeybindingItem。
class ResolvedKeybindingItem
{
public:
    ResolvedKeybindingItem(std::shared_ptr<const base::ResolvedKeybinding> resolvedKeybinding,
                           const std::optional<QString> &command, const QVariant &commandArgs,
                           const contextkey::ContextKeyExpression &when, bool isDefault,
                           const std::optional<QString> &extensionId, bool isBuiltinExtension, bool systemWide = false);

    std::shared_ptr<const base::ResolvedKeybinding> resolvedKeybinding;
    QStringList chords;
    bool bubble;
    std::optional<QString> command;
    QVariant commandArgs;
    contextkey::ContextKeyExpression when;
    bool isDefault;
    std::optional<QString> extensionId;
    bool isBuiltinExtension;
    // 对位基准 systemWide：该键位是否经 keybindings.json 声明为系统级（OS 全局）快捷键。
    // 只有用户键位可能为 true；默认键位与扩展键位恒为 false。
    bool systemWide;
};

// 对位 resolvedKeybindingItem.ts:47 toEmptyArrayIfContainsNull。
QStringList toEmptyArrayIfContainsNull(const std::vector<std::optional<QString>> &arr);

} // namespace nextpilot::plotscope::keybinding

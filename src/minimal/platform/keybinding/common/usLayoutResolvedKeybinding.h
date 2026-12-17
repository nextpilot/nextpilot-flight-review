#pragma once

// 对位 VSCode `src/vs/platform/keybinding/common/usLayoutResolvedKeybinding.ts`（VSCode 1.148.0）。
//
// 语言映射：
//   - `string | null` → `std::optional<QString>`；`Keybinding | null` 的 chord 元素在 C++ 侧以
//     `std::shared_ptr<base::Chord>` 承载，`_toKeyCodeChord` 收该指针、返回 `std::optional<KeyCodeChord>`。
//   - `chord instanceof KeyCodeChord` → `dynamic_cast` 判定。

#include "base/common/keyCodes.h"
#include "base/common/keybindings.h"
#include "base/common/platform.h"
#include "platform/keybinding/common/baseResolvedKeybinding.h"

#include <QString>

#include <memory>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::keybinding {

// 对位 usLayoutResolvedKeybinding.ts:15 USLayoutResolvedKeybinding。
// 不要自行实例化：管道经 KeybindingService 取带当前键盘布局信息的 ResolvedKeybinding。
class USLayoutResolvedKeybinding final : public BaseResolvedKeybinding<base::KeyCodeChord>
{
public:
    USLayoutResolvedKeybinding(const std::vector<base::KeyCodeChord> &chords, base::OperatingSystem os);

    // 对位 usLayoutResolvedKeybinding.ts:71 getDispatchStr。
    static std::optional<QString> getDispatchStr(const base::KeyCodeChord &chord);

    // 对位 usLayoutResolvedKeybinding.ts:187 resolveKeybinding：chord 全可换算成 keycode 才产出，否则空数组。
    static std::vector<std::shared_ptr<USLayoutResolvedKeybinding>>
    resolveKeybinding(const base::Keybinding &keybinding, base::OperatingSystem os);

protected:
    std::optional<QString> _getLabel(const base::KeyCodeChord &chord) const override;
    std::optional<QString> _getAriaLabel(const base::KeyCodeChord &chord) const override;
    std::optional<QString> _getElectronAccelerator(const base::KeyCodeChord &chord) const override;
    std::optional<QString> _getUserSettingsLabel(const base::KeyCodeChord &chord) const override;
    bool _isWYSIWYG(const base::KeyCodeChord &chord) const override;
    std::optional<QString> _getChordDispatch(const base::KeyCodeChord &chord) const override;
    std::optional<base::SingleModifierChord>
    _getSingleModifierChordDispatch(const base::KeyCodeChord &keybinding) const override;

private:
    QString _keyCodeToUILabel(base::KeyCode keyCode) const;

    // 返回值需检查是否为 KeyCode::Unknown。
    static base::KeyCode _scanCodeToKeyCode(base::ScanCode scanCode);
    static std::optional<base::KeyCodeChord> _toKeyCodeChord(const std::shared_ptr<base::Chord> &chord);
};

} // namespace nextpilot::plotscope::keybinding

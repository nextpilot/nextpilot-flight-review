#include "platform/keybinding/common/usLayoutResolvedKeybinding.h"

#include "platform/keybinding/common/resolvedKeybindingItem.h"

namespace nextpilot::plotscope::keybinding {

USLayoutResolvedKeybinding::USLayoutResolvedKeybinding(const std::vector<base::KeyCodeChord> &chords,
                                                       base::OperatingSystem os)
    : BaseResolvedKeybinding<base::KeyCodeChord>(os, chords)
{
}

QString USLayoutResolvedKeybinding::_keyCodeToUILabel(base::KeyCode keyCode) const
{
    if (_os == base::OperatingSystem::Macintosh)
    {
        switch (keyCode)
        {
            case base::KeyCode::LeftArrow: return QStringLiteral("←");
            case base::KeyCode::UpArrow: return QStringLiteral("↑");
            case base::KeyCode::RightArrow: return QStringLiteral("→");
            case base::KeyCode::DownArrow: return QStringLiteral("↓");
            default: break;
        }
    }
    return base::KeyCodeUtils::toString(keyCode);
}

std::optional<QString> USLayoutResolvedKeybinding::_getLabel(const base::KeyCodeChord &chord) const
{
    if (chord.isDuplicateModifierCase())
    {
        return QString();
    }
    return _keyCodeToUILabel(chord.keyCode());
}

std::optional<QString> USLayoutResolvedKeybinding::_getAriaLabel(const base::KeyCodeChord &chord) const
{
    if (chord.isDuplicateModifierCase())
    {
        return QString();
    }
    return base::KeyCodeUtils::toString(chord.keyCode());
}

std::optional<QString> USLayoutResolvedKeybinding::_getElectronAccelerator(const base::KeyCodeChord &chord) const
{
    return base::KeyCodeUtils::toElectronAccelerator(chord.keyCode());
}

std::optional<QString> USLayoutResolvedKeybinding::_getUserSettingsLabel(const base::KeyCodeChord &chord) const
{
    if (chord.isDuplicateModifierCase())
    {
        return QString();
    }
    const QString result = base::KeyCodeUtils::toUserSettingsUS(chord.keyCode());
    return result.isEmpty() ? result : result.toLower();
}

bool USLayoutResolvedKeybinding::_isWYSIWYG(const base::KeyCodeChord &) const { return true; }

std::optional<QString> USLayoutResolvedKeybinding::_getChordDispatch(const base::KeyCodeChord &chord) const
{
    return USLayoutResolvedKeybinding::getDispatchStr(chord);
}

// 对位 usLayoutResolvedKeybinding.ts:71 getDispatchStr：修饰键顺序 ctrl+shift+alt+meta，主键取 UI 串。
std::optional<QString> USLayoutResolvedKeybinding::getDispatchStr(const base::KeyCodeChord &chord)
{
    if (chord.isModifierKey())
    {
        return std::nullopt;
    }
    QString result;

    if (chord.ctrlKey())
    {
        result += QStringLiteral("ctrl+");
    }
    if (chord.shiftKey())
    {
        result += QStringLiteral("shift+");
    }
    if (chord.altKey())
    {
        result += QStringLiteral("alt+");
    }
    if (chord.metaKey())
    {
        result += QStringLiteral("meta+");
    }
    result += base::KeyCodeUtils::toString(chord.keyCode());

    return result;
}

std::optional<base::SingleModifierChord>
USLayoutResolvedKeybinding::_getSingleModifierChordDispatch(const base::KeyCodeChord &keybinding) const
{
    if (keybinding.keyCode() == base::KeyCode::Ctrl && !keybinding.shiftKey() && !keybinding.altKey() &&
        !keybinding.metaKey())
    {
        return base::SingleModifierChord::ctrl;
    }
    if (keybinding.keyCode() == base::KeyCode::Shift && !keybinding.ctrlKey() && !keybinding.altKey() &&
        !keybinding.metaKey())
    {
        return base::SingleModifierChord::shift;
    }
    if (keybinding.keyCode() == base::KeyCode::Alt && !keybinding.ctrlKey() && !keybinding.shiftKey() &&
        !keybinding.metaKey())
    {
        return base::SingleModifierChord::alt;
    }
    if (keybinding.keyCode() == base::KeyCode::Meta && !keybinding.ctrlKey() && !keybinding.shiftKey() &&
        !keybinding.altKey())
    {
        return base::SingleModifierChord::meta;
    }
    return std::nullopt;
}

// 对位 usLayoutResolvedKeybinding.ts:113 _scanCodeToKeyCode：先查不可变表，布局相关项按 US 布局直映。
base::KeyCode USLayoutResolvedKeybinding::_scanCodeToKeyCode(base::ScanCode scanCode)
{
    const base::KeyCode immutableKeyCode =
        base::IMMUTABLE_CODE_TO_KEY_CODE.at(static_cast<std::size_t>(static_cast<int>(scanCode)));
    if (immutableKeyCode != base::KeyCode::DependsOnKbLayout)
    {
        return immutableKeyCode;
    }

    switch (scanCode)
    {
        case base::ScanCode::KeyA: return base::KeyCode::KeyA;
        case base::ScanCode::KeyB: return base::KeyCode::KeyB;
        case base::ScanCode::KeyC: return base::KeyCode::KeyC;
        case base::ScanCode::KeyD: return base::KeyCode::KeyD;
        case base::ScanCode::KeyE: return base::KeyCode::KeyE;
        case base::ScanCode::KeyF: return base::KeyCode::KeyF;
        case base::ScanCode::KeyG: return base::KeyCode::KeyG;
        case base::ScanCode::KeyH: return base::KeyCode::KeyH;
        case base::ScanCode::KeyI: return base::KeyCode::KeyI;
        case base::ScanCode::KeyJ: return base::KeyCode::KeyJ;
        case base::ScanCode::KeyK: return base::KeyCode::KeyK;
        case base::ScanCode::KeyL: return base::KeyCode::KeyL;
        case base::ScanCode::KeyM: return base::KeyCode::KeyM;
        case base::ScanCode::KeyN: return base::KeyCode::KeyN;
        case base::ScanCode::KeyO: return base::KeyCode::KeyO;
        case base::ScanCode::KeyP: return base::KeyCode::KeyP;
        case base::ScanCode::KeyQ: return base::KeyCode::KeyQ;
        case base::ScanCode::KeyR: return base::KeyCode::KeyR;
        case base::ScanCode::KeyS: return base::KeyCode::KeyS;
        case base::ScanCode::KeyT: return base::KeyCode::KeyT;
        case base::ScanCode::KeyU: return base::KeyCode::KeyU;
        case base::ScanCode::KeyV: return base::KeyCode::KeyV;
        case base::ScanCode::KeyW: return base::KeyCode::KeyW;
        case base::ScanCode::KeyX: return base::KeyCode::KeyX;
        case base::ScanCode::KeyY: return base::KeyCode::KeyY;
        case base::ScanCode::KeyZ: return base::KeyCode::KeyZ;
        case base::ScanCode::Digit1: return base::KeyCode::Digit1;
        case base::ScanCode::Digit2: return base::KeyCode::Digit2;
        case base::ScanCode::Digit3: return base::KeyCode::Digit3;
        case base::ScanCode::Digit4: return base::KeyCode::Digit4;
        case base::ScanCode::Digit5: return base::KeyCode::Digit5;
        case base::ScanCode::Digit6: return base::KeyCode::Digit6;
        case base::ScanCode::Digit7: return base::KeyCode::Digit7;
        case base::ScanCode::Digit8: return base::KeyCode::Digit8;
        case base::ScanCode::Digit9: return base::KeyCode::Digit9;
        case base::ScanCode::Digit0: return base::KeyCode::Digit0;
        case base::ScanCode::Minus: return base::KeyCode::Minus;
        case base::ScanCode::Equal: return base::KeyCode::Equal;
        case base::ScanCode::BracketLeft: return base::KeyCode::BracketLeft;
        case base::ScanCode::BracketRight: return base::KeyCode::BracketRight;
        case base::ScanCode::Backslash: return base::KeyCode::Backslash;
        case base::ScanCode::IntlHash: return base::KeyCode::Unknown; // missing
        case base::ScanCode::Semicolon: return base::KeyCode::Semicolon;
        case base::ScanCode::Quote: return base::KeyCode::Quote;
        case base::ScanCode::Backquote: return base::KeyCode::Backquote;
        case base::ScanCode::Comma: return base::KeyCode::Comma;
        case base::ScanCode::Period: return base::KeyCode::Period;
        case base::ScanCode::Slash: return base::KeyCode::Slash;
        case base::ScanCode::IntlBackslash: return base::KeyCode::IntlBackslash;
        default: break;
    }
    return base::KeyCode::Unknown;
}

std::optional<base::KeyCodeChord> USLayoutResolvedKeybinding::_toKeyCodeChord(const std::shared_ptr<base::Chord> &chord)
{
    if (!chord)
    {
        return std::nullopt;
    }
    if (const auto *keyCodeChord = dynamic_cast<const base::KeyCodeChord *>(chord.get()))
    {
        return *keyCodeChord;
    }
    const auto *scanCodeChord = dynamic_cast<const base::ScanCodeChord *>(chord.get());
    if (!scanCodeChord)
    {
        return std::nullopt;
    }
    const base::KeyCode keyCode = _scanCodeToKeyCode(scanCodeChord->scanCode());
    if (keyCode == base::KeyCode::Unknown)
    {
        return std::nullopt;
    }
    return base::KeyCodeChord(chord->ctrlKey(), chord->shiftKey(), chord->altKey(), chord->metaKey(), keyCode);
}

std::vector<std::shared_ptr<USLayoutResolvedKeybinding>>
USLayoutResolvedKeybinding::resolveKeybinding(const base::Keybinding &keybinding, base::OperatingSystem os)
{
    std::vector<base::KeyCodeChord> chords;
    for (const std::shared_ptr<base::Chord> &chord : keybinding.chords())
    {
        const std::optional<base::KeyCodeChord> keyCodeChord = _toKeyCodeChord(chord);
        if (!keyCodeChord)
        {
            // 任一 chord 无法换算：整条键位作废（对位 toEmptyArrayIfContainsNull 的清空语义）
            chords.clear();
            break;
        }
        chords.push_back(*keyCodeChord);
    }

    if (!chords.empty())
    {
        std::vector<std::shared_ptr<USLayoutResolvedKeybinding>> result;
        result.push_back(std::make_shared<USLayoutResolvedKeybinding>(chords, os));
        return result;
    }
    return {};
}

} // namespace nextpilot::plotscope::keybinding

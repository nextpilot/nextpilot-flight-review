#pragma once

// 对位 VSCode `src/vs/base/common/keybindings.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件已搬：
//   - `BinaryKeybindingsMask`（keybindings.ts:24-30）
//   - `decodeKeybinding`（:32-55）、`createSimpleKeybinding`（:57-71）
//   - `Modifiers`（:73-78）、`KeyCodeChord`（:83-137）、`ScanCodeChord`（:142-186）
//   - `Chord`（:188）、`Keybinding`（:193-226）
//   - `ResolvedChord`（:228-237）、`SingleModifierChord`（:239）
//   - `ResolvedKeybinding`（:244-284）
//
// 语言承载差异（如实标注）：
//   - 基准 `interface Modifiers` 的 readonly 字段 → C++ 同名无参只读方法（纯虚）。
//   - 基准 `type Chord = KeyCodeChord | ScanCodeChord` → C++ 抽象基类 `Chord`（继承 `Modifiers`），
//     把两类的 `equals` / `getHashCode` 提为纯虚，判别式靠 `dynamic_cast`。该基类声明前移到两个
//     子类之前（基准把它放在其后），因为 C++ 派生需要完整基类。
//   - 基准 `number | number[]` 的 union 入参 → 两个 `decodeKeybinding` 重载。
//   - 基准返回 `Keybinding | null` → `std::optional<Keybinding>`；`string | null` →
//     `std::optional<QString>`；`(string | null)[]` → `std::vector<std::optional<QString>>`。
//   - 基准 `SingleModifierChord` 是字符串字面量 union → C++ `enum class`，成员名相同。
//   - `Keybinding` 的 `chords: Chord[]` → `std::vector<std::shared_ptr<Chord>>`（Chord 是多态基类），
//     `KeyCodeChord::toKeybinding` 里的单元素数组用 `std::make_shared` 构造。
//   - `Keybinding` 构造的空数组断言走 `foundation::illegalArgument`（errors.ts:256）。

#include "base/common/errors.h"
#include "base/common/keyCodes.h"
#include "base/common/platform.h"

#include <QString>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

using nextpilot::plotscope::foundation::platform::OperatingSystem;

// keybindings.ts:24 `const enum BinaryKeybindingsMask`
// ```
//    1111 11
//    5432 1098 7654 3210
//    ---- CSAW KKKK KKKK
//  C = bit 11 = ctrlCmd flag
//  S = bit 10 = shift flag
//  A = bit 9 = alt flag
//  W = bit 8 = winCtrl flag
//  K = bits 0-7 = key code
// ```
enum class BinaryKeybindingsMask : unsigned int
{
    CtrlCmd = (1u << 11),
    Shift = (1u << 10),
    Alt = (1u << 9),
    WinCtrl = (1u << 8),
    KeyCode = 0x000000FFu
};

class Keybinding;

// keybindings.ts:73 `export interface Modifiers`
class Modifiers
{
public:
    virtual ~Modifiers() = default;

    virtual bool ctrlKey() const = 0;
    virtual bool shiftKey() const = 0;
    virtual bool altKey() const = 0;
    virtual bool metaKey() const = 0;
};

// keybindings.ts:188 `export type Chord = KeyCodeChord | ScanCodeChord`
class Chord : public Modifiers
{
public:
    ~Chord() override = default;

    virtual bool equals(const Chord &other) const = 0;
    virtual QString getHashCode() const = 0;
};

/**
 * Represents a chord which uses the `keyCode` field of keyboard events.
 * A chord is a combination of keys pressed simultaneously.
 */
// keybindings.ts:83 `export class KeyCodeChord implements Modifiers`
class KeyCodeChord : public Chord
{
public:
    KeyCodeChord(bool ctrlKey, bool shiftKey, bool altKey, bool metaKey, KeyCode keyCode);

    bool ctrlKey() const override;
    bool shiftKey() const override;
    bool altKey() const override;
    bool metaKey() const override;
    KeyCode keyCode() const;

    bool equals(const Chord &other) const override;
    QString getHashCode() const override;
    bool isModifierKey() const;
    Keybinding toKeybinding() const;

    /**
     * Does this keybinding refer to the key code of a modifier and it also has the modifier flag?
     */
    bool isDuplicateModifierCase() const;

private:
    bool _ctrlKey;
    bool _shiftKey;
    bool _altKey;
    bool _metaKey;
    KeyCode _keyCode;
};

/**
 * Represents a chord which uses the `code` field of keyboard events.
 * A chord is a combination of keys pressed simultaneously.
 */
// keybindings.ts:142 `export class ScanCodeChord implements Modifiers`
class ScanCodeChord : public Chord
{
public:
    ScanCodeChord(bool ctrlKey, bool shiftKey, bool altKey, bool metaKey, ScanCode scanCode);

    bool ctrlKey() const override;
    bool shiftKey() const override;
    bool altKey() const override;
    bool metaKey() const override;
    ScanCode scanCode() const;

    bool equals(const Chord &other) const override;
    QString getHashCode() const override;

    /**
     * Does this keybinding refer to the key code of a modifier and it also has the modifier flag?
     */
    bool isDuplicateModifierCase() const;

private:
    bool _ctrlKey;
    bool _shiftKey;
    bool _altKey;
    bool _metaKey;
    ScanCode _scanCode;
};

inline KeyCodeChord::KeyCodeChord(bool ctrlKey, bool shiftKey, bool altKey, bool metaKey, KeyCode keyCode)
    : _ctrlKey(ctrlKey), _shiftKey(shiftKey), _altKey(altKey), _metaKey(metaKey), _keyCode(keyCode)
{
}

inline bool KeyCodeChord::ctrlKey() const { return _ctrlKey; }

inline bool KeyCodeChord::shiftKey() const { return _shiftKey; }

inline bool KeyCodeChord::altKey() const { return _altKey; }

inline bool KeyCodeChord::metaKey() const { return _metaKey; }

inline KeyCode KeyCodeChord::keyCode() const { return _keyCode; }

inline bool KeyCodeChord::equals(const Chord &other) const
{
    const auto *typed = dynamic_cast<const KeyCodeChord *>(&other);
    return typed != nullptr && _ctrlKey == typed->_ctrlKey && _shiftKey == typed->_shiftKey &&
           _altKey == typed->_altKey && _metaKey == typed->_metaKey && _keyCode == typed->_keyCode;
}

inline QString KeyCodeChord::getHashCode() const
{
    const QString ctrl = _ctrlKey ? QStringLiteral("1") : QStringLiteral("0");
    const QString shift = _shiftKey ? QStringLiteral("1") : QStringLiteral("0");
    const QString alt = _altKey ? QStringLiteral("1") : QStringLiteral("0");
    const QString meta = _metaKey ? QStringLiteral("1") : QStringLiteral("0");
    return QStringLiteral("K") + ctrl + shift + alt + meta + QString::number(static_cast<int>(_keyCode));
}

inline bool KeyCodeChord::isModifierKey() const
{
    return _keyCode == KeyCode::Unknown || _keyCode == KeyCode::Ctrl || _keyCode == KeyCode::Meta ||
           _keyCode == KeyCode::Alt || _keyCode == KeyCode::Shift;
}

inline bool KeyCodeChord::isDuplicateModifierCase() const
{
    return (_ctrlKey && _keyCode == KeyCode::Ctrl) || (_shiftKey && _keyCode == KeyCode::Shift) ||
           (_altKey && _keyCode == KeyCode::Alt) || (_metaKey && _keyCode == KeyCode::Meta);
}

inline ScanCodeChord::ScanCodeChord(bool ctrlKey, bool shiftKey, bool altKey, bool metaKey, ScanCode scanCode)
    : _ctrlKey(ctrlKey), _shiftKey(shiftKey), _altKey(altKey), _metaKey(metaKey), _scanCode(scanCode)
{
}

inline bool ScanCodeChord::ctrlKey() const { return _ctrlKey; }

inline bool ScanCodeChord::shiftKey() const { return _shiftKey; }

inline bool ScanCodeChord::altKey() const { return _altKey; }

inline bool ScanCodeChord::metaKey() const { return _metaKey; }

inline ScanCode ScanCodeChord::scanCode() const { return _scanCode; }

inline bool ScanCodeChord::equals(const Chord &other) const
{
    const auto *typed = dynamic_cast<const ScanCodeChord *>(&other);
    return typed != nullptr && _ctrlKey == typed->_ctrlKey && _shiftKey == typed->_shiftKey &&
           _altKey == typed->_altKey && _metaKey == typed->_metaKey && _scanCode == typed->_scanCode;
}

inline QString ScanCodeChord::getHashCode() const
{
    const QString ctrl = _ctrlKey ? QStringLiteral("1") : QStringLiteral("0");
    const QString shift = _shiftKey ? QStringLiteral("1") : QStringLiteral("0");
    const QString alt = _altKey ? QStringLiteral("1") : QStringLiteral("0");
    const QString meta = _metaKey ? QStringLiteral("1") : QStringLiteral("0");
    return QStringLiteral("S") + ctrl + shift + alt + meta + QString::number(static_cast<int>(_scanCode));
}

inline bool ScanCodeChord::isDuplicateModifierCase() const
{
    return (_ctrlKey && (_scanCode == ScanCode::ControlLeft || _scanCode == ScanCode::ControlRight)) ||
           (_shiftKey && (_scanCode == ScanCode::ShiftLeft || _scanCode == ScanCode::ShiftRight)) ||
           (_altKey && (_scanCode == ScanCode::AltLeft || _scanCode == ScanCode::AltRight)) ||
           (_metaKey && (_scanCode == ScanCode::MetaLeft || _scanCode == ScanCode::MetaRight));
}

/**
 * A keybinding is a sequence of chords.
 */
// keybindings.ts:193 `export class Keybinding`
class Keybinding
{
public:
    explicit Keybinding(const std::vector<std::shared_ptr<Chord>> &chords);
    explicit Keybinding(std::vector<std::shared_ptr<Chord>> &&chords);

    const std::vector<std::shared_ptr<Chord>> &chords() const;

    QString getHashCode() const;
    bool equals(const Keybinding *other) const;

private:
    std::vector<std::shared_ptr<Chord>> _chords;
};

inline Keybinding::Keybinding(const std::vector<std::shared_ptr<Chord>> &chords) : _chords(chords)
{
    if (_chords.empty())
    {
        throw nextpilot::plotscope::foundation::illegalArgument(QStringLiteral("chords"));
    }
}

inline Keybinding::Keybinding(std::vector<std::shared_ptr<Chord>> &&chords) : _chords(std::move(chords))
{
    if (_chords.empty())
    {
        throw nextpilot::plotscope::foundation::illegalArgument(QStringLiteral("chords"));
    }
}

inline const std::vector<std::shared_ptr<Chord>> &Keybinding::chords() const { return _chords; }

inline QString Keybinding::getHashCode() const
{
    QString result;
    for (size_t i = 0, len = _chords.size(); i < len; ++i)
    {
        if (i != 0)
        {
            result += QStringLiteral(";");
        }
        result += _chords[i]->getHashCode();
    }
    return result;
}

inline bool Keybinding::equals(const Keybinding *other) const
{
    if (other == nullptr)
    {
        return false;
    }
    if (_chords.size() != other->_chords.size())
    {
        return false;
    }
    for (size_t i = 0; i < _chords.size(); ++i)
    {
        if (!_chords[i]->equals(*other->_chords[i]))
        {
            return false;
        }
    }
    return true;
}

inline Keybinding KeyCodeChord::toKeybinding() const
{
    std::vector<std::shared_ptr<Chord>> chords;
    chords.push_back(std::make_shared<KeyCodeChord>(*this));
    return Keybinding(std::move(chords));
}

// keybindings.ts:228 `export class ResolvedChord`
class ResolvedChord
{
public:
    ResolvedChord(bool ctrlKey, bool shiftKey, bool altKey, bool metaKey, const std::optional<QString> &keyLabel,
                  const std::optional<QString> &keyAriaLabel);

    bool ctrlKey() const;
    bool shiftKey() const;
    bool altKey() const;
    bool metaKey() const;
    std::optional<QString> keyLabel() const;
    std::optional<QString> keyAriaLabel() const;

private:
    bool _ctrlKey;
    bool _shiftKey;
    bool _altKey;
    bool _metaKey;
    std::optional<QString> _keyLabel;
    std::optional<QString> _keyAriaLabel;
};

inline ResolvedChord::ResolvedChord(bool ctrlKey, bool shiftKey, bool altKey, bool metaKey,
                                    const std::optional<QString> &keyLabel, const std::optional<QString> &keyAriaLabel)
    : _ctrlKey(ctrlKey), _shiftKey(shiftKey), _altKey(altKey), _metaKey(metaKey), _keyLabel(keyLabel),
      _keyAriaLabel(keyAriaLabel)
{
}

inline bool ResolvedChord::ctrlKey() const { return _ctrlKey; }

inline bool ResolvedChord::shiftKey() const { return _shiftKey; }

inline bool ResolvedChord::altKey() const { return _altKey; }

inline bool ResolvedChord::metaKey() const { return _metaKey; }

inline std::optional<QString> ResolvedChord::keyLabel() const { return _keyLabel; }

inline std::optional<QString> ResolvedChord::keyAriaLabel() const { return _keyAriaLabel; }

// keybindings.ts:239 `export type SingleModifierChord = 'ctrl' | 'shift' | 'alt' | 'meta'`
enum class SingleModifierChord
{
    ctrl,
    shift,
    alt,
    meta
};

/**
 * A resolved keybinding. Consists of one or multiple chords.
 */
// keybindings.ts:244 `export abstract class ResolvedKeybinding`
class ResolvedKeybinding
{
public:
    virtual ~ResolvedKeybinding() = default;

    /**
     * This prints the binding in a format suitable for displaying in the UI.
     */
    virtual std::optional<QString> getLabel() const = 0;
    /**
     * This prints the binding in a format suitable for ARIA.
     */
    virtual std::optional<QString> getAriaLabel() const = 0;
    /**
     * This prints the binding in a format suitable for electron's accelerators.
     * See https://github.com/electron/electron/blob/master/docs/api/accelerator.md
     */
    virtual std::optional<QString> getElectronAccelerator() const = 0;
    /**
     * This prints the binding in a format suitable for user settings.
     */
    virtual std::optional<QString> getUserSettingsLabel() const = 0;
    /**
     * Is the user settings label reflecting the label?
     */
    virtual bool isWYSIWYG() const = 0;
    /**
     * Does the keybinding consist of more than one chord?
     */
    virtual bool hasMultipleChords() const = 0;
    /**
     * Returns the chords that comprise of the keybinding.
     */
    virtual std::vector<ResolvedChord> getChords() const = 0;
    /**
     * Returns the chords as strings useful for dispatching.
     * Returns null for modifier only chords.
     * @example keybinding "Shift" -> null
     * @example keybinding ("D" with shift == true) -> "shift+D"
     */
    virtual std::vector<std::optional<QString>> getDispatchChords() const = 0;
    /**
     * Returns the modifier only chords as strings useful for dispatching.
     * Returns null for chords that contain more than one modifier or a regular key.
     * @example keybinding "Shift" -> "shift"
     * @example keybinding ("D" with shift == true") -> null
     */
    virtual std::vector<std::optional<SingleModifierChord>> getSingleModifierDispatchChords() const = 0;
};

// keybindings.ts:57 `export function createSimpleKeybinding(keybinding: number, OS): KeyCodeChord`
inline KeyCodeChord createSimpleKeybinding(unsigned keybinding, OperatingSystem OS)
{
    const bool ctrlCmd = (keybinding & static_cast<unsigned>(BinaryKeybindingsMask::CtrlCmd)) != 0;
    const bool winCtrl = (keybinding & static_cast<unsigned>(BinaryKeybindingsMask::WinCtrl)) != 0;

    const bool ctrlKey = (OS == OperatingSystem::Macintosh ? winCtrl : ctrlCmd);
    const bool shiftKey = (keybinding & static_cast<unsigned>(BinaryKeybindingsMask::Shift)) != 0;
    const bool altKey = (keybinding & static_cast<unsigned>(BinaryKeybindingsMask::Alt)) != 0;
    const bool metaKey = (OS == OperatingSystem::Macintosh ? ctrlCmd : winCtrl);
    const KeyCode keyCode = static_cast<KeyCode>(keybinding & static_cast<unsigned>(BinaryKeybindingsMask::KeyCode));

    return KeyCodeChord(ctrlKey, shiftKey, altKey, metaKey, keyCode);
}

// keybindings.ts:32 `export function decodeKeybinding(keybinding: number, OS): Keybinding | null`
inline std::optional<Keybinding> decodeKeybinding(unsigned keybinding, OperatingSystem OS)
{
    if (keybinding == 0)
    {
        return std::nullopt;
    }

    const unsigned firstChord = keybinding & 0x0000FFFFu;
    const unsigned secondChord = keybinding >> 16;

    std::vector<std::shared_ptr<Chord>> chords;
    chords.push_back(std::make_shared<KeyCodeChord>(createSimpleKeybinding(firstChord, OS)));
    if (secondChord != 0)
    {
        chords.push_back(std::make_shared<KeyCodeChord>(createSimpleKeybinding(secondChord, OS)));
    }
    return Keybinding(std::move(chords));
}

// keybindings.ts:32 `export function decodeKeybinding(keybinding: number[], OS): Keybinding | null`
inline std::optional<Keybinding> decodeKeybinding(const std::vector<unsigned> &keybinding, OperatingSystem OS)
{
    std::vector<std::shared_ptr<Chord>> chords;
    for (size_t i = 0; i < keybinding.size(); ++i)
    {
        chords.push_back(std::make_shared<KeyCodeChord>(createSimpleKeybinding(keybinding[i], OS)));
    }
    return Keybinding(std::move(chords));
}

} // namespace nextpilot::plotscope::base

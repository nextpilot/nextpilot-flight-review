#pragma once

// 对位 VSCode `src/vs/base/common/keyCodes.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件已搬：
//   - `KeyCode`（keyCodes.ts:11-226）——键盘键码枚举，值与基准一致（从 Unknown = 0 起递增）。
//   - `ScanCode`（keyCodes.ts:231-428）——keyboardEvent.code 枚举，成员次序与基准一致。
//   - `KeyMod`（keyCodes.ts:819-824）——修饰位掩码，值是基准的 `(1 << n)`。
//   - `KeyChord`（keyCodes.ts:826）、`isModifierKey`（keyCodes.ts:831）。
//
// 尚未搬（基准同一文件内，不在此虚标）：
//   - `ScanCodeUtils`（keyCodes.ts:464-468）。
//   - 字符串映射表与 `KeyCodeUtils`（keyCodes.ts:454-817），依赖 uiMap/userSettingsUSMap 等表。
//
// 语言差异：
//   - 基准 `const enum` → C++ `enum class`（限域，避免 KeyCode 名字污染命名空间）。
//   - 基准 `KeyMod` 是位掩码常量组，`(1 << n) >>> 0` 的无符号化在 C++ 用 `u` 后缀承载，
//     并补 `operator|` / `operator&` 以保持基准的按位组合写法可读。

#include <QtGlobal>

namespace nextpilot::plotscope::base {

// keyCodes.ts:11 `export const enum KeyCode`
enum class KeyCode : int
{
    DependsOnKbLayout = -1,

    /**
     * Placed first to cover the 0 value of the enum.
     */
    Unknown = 0,

    Backspace,
    Tab,
    Enter,
    Shift,
    Ctrl,
    Alt,
    PauseBreak,
    CapsLock,
    Escape,
    Space,
    PageUp,
    PageDown,
    End,
    Home,
    LeftArrow,
    UpArrow,
    RightArrow,
    DownArrow,
    Insert,
    Delete,

    Digit0,
    Digit1,
    Digit2,
    Digit3,
    Digit4,
    Digit5,
    Digit6,
    Digit7,
    Digit8,
    Digit9,

    KeyA,
    KeyB,
    KeyC,
    KeyD,
    KeyE,
    KeyF,
    KeyG,
    KeyH,
    KeyI,
    KeyJ,
    KeyK,
    KeyL,
    KeyM,
    KeyN,
    KeyO,
    KeyP,
    KeyQ,
    KeyR,
    KeyS,
    KeyT,
    KeyU,
    KeyV,
    KeyW,
    KeyX,
    KeyY,
    KeyZ,

    Meta,
    ContextMenu,

    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    F13,
    F14,
    F15,
    F16,
    F17,
    F18,
    F19,
    F20,
    F21,
    F22,
    F23,
    F24,

    NumLock,
    ScrollLock,

    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     * For the US standard keyboard, the ';:' key
     */
    Semicolon,
    /**
     * For any country/region, the '+' key
     * For the US standard keyboard, the '=+' key
     */
    Equal,
    /**
     * For any country/region, the ',' key
     * For the US standard keyboard, the ',<' key
     */
    Comma,
    /**
     * For any country/region, the '-' key
     * For the US standard keyboard, the '-_' key
     */
    Minus,
    /**
     * For any country/region, the '.' key
     * For the US standard keyboard, the '.>' key
     */
    Period,
    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     * For the US standard keyboard, the '/?' key
     */
    Slash,
    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     * For the US standard keyboard, the '`~' key
     */
    Backquote,
    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     * For the US standard keyboard, the '[{' key
     */
    BracketLeft,
    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     * For the US standard keyboard, the '\|' key
     */
    Backslash,
    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     * For the US standard keyboard, the ']}' key
     */
    BracketRight,
    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     * For the US standard keyboard, the ''"' key
     */
    Quote,
    /**
     * Used for miscellaneous characters; it can vary by keyboard.
     */
    OEM_8,
    /**
     * Either the angle bracket key or the backslash key on the RT 102-key keyboard.
     */
    IntlBackslash,

    Numpad0, // VK_NUMPAD0, 0x60, Numeric keypad 0 key
    Numpad1, // VK_NUMPAD1, 0x61, Numeric keypad 1 key
    Numpad2, // VK_NUMPAD2, 0x62, Numeric keypad 2 key
    Numpad3, // VK_NUMPAD3, 0x63, Numeric keypad 3 key
    Numpad4, // VK_NUMPAD4, 0x64, Numeric keypad 4 key
    Numpad5, // VK_NUMPAD5, 0x65, Numeric keypad 5 key
    Numpad6, // VK_NUMPAD6, 0x66, Numeric keypad 6 key
    Numpad7, // VK_NUMPAD7, 0x67, Numeric keypad 7 key
    Numpad8, // VK_NUMPAD8, 0x68, Numeric keypad 8 key
    Numpad9, // VK_NUMPAD9, 0x69, Numeric keypad 9 key

    NumpadMultiply,   // VK_MULTIPLY, 0x6A, Multiply key
    NumpadAdd,        // VK_ADD, 0x6B, Add key
    NUMPAD_SEPARATOR, // VK_SEPARATOR, 0x6C, Separator key
    NumpadSubtract,   // VK_SUBTRACT, 0x6D, Subtract key
    NumpadDecimal,    // VK_DECIMAL, 0x6E, Decimal key
    NumpadDivide,     // VK_DIVIDE, 0x6F,

    /**
     * Cover all key codes when IME is processing input.
     */
    KEY_IN_COMPOSITION,

    ABNT_C1, // Brazilian (ABNT) Keyboard
    ABNT_C2, // Brazilian (ABNT) Keyboard

    AudioVolumeMute,
    AudioVolumeUp,
    AudioVolumeDown,

    BrowserSearch,
    BrowserHome,
    BrowserBack,
    BrowserForward,

    MediaTrackNext,
    MediaTrackPrevious,
    MediaStop,
    MediaPlayPause,
    LaunchMediaPlayer,
    LaunchMail,
    LaunchApp2,

    /**
     * VK_CLEAR, 0x0C, CLEAR key
     */
    Clear,

    /**
     * Placed last to cover the length of the enum.
     * Please do not depend on this value!
     */
    MAX_VALUE
};

/**
 * keyboardEvent.code
 */
// keyCodes.ts:231 `export const enum ScanCode`
enum class ScanCode : int
{
    DependsOnKbLayout = -1,
    None,
    Hyper,
    Super,
    Fn,
    FnLock,
    Suspend,
    Resume,
    Turbo,
    Sleep,
    WakeUp,
    KeyA,
    KeyB,
    KeyC,
    KeyD,
    KeyE,
    KeyF,
    KeyG,
    KeyH,
    KeyI,
    KeyJ,
    KeyK,
    KeyL,
    KeyM,
    KeyN,
    KeyO,
    KeyP,
    KeyQ,
    KeyR,
    KeyS,
    KeyT,
    KeyU,
    KeyV,
    KeyW,
    KeyX,
    KeyY,
    KeyZ,
    Digit1,
    Digit2,
    Digit3,
    Digit4,
    Digit5,
    Digit6,
    Digit7,
    Digit8,
    Digit9,
    Digit0,
    Enter,
    Escape,
    Backspace,
    Tab,
    Space,
    Minus,
    Equal,
    BracketLeft,
    BracketRight,
    Backslash,
    IntlHash,
    Semicolon,
    Quote,
    Backquote,
    Comma,
    Period,
    Slash,
    CapsLock,
    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    PrintScreen,
    ScrollLock,
    Pause,
    Insert,
    Home,
    PageUp,
    Delete,
    End,
    PageDown,
    ArrowRight,
    ArrowLeft,
    ArrowDown,
    ArrowUp,
    NumLock,
    NumpadDivide,
    NumpadMultiply,
    NumpadSubtract,
    NumpadAdd,
    NumpadEnter,
    Numpad1,
    Numpad2,
    Numpad3,
    Numpad4,
    Numpad5,
    Numpad6,
    Numpad7,
    Numpad8,
    Numpad9,
    Numpad0,
    NumpadDecimal,
    IntlBackslash,
    ContextMenu,
    Power,
    NumpadEqual,
    F13,
    F14,
    F15,
    F16,
    F17,
    F18,
    F19,
    F20,
    F21,
    F22,
    F23,
    F24,
    Open,
    Help,
    Select,
    Again,
    Undo,
    Cut,
    Copy,
    Paste,
    Find,
    AudioVolumeMute,
    AudioVolumeUp,
    AudioVolumeDown,
    NumpadComma,
    IntlRo,
    KanaMode,
    IntlYen,
    Convert,
    NonConvert,
    Lang1,
    Lang2,
    Lang3,
    Lang4,
    Lang5,
    Abort,
    Props,
    NumpadParenLeft,
    NumpadParenRight,
    NumpadBackspace,
    NumpadMemoryStore,
    NumpadMemoryRecall,
    NumpadMemoryClear,
    NumpadMemoryAdd,
    NumpadMemorySubtract,
    NumpadClear,
    NumpadClearEntry,
    ControlLeft,
    ShiftLeft,
    AltLeft,
    MetaLeft,
    ControlRight,
    ShiftRight,
    AltRight,
    MetaRight,
    BrightnessUp,
    BrightnessDown,
    MediaPlay,
    MediaRecord,
    MediaFastForward,
    MediaRewind,
    MediaTrackNext,
    MediaTrackPrevious,
    MediaStop,
    Eject,
    MediaPlayPause,
    MediaSelect,
    LaunchMail,
    LaunchApp2,
    LaunchApp1,
    SelectTask,
    LaunchScreenSaver,
    BrowserSearch,
    BrowserHome,
    BrowserBack,
    BrowserForward,
    BrowserStop,
    BrowserRefresh,
    BrowserFavorites,
    ZoomToggle,
    MailReply,
    MailForward,
    MailSend,

    MAX_VALUE
};

// keyCodes.ts:819 `export const enum KeyMod`
enum class KeyMod : unsigned int
{
    CtrlCmd = (1u << 11),
    Shift = (1u << 10),
    Alt = (1u << 9),
    WinCtrl = (1u << 8),
};

constexpr KeyMod operator|(KeyMod lhs, KeyMod rhs)
{
    return static_cast<KeyMod>(static_cast<unsigned int>(lhs) | static_cast<unsigned int>(rhs));
}

constexpr KeyMod operator&(KeyMod lhs, KeyMod rhs)
{
    return static_cast<KeyMod>(static_cast<unsigned int>(lhs) & static_cast<unsigned int>(rhs));
}

// keyCodes.ts:826 `export function KeyChord(firstPart: number, secondPart: number): number`
constexpr unsigned KeyChord(unsigned firstPart, unsigned secondPart)
{
    const unsigned chordPart = (secondPart & 0x0000FFFFu) << 16;
    return firstPart | chordPart;
}

// keyCodes.ts:831 `export function isModifierKey(keyCode: KeyCode): boolean`
constexpr bool isModifierKey(KeyCode keyCode)
{
    return keyCode == KeyCode::Ctrl || keyCode == KeyCode::Shift || keyCode == KeyCode::Alt || keyCode == KeyCode::Meta;
}

} // namespace nextpilot::plotscope::base

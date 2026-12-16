#pragma once

// 对位 VSCode `src/vs/base/common/keyCodes.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件已搬：
//   - `KeyCode`（keyCodes.ts:11-226）——键盘键码枚举，值与基准一致（从 Unknown = 0 起递增）。
//   - `ScanCode`（keyCodes.ts:231-428）——keyboardEvent.code 枚举，成员次序与基准一致。
//   - `KeyCodeStrMap`（keyCodes.ts:430-452）——keyCode 与字符串的双向表。
//   - `mappings`（keyCodes.ts:493-729）——229 条映射大表，字段次序与基准逐列一致。
//   - `uiMap` / `userSettingsUSMap` / `userSettingsGeneralMap`（keyCodes.ts:454-456、747-755）。
//   - `EVENT_KEY_CODE_MAP`（:457）、`NATIVE_WINDOWS_KEY_CODE_TO_KEY_CODE`（:458）、
//     `SCAN_CODE_STR_TO_EVENT_KEY_CODE`（:459）、`scanCodeIntToStr` / `scanCodeStrToInt` /
//     `scanCodeLowerCaseStrToInt`（:460-462）。
//   - `ScanCodeUtils`（:464-468）、`IMMUTABLE_CODE_TO_KEY_CODE`（:473）、`IMMUTABLE_KEY_CODE_TO_CODE`（:478）。
//   - `KeyCodeUtils`（:771-817）。
//   - `KeyMod`（keyCodes.ts:819-824）——修饰位掩码，值是基准的 `(1 << n)`。
//   - `KeyChord`（keyCodes.ts:826）、`isModifierKey`（keyCodes.ts:831）。
//
// 语言差异：
//   - 基准 `const enum` → C++ `enum class`（限域，避免 KeyCode 名字污染命名空间）。
//   - 基准 `KeyMod` 是位掩码常量组，`(1 << n) >>> 0` 的无符号化在 C++ 用 `u` 后缀承载，
//     并补 `operator|` / `operator&` 以保持基准的按位组合写法可读。
//   - 基准的填表 IIFE（keyCodes.ts:488-769）在 C++ 改为各表自身的 lambda 初始化：基准先声明
//     空表、再由后置 IIFE 填充，C++ 无「先声明后执行语句」的同形态，故把 `mappings` 提到各表之前，
//     各表由 `mappings` 独立推导（去重规则与基准逐条一致），表在基准里的声明次序与名字不变。
//   - `KeyCodeStrMap.keyCodeToStr` 基准返回 `string`（未定义时是 undefined），此处返回空 QString。
//   - 基准 keyCodes.ts:749-751「keyCodeStr 缺失即 throw」在 C++ 等价为表内恒有非空串，未立抛错分支。

#include <QString>

#include <QtGlobal>

#include <array>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <vector>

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

// keyCodes.ts:831 `export function isModifierKey`——定义在本文件末尾，先声明供填充表引用。
constexpr bool isModifierKey(KeyCode keyCode);

// keyCodes.ts:430 `class KeyCodeStrMap`
class KeyCodeStrMap
{
public:
    std::map<int, QString> _keyCodeToStr;
    std::map<QString, KeyCode> _strToKeyCode;

    // keyCodes.ts:440 `define(keyCode, str): void`
    void define(KeyCode keyCode, const QString &str)
    {
        _keyCodeToStr[static_cast<int>(keyCode)] = str;
        _strToKeyCode[str.toLower()] = keyCode;
    }

    // keyCodes.ts:445 `keyCodeToStr(keyCode): string`
    QString keyCodeToStr(KeyCode keyCode) const
    {
        const auto it = _keyCodeToStr.find(static_cast<int>(keyCode));
        return it == _keyCodeToStr.end() ? QString() : it->second;
    }

    // keyCodes.ts:449 `strToKeyCode(str): KeyCode`——未命中回落 KeyCode::Unknown
    KeyCode strToKeyCode(const QString &str) const
    {
        const auto it = _strToKeyCode.find(str.toLower());
        return it == _strToKeyCode.end() ? KeyCode::Unknown : it->second;
    }
};

// keyCodes.ts:494 `type IMappingEntry = [0 | 1, ScanCode, string, KeyCode, string, number, string, string, string]`
// 字段次序：immutable, scanCode, scanCodeStr, keyCode, keyCodeStr, eventKeyCode, vkey,
// usUserSettingsLabel, generalUserSettingsLabel。
inline const std::vector<std::tuple<int, ScanCode, QString, KeyCode, QString, unsigned, QString, QString, QString>>
    mappings{
        {1, ScanCode::None, QStringLiteral("None"), KeyCode::Unknown, QStringLiteral("unknown"), 0,
         QStringLiteral("VK_UNKNOWN"), QString(), QString()},
        {1, ScanCode::Hyper, QStringLiteral("Hyper"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Super, QStringLiteral("Super"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Fn, QStringLiteral("Fn"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::FnLock, QStringLiteral("FnLock"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::Suspend, QStringLiteral("Suspend"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::Resume, QStringLiteral("Resume"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::Turbo, QStringLiteral("Turbo"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Sleep, QStringLiteral("Sleep"), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_SLEEP"),
         QString(), QString()},
        {1, ScanCode::WakeUp, QStringLiteral("WakeUp"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {0, ScanCode::KeyA, QStringLiteral("KeyA"), KeyCode::KeyA, QStringLiteral("A"), 65, QStringLiteral("VK_A"),
         QString(), QString()},
        {0, ScanCode::KeyB, QStringLiteral("KeyB"), KeyCode::KeyB, QStringLiteral("B"), 66, QStringLiteral("VK_B"),
         QString(), QString()},
        {0, ScanCode::KeyC, QStringLiteral("KeyC"), KeyCode::KeyC, QStringLiteral("C"), 67, QStringLiteral("VK_C"),
         QString(), QString()},
        {0, ScanCode::KeyD, QStringLiteral("KeyD"), KeyCode::KeyD, QStringLiteral("D"), 68, QStringLiteral("VK_D"),
         QString(), QString()},
        {0, ScanCode::KeyE, QStringLiteral("KeyE"), KeyCode::KeyE, QStringLiteral("E"), 69, QStringLiteral("VK_E"),
         QString(), QString()},
        {0, ScanCode::KeyF, QStringLiteral("KeyF"), KeyCode::KeyF, QStringLiteral("F"), 70, QStringLiteral("VK_F"),
         QString(), QString()},
        {0, ScanCode::KeyG, QStringLiteral("KeyG"), KeyCode::KeyG, QStringLiteral("G"), 71, QStringLiteral("VK_G"),
         QString(), QString()},
        {0, ScanCode::KeyH, QStringLiteral("KeyH"), KeyCode::KeyH, QStringLiteral("H"), 72, QStringLiteral("VK_H"),
         QString(), QString()},
        {0, ScanCode::KeyI, QStringLiteral("KeyI"), KeyCode::KeyI, QStringLiteral("I"), 73, QStringLiteral("VK_I"),
         QString(), QString()},
        {0, ScanCode::KeyJ, QStringLiteral("KeyJ"), KeyCode::KeyJ, QStringLiteral("J"), 74, QStringLiteral("VK_J"),
         QString(), QString()},
        {0, ScanCode::KeyK, QStringLiteral("KeyK"), KeyCode::KeyK, QStringLiteral("K"), 75, QStringLiteral("VK_K"),
         QString(), QString()},
        {0, ScanCode::KeyL, QStringLiteral("KeyL"), KeyCode::KeyL, QStringLiteral("L"), 76, QStringLiteral("VK_L"),
         QString(), QString()},
        {0, ScanCode::KeyM, QStringLiteral("KeyM"), KeyCode::KeyM, QStringLiteral("M"), 77, QStringLiteral("VK_M"),
         QString(), QString()},
        {0, ScanCode::KeyN, QStringLiteral("KeyN"), KeyCode::KeyN, QStringLiteral("N"), 78, QStringLiteral("VK_N"),
         QString(), QString()},
        {0, ScanCode::KeyO, QStringLiteral("KeyO"), KeyCode::KeyO, QStringLiteral("O"), 79, QStringLiteral("VK_O"),
         QString(), QString()},
        {0, ScanCode::KeyP, QStringLiteral("KeyP"), KeyCode::KeyP, QStringLiteral("P"), 80, QStringLiteral("VK_P"),
         QString(), QString()},
        {0, ScanCode::KeyQ, QStringLiteral("KeyQ"), KeyCode::KeyQ, QStringLiteral("Q"), 81, QStringLiteral("VK_Q"),
         QString(), QString()},
        {0, ScanCode::KeyR, QStringLiteral("KeyR"), KeyCode::KeyR, QStringLiteral("R"), 82, QStringLiteral("VK_R"),
         QString(), QString()},
        {0, ScanCode::KeyS, QStringLiteral("KeyS"), KeyCode::KeyS, QStringLiteral("S"), 83, QStringLiteral("VK_S"),
         QString(), QString()},
        {0, ScanCode::KeyT, QStringLiteral("KeyT"), KeyCode::KeyT, QStringLiteral("T"), 84, QStringLiteral("VK_T"),
         QString(), QString()},
        {0, ScanCode::KeyU, QStringLiteral("KeyU"), KeyCode::KeyU, QStringLiteral("U"), 85, QStringLiteral("VK_U"),
         QString(), QString()},
        {0, ScanCode::KeyV, QStringLiteral("KeyV"), KeyCode::KeyV, QStringLiteral("V"), 86, QStringLiteral("VK_V"),
         QString(), QString()},
        {0, ScanCode::KeyW, QStringLiteral("KeyW"), KeyCode::KeyW, QStringLiteral("W"), 87, QStringLiteral("VK_W"),
         QString(), QString()},
        {0, ScanCode::KeyX, QStringLiteral("KeyX"), KeyCode::KeyX, QStringLiteral("X"), 88, QStringLiteral("VK_X"),
         QString(), QString()},
        {0, ScanCode::KeyY, QStringLiteral("KeyY"), KeyCode::KeyY, QStringLiteral("Y"), 89, QStringLiteral("VK_Y"),
         QString(), QString()},
        {0, ScanCode::KeyZ, QStringLiteral("KeyZ"), KeyCode::KeyZ, QStringLiteral("Z"), 90, QStringLiteral("VK_Z"),
         QString(), QString()},
        {0, ScanCode::Digit1, QStringLiteral("Digit1"), KeyCode::Digit1, QStringLiteral("1"), 49,
         QStringLiteral("VK_1"), QString(), QString()},
        {0, ScanCode::Digit2, QStringLiteral("Digit2"), KeyCode::Digit2, QStringLiteral("2"), 50,
         QStringLiteral("VK_2"), QString(), QString()},
        {0, ScanCode::Digit3, QStringLiteral("Digit3"), KeyCode::Digit3, QStringLiteral("3"), 51,
         QStringLiteral("VK_3"), QString(), QString()},
        {0, ScanCode::Digit4, QStringLiteral("Digit4"), KeyCode::Digit4, QStringLiteral("4"), 52,
         QStringLiteral("VK_4"), QString(), QString()},
        {0, ScanCode::Digit5, QStringLiteral("Digit5"), KeyCode::Digit5, QStringLiteral("5"), 53,
         QStringLiteral("VK_5"), QString(), QString()},
        {0, ScanCode::Digit6, QStringLiteral("Digit6"), KeyCode::Digit6, QStringLiteral("6"), 54,
         QStringLiteral("VK_6"), QString(), QString()},
        {0, ScanCode::Digit7, QStringLiteral("Digit7"), KeyCode::Digit7, QStringLiteral("7"), 55,
         QStringLiteral("VK_7"), QString(), QString()},
        {0, ScanCode::Digit8, QStringLiteral("Digit8"), KeyCode::Digit8, QStringLiteral("8"), 56,
         QStringLiteral("VK_8"), QString(), QString()},
        {0, ScanCode::Digit9, QStringLiteral("Digit9"), KeyCode::Digit9, QStringLiteral("9"), 57,
         QStringLiteral("VK_9"), QString(), QString()},
        {0, ScanCode::Digit0, QStringLiteral("Digit0"), KeyCode::Digit0, QStringLiteral("0"), 48,
         QStringLiteral("VK_0"), QString(), QString()},
        {1, ScanCode::Enter, QStringLiteral("Enter"), KeyCode::Enter, QStringLiteral("Enter"), 13,
         QStringLiteral("VK_RETURN"), QString(), QString()},
        {1, ScanCode::Escape, QStringLiteral("Escape"), KeyCode::Escape, QStringLiteral("Escape"), 27,
         QStringLiteral("VK_ESCAPE"), QString(), QString()},
        {1, ScanCode::Backspace, QStringLiteral("Backspace"), KeyCode::Backspace, QStringLiteral("Backspace"), 8,
         QStringLiteral("VK_BACK"), QString(), QString()},
        {1, ScanCode::Tab, QStringLiteral("Tab"), KeyCode::Tab, QStringLiteral("Tab"), 9, QStringLiteral("VK_TAB"),
         QString(), QString()},
        {1, ScanCode::Space, QStringLiteral("Space"), KeyCode::Space, QStringLiteral("Space"), 32,
         QStringLiteral("VK_SPACE"), QString(), QString()},
        {0, ScanCode::Minus, QStringLiteral("Minus"), KeyCode::Minus, QStringLiteral("-"), 189,
         QStringLiteral("VK_OEM_MINUS"), QStringLiteral("-"), QStringLiteral("OEM_MINUS")},
        {0, ScanCode::Equal, QStringLiteral("Equal"), KeyCode::Equal, QStringLiteral("="), 187,
         QStringLiteral("VK_OEM_PLUS"), QStringLiteral("="), QStringLiteral("OEM_PLUS")},
        {0, ScanCode::BracketLeft, QStringLiteral("BracketLeft"), KeyCode::BracketLeft, QStringLiteral("["), 219,
         QStringLiteral("VK_OEM_4"), QStringLiteral("["), QStringLiteral("OEM_4")},
        {0, ScanCode::BracketRight, QStringLiteral("BracketRight"), KeyCode::BracketRight, QStringLiteral("]"), 221,
         QStringLiteral("VK_OEM_6"), QStringLiteral("]"), QStringLiteral("OEM_6")},
        {0, ScanCode::Backslash, QStringLiteral("Backslash"), KeyCode::Backslash, QStringLiteral("\\"), 220,
         QStringLiteral("VK_OEM_5"), QStringLiteral("\\"), QStringLiteral("OEM_5")},
        {0, ScanCode::IntlHash, QStringLiteral("IntlHash"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {0, ScanCode::Semicolon, QStringLiteral("Semicolon"), KeyCode::Semicolon, QStringLiteral(";"), 186,
         QStringLiteral("VK_OEM_1"), QStringLiteral(";"), QStringLiteral("OEM_1")},
        {0, ScanCode::Quote, QStringLiteral("Quote"), KeyCode::Quote, QStringLiteral("'"), 222,
         QStringLiteral("VK_OEM_7"), QStringLiteral("'"), QStringLiteral("OEM_7")},
        {0, ScanCode::Backquote, QStringLiteral("Backquote"), KeyCode::Backquote, QStringLiteral("`"), 192,
         QStringLiteral("VK_OEM_3"), QStringLiteral("`"), QStringLiteral("OEM_3")},
        {0, ScanCode::Comma, QStringLiteral("Comma"), KeyCode::Comma, QStringLiteral(","), 188,
         QStringLiteral("VK_OEM_COMMA"), QStringLiteral(","), QStringLiteral("OEM_COMMA")},
        {0, ScanCode::Period, QStringLiteral("Period"), KeyCode::Period, QStringLiteral("."), 190,
         QStringLiteral("VK_OEM_PERIOD"), QStringLiteral("."), QStringLiteral("OEM_PERIOD")},
        {0, ScanCode::Slash, QStringLiteral("Slash"), KeyCode::Slash, QStringLiteral("/"), 191,
         QStringLiteral("VK_OEM_2"), QStringLiteral("/"), QStringLiteral("OEM_2")},
        {1, ScanCode::CapsLock, QStringLiteral("CapsLock"), KeyCode::CapsLock, QStringLiteral("CapsLock"), 20,
         QStringLiteral("VK_CAPITAL"), QString(), QString()},
        {1, ScanCode::F1, QStringLiteral("F1"), KeyCode::F1, QStringLiteral("F1"), 112, QStringLiteral("VK_F1"),
         QString(), QString()},
        {1, ScanCode::F2, QStringLiteral("F2"), KeyCode::F2, QStringLiteral("F2"), 113, QStringLiteral("VK_F2"),
         QString(), QString()},
        {1, ScanCode::F3, QStringLiteral("F3"), KeyCode::F3, QStringLiteral("F3"), 114, QStringLiteral("VK_F3"),
         QString(), QString()},
        {1, ScanCode::F4, QStringLiteral("F4"), KeyCode::F4, QStringLiteral("F4"), 115, QStringLiteral("VK_F4"),
         QString(), QString()},
        {1, ScanCode::F5, QStringLiteral("F5"), KeyCode::F5, QStringLiteral("F5"), 116, QStringLiteral("VK_F5"),
         QString(), QString()},
        {1, ScanCode::F6, QStringLiteral("F6"), KeyCode::F6, QStringLiteral("F6"), 117, QStringLiteral("VK_F6"),
         QString(), QString()},
        {1, ScanCode::F7, QStringLiteral("F7"), KeyCode::F7, QStringLiteral("F7"), 118, QStringLiteral("VK_F7"),
         QString(), QString()},
        {1, ScanCode::F8, QStringLiteral("F8"), KeyCode::F8, QStringLiteral("F8"), 119, QStringLiteral("VK_F8"),
         QString(), QString()},
        {1, ScanCode::F9, QStringLiteral("F9"), KeyCode::F9, QStringLiteral("F9"), 120, QStringLiteral("VK_F9"),
         QString(), QString()},
        {1, ScanCode::F10, QStringLiteral("F10"), KeyCode::F10, QStringLiteral("F10"), 121, QStringLiteral("VK_F10"),
         QString(), QString()},
        {1, ScanCode::F11, QStringLiteral("F11"), KeyCode::F11, QStringLiteral("F11"), 122, QStringLiteral("VK_F11"),
         QString(), QString()},
        {1, ScanCode::F12, QStringLiteral("F12"), KeyCode::F12, QStringLiteral("F12"), 123, QStringLiteral("VK_F12"),
         QString(), QString()},
        {1, ScanCode::PrintScreen, QStringLiteral("PrintScreen"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::ScrollLock, QStringLiteral("ScrollLock"), KeyCode::ScrollLock, QStringLiteral("ScrollLock"), 145,
         QStringLiteral("VK_SCROLL"), QString(), QString()},
        {1, ScanCode::Pause, QStringLiteral("Pause"), KeyCode::PauseBreak, QStringLiteral("PauseBreak"), 19,
         QStringLiteral("VK_PAUSE"), QString(), QString()},
        {1, ScanCode::Insert, QStringLiteral("Insert"), KeyCode::Insert, QStringLiteral("Insert"), 45,
         QStringLiteral("VK_INSERT"), QString(), QString()},
        {1, ScanCode::Home, QStringLiteral("Home"), KeyCode::Home, QStringLiteral("Home"), 36,
         QStringLiteral("VK_HOME"), QString(), QString()},
        {1, ScanCode::PageUp, QStringLiteral("PageUp"), KeyCode::PageUp, QStringLiteral("PageUp"), 33,
         QStringLiteral("VK_PRIOR"), QString(), QString()},
        {1, ScanCode::Delete, QStringLiteral("Delete"), KeyCode::Delete, QStringLiteral("Del"), 46,
         QStringLiteral("VK_DELETE"), QStringLiteral("Delete"), QString()},
        {1, ScanCode::End, QStringLiteral("End"), KeyCode::End, QStringLiteral("End"), 35, QStringLiteral("VK_END"),
         QString(), QString()},
        {1, ScanCode::PageDown, QStringLiteral("PageDown"), KeyCode::PageDown, QStringLiteral("PageDown"), 34,
         QStringLiteral("VK_NEXT"), QString(), QString()},
        {1, ScanCode::ArrowRight, QStringLiteral("ArrowRight"), KeyCode::RightArrow, QStringLiteral("RightArrow"), 39,
         QStringLiteral("VK_RIGHT"), QStringLiteral("Right"), QString()},
        {1, ScanCode::ArrowLeft, QStringLiteral("ArrowLeft"), KeyCode::LeftArrow, QStringLiteral("LeftArrow"), 37,
         QStringLiteral("VK_LEFT"), QStringLiteral("Left"), QString()},
        {1, ScanCode::ArrowDown, QStringLiteral("ArrowDown"), KeyCode::DownArrow, QStringLiteral("DownArrow"), 40,
         QStringLiteral("VK_DOWN"), QStringLiteral("Down"), QString()},
        {1, ScanCode::ArrowUp, QStringLiteral("ArrowUp"), KeyCode::UpArrow, QStringLiteral("UpArrow"), 38,
         QStringLiteral("VK_UP"), QStringLiteral("Up"), QString()},
        {1, ScanCode::NumLock, QStringLiteral("NumLock"), KeyCode::NumLock, QStringLiteral("NumLock"), 144,
         QStringLiteral("VK_NUMLOCK"), QString(), QString()},
        {1, ScanCode::NumpadDivide, QStringLiteral("NumpadDivide"), KeyCode::NumpadDivide,
         QStringLiteral("NumPad_Divide"), 111, QStringLiteral("VK_DIVIDE"), QString(), QString()},
        {1, ScanCode::NumpadMultiply, QStringLiteral("NumpadMultiply"), KeyCode::NumpadMultiply,
         QStringLiteral("NumPad_Multiply"), 106, QStringLiteral("VK_MULTIPLY"), QString(), QString()},
        {1, ScanCode::NumpadSubtract, QStringLiteral("NumpadSubtract"), KeyCode::NumpadSubtract,
         QStringLiteral("NumPad_Subtract"), 109, QStringLiteral("VK_SUBTRACT"), QString(), QString()},
        {1, ScanCode::NumpadAdd, QStringLiteral("NumpadAdd"), KeyCode::NumpadAdd, QStringLiteral("NumPad_Add"), 107,
         QStringLiteral("VK_ADD"), QString(), QString()},
        {1, ScanCode::NumpadEnter, QStringLiteral("NumpadEnter"), KeyCode::Enter, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::Numpad1, QStringLiteral("Numpad1"), KeyCode::Numpad1, QStringLiteral("NumPad1"), 97,
         QStringLiteral("VK_NUMPAD1"), QString(), QString()},
        {1, ScanCode::Numpad2, QStringLiteral("Numpad2"), KeyCode::Numpad2, QStringLiteral("NumPad2"), 98,
         QStringLiteral("VK_NUMPAD2"), QString(), QString()},
        {1, ScanCode::Numpad3, QStringLiteral("Numpad3"), KeyCode::Numpad3, QStringLiteral("NumPad3"), 99,
         QStringLiteral("VK_NUMPAD3"), QString(), QString()},
        {1, ScanCode::Numpad4, QStringLiteral("Numpad4"), KeyCode::Numpad4, QStringLiteral("NumPad4"), 100,
         QStringLiteral("VK_NUMPAD4"), QString(), QString()},
        {1, ScanCode::Numpad5, QStringLiteral("Numpad5"), KeyCode::Numpad5, QStringLiteral("NumPad5"), 101,
         QStringLiteral("VK_NUMPAD5"), QString(), QString()},
        {1, ScanCode::Numpad6, QStringLiteral("Numpad6"), KeyCode::Numpad6, QStringLiteral("NumPad6"), 102,
         QStringLiteral("VK_NUMPAD6"), QString(), QString()},
        {1, ScanCode::Numpad7, QStringLiteral("Numpad7"), KeyCode::Numpad7, QStringLiteral("NumPad7"), 103,
         QStringLiteral("VK_NUMPAD7"), QString(), QString()},
        {1, ScanCode::Numpad8, QStringLiteral("Numpad8"), KeyCode::Numpad8, QStringLiteral("NumPad8"), 104,
         QStringLiteral("VK_NUMPAD8"), QString(), QString()},
        {1, ScanCode::Numpad9, QStringLiteral("Numpad9"), KeyCode::Numpad9, QStringLiteral("NumPad9"), 105,
         QStringLiteral("VK_NUMPAD9"), QString(), QString()},
        {1, ScanCode::Numpad0, QStringLiteral("Numpad0"), KeyCode::Numpad0, QStringLiteral("NumPad0"), 96,
         QStringLiteral("VK_NUMPAD0"), QString(), QString()},
        {1, ScanCode::NumpadDecimal, QStringLiteral("NumpadDecimal"), KeyCode::NumpadDecimal,
         QStringLiteral("NumPad_Decimal"), 110, QStringLiteral("VK_DECIMAL"), QString(), QString()},
        {0, ScanCode::IntlBackslash, QStringLiteral("IntlBackslash"), KeyCode::IntlBackslash, QStringLiteral("OEM_102"),
         226, QStringLiteral("VK_OEM_102"), QString(), QString()},
        {1, ScanCode::ContextMenu, QStringLiteral("ContextMenu"), KeyCode::ContextMenu, QStringLiteral("ContextMenu"),
         93, QString(), QString(), QString()},
        {1, ScanCode::Power, QStringLiteral("Power"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::NumpadEqual, QStringLiteral("NumpadEqual"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::F13, QStringLiteral("F13"), KeyCode::F13, QStringLiteral("F13"), 124, QStringLiteral("VK_F13"),
         QString(), QString()},
        {1, ScanCode::F14, QStringLiteral("F14"), KeyCode::F14, QStringLiteral("F14"), 125, QStringLiteral("VK_F14"),
         QString(), QString()},
        {1, ScanCode::F15, QStringLiteral("F15"), KeyCode::F15, QStringLiteral("F15"), 126, QStringLiteral("VK_F15"),
         QString(), QString()},
        {1, ScanCode::F16, QStringLiteral("F16"), KeyCode::F16, QStringLiteral("F16"), 127, QStringLiteral("VK_F16"),
         QString(), QString()},
        {1, ScanCode::F17, QStringLiteral("F17"), KeyCode::F17, QStringLiteral("F17"), 128, QStringLiteral("VK_F17"),
         QString(), QString()},
        {1, ScanCode::F18, QStringLiteral("F18"), KeyCode::F18, QStringLiteral("F18"), 129, QStringLiteral("VK_F18"),
         QString(), QString()},
        {1, ScanCode::F19, QStringLiteral("F19"), KeyCode::F19, QStringLiteral("F19"), 130, QStringLiteral("VK_F19"),
         QString(), QString()},
        {1, ScanCode::F20, QStringLiteral("F20"), KeyCode::F20, QStringLiteral("F20"), 131, QStringLiteral("VK_F20"),
         QString(), QString()},
        {1, ScanCode::F21, QStringLiteral("F21"), KeyCode::F21, QStringLiteral("F21"), 132, QStringLiteral("VK_F21"),
         QString(), QString()},
        {1, ScanCode::F22, QStringLiteral("F22"), KeyCode::F22, QStringLiteral("F22"), 133, QStringLiteral("VK_F22"),
         QString(), QString()},
        {1, ScanCode::F23, QStringLiteral("F23"), KeyCode::F23, QStringLiteral("F23"), 134, QStringLiteral("VK_F23"),
         QString(), QString()},
        {1, ScanCode::F24, QStringLiteral("F24"), KeyCode::F24, QStringLiteral("F24"), 135, QStringLiteral("VK_F24"),
         QString(), QString()},
        {1, ScanCode::Open, QStringLiteral("Open"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Help, QStringLiteral("Help"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Select, QStringLiteral("Select"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::Again, QStringLiteral("Again"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Undo, QStringLiteral("Undo"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Cut, QStringLiteral("Cut"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Copy, QStringLiteral("Copy"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Paste, QStringLiteral("Paste"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Find, QStringLiteral("Find"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::AudioVolumeMute, QStringLiteral("AudioVolumeMute"), KeyCode::AudioVolumeMute,
         QStringLiteral("AudioVolumeMute"), 173, QStringLiteral("VK_VOLUME_MUTE"), QString(), QString()},
        {1, ScanCode::AudioVolumeUp, QStringLiteral("AudioVolumeUp"), KeyCode::AudioVolumeUp,
         QStringLiteral("AudioVolumeUp"), 175, QStringLiteral("VK_VOLUME_UP"), QString(), QString()},
        {1, ScanCode::AudioVolumeDown, QStringLiteral("AudioVolumeDown"), KeyCode::AudioVolumeDown,
         QStringLiteral("AudioVolumeDown"), 174, QStringLiteral("VK_VOLUME_DOWN"), QString(), QString()},
        {1, ScanCode::NumpadComma, QStringLiteral("NumpadComma"), KeyCode::NUMPAD_SEPARATOR,
         QStringLiteral("NumPad_Separator"), 108, QStringLiteral("VK_SEPARATOR"), QString(), QString()},
        {0, ScanCode::IntlRo, QStringLiteral("IntlRo"), KeyCode::ABNT_C1, QStringLiteral("ABNT_C1"), 193,
         QStringLiteral("VK_ABNT_C1"), QString(), QString()},
        {1, ScanCode::KanaMode, QStringLiteral("KanaMode"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {0, ScanCode::IntlYen, QStringLiteral("IntlYen"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::Convert, QStringLiteral("Convert"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::NonConvert, QStringLiteral("NonConvert"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::Lang1, QStringLiteral("Lang1"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Lang2, QStringLiteral("Lang2"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Lang3, QStringLiteral("Lang3"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Lang4, QStringLiteral("Lang4"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Lang5, QStringLiteral("Lang5"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Abort, QStringLiteral("Abort"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::Props, QStringLiteral("Props"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::NumpadParenLeft, QStringLiteral("NumpadParenLeft"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::NumpadParenRight, QStringLiteral("NumpadParenRight"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::NumpadBackspace, QStringLiteral("NumpadBackspace"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::NumpadMemoryStore, QStringLiteral("NumpadMemoryStore"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::NumpadMemoryRecall, QStringLiteral("NumpadMemoryRecall"), KeyCode::Unknown, QString(), 0,
         QString(), QString(), QString()},
        {1, ScanCode::NumpadMemoryClear, QStringLiteral("NumpadMemoryClear"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::NumpadMemoryAdd, QStringLiteral("NumpadMemoryAdd"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::NumpadMemorySubtract, QStringLiteral("NumpadMemorySubtract"), KeyCode::Unknown, QString(), 0,
         QString(), QString(), QString()},
        {1, ScanCode::NumpadClear, QStringLiteral("NumpadClear"), KeyCode::Clear, QStringLiteral("Clear"), 12,
         QStringLiteral("VK_CLEAR"), QString(), QString()},
        {1, ScanCode::NumpadClearEntry, QStringLiteral("NumpadClearEntry"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Ctrl, QStringLiteral("Ctrl"), 17, QStringLiteral("VK_CONTROL"),
         QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Shift, QStringLiteral("Shift"), 16, QStringLiteral("VK_SHIFT"),
         QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Alt, QStringLiteral("Alt"), 18, QStringLiteral("VK_MENU"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Meta, QStringLiteral("Meta"), 91, QStringLiteral("VK_COMMAND"),
         QString(), QString()},
        {1, ScanCode::ControlLeft, QStringLiteral("ControlLeft"), KeyCode::Ctrl, QString(), 0,
         QStringLiteral("VK_LCONTROL"), QString(), QString()},
        {1, ScanCode::ShiftLeft, QStringLiteral("ShiftLeft"), KeyCode::Shift, QString(), 0, QStringLiteral("VK_LSHIFT"),
         QString(), QString()},
        {1, ScanCode::AltLeft, QStringLiteral("AltLeft"), KeyCode::Alt, QString(), 0, QStringLiteral("VK_LMENU"),
         QString(), QString()},
        {1, ScanCode::MetaLeft, QStringLiteral("MetaLeft"), KeyCode::Meta, QString(), 0, QStringLiteral("VK_LWIN"),
         QString(), QString()},
        {1, ScanCode::ControlRight, QStringLiteral("ControlRight"), KeyCode::Ctrl, QString(), 0,
         QStringLiteral("VK_RCONTROL"), QString(), QString()},
        {1, ScanCode::ShiftRight, QStringLiteral("ShiftRight"), KeyCode::Shift, QString(), 0,
         QStringLiteral("VK_RSHIFT"), QString(), QString()},
        {1, ScanCode::AltRight, QStringLiteral("AltRight"), KeyCode::Alt, QString(), 0, QStringLiteral("VK_RMENU"),
         QString(), QString()},
        {1, ScanCode::MetaRight, QStringLiteral("MetaRight"), KeyCode::Meta, QString(), 0, QStringLiteral("VK_RWIN"),
         QString(), QString()},
        {1, ScanCode::BrightnessUp, QStringLiteral("BrightnessUp"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::BrightnessDown, QStringLiteral("BrightnessDown"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::MediaPlay, QStringLiteral("MediaPlay"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::MediaRecord, QStringLiteral("MediaRecord"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::MediaFastForward, QStringLiteral("MediaFastForward"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::MediaRewind, QStringLiteral("MediaRewind"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::MediaTrackNext, QStringLiteral("MediaTrackNext"), KeyCode::MediaTrackNext,
         QStringLiteral("MediaTrackNext"), 176, QStringLiteral("VK_MEDIA_NEXT_TRACK"), QString(), QString()},
        {1, ScanCode::MediaTrackPrevious, QStringLiteral("MediaTrackPrevious"), KeyCode::MediaTrackPrevious,
         QStringLiteral("MediaTrackPrevious"), 177, QStringLiteral("VK_MEDIA_PREV_TRACK"), QString(), QString()},
        {1, ScanCode::MediaStop, QStringLiteral("MediaStop"), KeyCode::MediaStop, QStringLiteral("MediaStop"), 178,
         QStringLiteral("VK_MEDIA_STOP"), QString(), QString()},
        {1, ScanCode::Eject, QStringLiteral("Eject"), KeyCode::Unknown, QString(), 0, QString(), QString(), QString()},
        {1, ScanCode::MediaPlayPause, QStringLiteral("MediaPlayPause"), KeyCode::MediaPlayPause,
         QStringLiteral("MediaPlayPause"), 179, QStringLiteral("VK_MEDIA_PLAY_PAUSE"), QString(), QString()},
        {1, ScanCode::MediaSelect, QStringLiteral("MediaSelect"), KeyCode::LaunchMediaPlayer,
         QStringLiteral("LaunchMediaPlayer"), 181, QStringLiteral("VK_MEDIA_LAUNCH_MEDIA_SELECT"), QString(),
         QString()},
        {1, ScanCode::LaunchMail, QStringLiteral("LaunchMail"), KeyCode::LaunchMail, QStringLiteral("LaunchMail"), 180,
         QStringLiteral("VK_MEDIA_LAUNCH_MAIL"), QString(), QString()},
        {1, ScanCode::LaunchApp2, QStringLiteral("LaunchApp2"), KeyCode::LaunchApp2, QStringLiteral("LaunchApp2"), 183,
         QStringLiteral("VK_MEDIA_LAUNCH_APP2"), QString(), QString()},
        {1, ScanCode::LaunchApp1, QStringLiteral("LaunchApp1"), KeyCode::Unknown, QString(), 0,
         QStringLiteral("VK_MEDIA_LAUNCH_APP1"), QString(), QString()},
        {1, ScanCode::SelectTask, QStringLiteral("SelectTask"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::LaunchScreenSaver, QStringLiteral("LaunchScreenSaver"), KeyCode::Unknown, QString(), 0, QString(),
         QString(), QString()},
        {1, ScanCode::BrowserSearch, QStringLiteral("BrowserSearch"), KeyCode::BrowserSearch,
         QStringLiteral("BrowserSearch"), 170, QStringLiteral("VK_BROWSER_SEARCH"), QString(), QString()},
        {1, ScanCode::BrowserHome, QStringLiteral("BrowserHome"), KeyCode::BrowserHome, QStringLiteral("BrowserHome"),
         172, QStringLiteral("VK_BROWSER_HOME"), QString(), QString()},
        {1, ScanCode::BrowserBack, QStringLiteral("BrowserBack"), KeyCode::BrowserBack, QStringLiteral("BrowserBack"),
         166, QStringLiteral("VK_BROWSER_BACK"), QString(), QString()},
        {1, ScanCode::BrowserForward, QStringLiteral("BrowserForward"), KeyCode::BrowserForward,
         QStringLiteral("BrowserForward"), 167, QStringLiteral("VK_BROWSER_FORWARD"), QString(), QString()},
        {1, ScanCode::BrowserStop, QStringLiteral("BrowserStop"), KeyCode::Unknown, QString(), 0,
         QStringLiteral("VK_BROWSER_STOP"), QString(), QString()},
        {1, ScanCode::BrowserRefresh, QStringLiteral("BrowserRefresh"), KeyCode::Unknown, QString(), 0,
         QStringLiteral("VK_BROWSER_REFRESH"), QString(), QString()},
        {1, ScanCode::BrowserFavorites, QStringLiteral("BrowserFavorites"), KeyCode::Unknown, QString(), 0,
         QStringLiteral("VK_BROWSER_FAVORITES"), QString(), QString()},
        {1, ScanCode::ZoomToggle, QStringLiteral("ZoomToggle"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::MailReply, QStringLiteral("MailReply"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::MailForward, QStringLiteral("MailForward"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::MailSend, QStringLiteral("MailSend"), KeyCode::Unknown, QString(), 0, QString(), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::KEY_IN_COMPOSITION, QStringLiteral("KeyInComposition"), 229, QString(),
         QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::ABNT_C2, QStringLiteral("ABNT_C2"), 194, QStringLiteral("VK_ABNT_C2"),
         QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::OEM_8, QStringLiteral("OEM_8"), 223, QStringLiteral("VK_OEM_8"),
         QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_KANA"), QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_HANGUL"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_JUNJA"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_FINAL"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_HANJA"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_KANJI"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_CONVERT"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_NONCONVERT"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_ACCEPT"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_MODECHANGE"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_SELECT"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_PRINT"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_EXECUTE"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_SNAPSHOT"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_HELP"), QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_APPS"), QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_PROCESSKEY"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_PACKET"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_DBE_SBCSCHAR"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_DBE_DBCSCHAR"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_ATTN"), QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_CRSEL"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_EXSEL"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_EREOF"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_PLAY"), QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_ZOOM"), QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_NONAME"), QString(),
         QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_PA1"), QString(), QString()},
        {1, ScanCode::None, QString(), KeyCode::Unknown, QString(), 0, QStringLiteral("VK_OEM_CLEAR"), QString(),
         QString()},
};

// keyCodes.ts:454 `const uiMap = new KeyCodeStrMap()`
// keyCodes.ts:455 `const userSettingsUSMap = new KeyCodeStrMap()`
// keyCodes.ts:456 `const userSettingsGeneralMap = new KeyCodeStrMap()`
// 基准在 IIFE 里用 seenKeyCode 去重后逐条 define（keyCodes.ts:747-755）。
inline KeyCodeStrMap uiMap = []() {
    KeyCodeStrMap map;
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const KeyCode keyCode = std::get<3>(mapping);
        if (seen.insert(static_cast<int>(keyCode)).second)
        {
            map.define(keyCode, std::get<4>(mapping));
        }
    }
    return map;
}();

inline KeyCodeStrMap userSettingsUSMap = []() {
    KeyCodeStrMap map;
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const KeyCode keyCode = std::get<3>(mapping);
        const QString &keyCodeStr = std::get<4>(mapping);
        const QString &usLabel = std::get<7>(mapping);
        if (seen.insert(static_cast<int>(keyCode)).second)
        {
            map.define(keyCode, usLabel.isEmpty() ? keyCodeStr : usLabel);
        }
    }
    return map;
}();

inline KeyCodeStrMap userSettingsGeneralMap = []() {
    KeyCodeStrMap map;
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const KeyCode keyCode = std::get<3>(mapping);
        const QString &keyCodeStr = std::get<4>(mapping);
        const QString &usLabel = std::get<7>(mapping);
        const QString &generalLabel = std::get<8>(mapping);
        if (seen.insert(static_cast<int>(keyCode)).second)
        {
            map.define(keyCode, !generalLabel.isEmpty() ? generalLabel : (!usLabel.isEmpty() ? usLabel : keyCodeStr));
        }
    }
    return map;
}();

// keyCodes.ts:457 `export const EVENT_KEY_CODE_MAP: { [keyCode: number]: KeyCode } = new Array(230)`
// 基准的未赋值槽取到 undefined，消费侧一律回落到 KeyCode.Unknown；此处默认值即 KeyCode::Unknown。
inline std::array<KeyCode, 230> EVENT_KEY_CODE_MAP = []() {
    std::array<KeyCode, 230> result{};
    for (const auto &mapping : mappings)
    {
        const unsigned eventKeyCode = std::get<5>(mapping);
        if (eventKeyCode)
        {
            result[eventKeyCode] = std::get<3>(mapping);
        }
    }
    return result;
}();

// keyCodes.ts:458 `export const NATIVE_WINDOWS_KEY_CODE_TO_KEY_CODE: { [nativeKeyCode: string]: KeyCode } = {}`
inline std::map<QString, KeyCode> NATIVE_WINDOWS_KEY_CODE_TO_KEY_CODE = []() {
    std::map<QString, KeyCode> result;
    for (const auto &mapping : mappings)
    {
        const QString &vkey = std::get<6>(mapping);
        if (!vkey.isEmpty())
        {
            result[vkey] = std::get<3>(mapping);
        }
    }
    return result;
}();

// keyCodes.ts:459 `export const SCAN_CODE_STR_TO_EVENT_KEY_CODE: { [scanCodeStr: string]: number } = {}`
inline std::map<QString, unsigned> SCAN_CODE_STR_TO_EVENT_KEY_CODE = []() {
    std::map<QString, unsigned> result;
    for (const auto &mapping : mappings)
    {
        const QString &scanCodeStr = std::get<2>(mapping);
        if (!scanCodeStr.isEmpty())
        {
            result[scanCodeStr] = std::get<5>(mapping);
        }
    }
    return result;
}();

// keyCodes.ts:460 `const scanCodeIntToStr: string[] = []`
// keyCodes.ts:461 `const scanCodeStrToInt: { [code: string]: number } = Object.create(null)`
// keyCodes.ts:462 `const scanCodeLowerCaseStrToInt: { [code: string]: number } = Object.create(null)`
// 三张扫描码表都按「同一 scanCode 首见者保留」填充（keyCodes.ts:735-739）。
inline std::vector<QString> scanCodeIntToStr = []() {
    std::vector<QString> result(static_cast<size_t>(ScanCode::MAX_VALUE) + 1);
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const int scanCodeInt = static_cast<int>(std::get<1>(mapping));
        if (seen.insert(scanCodeInt).second)
        {
            result[static_cast<size_t>(scanCodeInt)] = std::get<2>(mapping);
        }
    }
    return result;
}();

inline std::map<QString, int> scanCodeStrToInt = []() {
    std::map<QString, int> result;
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const int scanCodeInt = static_cast<int>(std::get<1>(mapping));
        if (seen.insert(scanCodeInt).second)
        {
            result[std::get<2>(mapping)] = scanCodeInt;
        }
    }
    return result;
}();

inline std::map<QString, int> scanCodeLowerCaseStrToInt = []() {
    std::map<QString, int> result;
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const int scanCodeInt = static_cast<int>(std::get<1>(mapping));
        if (seen.insert(scanCodeInt).second)
        {
            result[std::get<2>(mapping).toLower()] = scanCodeInt;
        }
    }
    return result;
}();

// keyCodes.ts:464 `export const ScanCodeUtils = { lowerCaseToEnum, toEnum, toString }`
namespace ScanCodeUtils {

inline ScanCode lowerCaseToEnum(const QString &scanCode)
{
    const auto it = scanCodeLowerCaseStrToInt.find(scanCode);
    return it == scanCodeLowerCaseStrToInt.end() ? ScanCode::None : static_cast<ScanCode>(it->second);
}

inline ScanCode toEnum(const QString &scanCode)
{
    const auto it = scanCodeStrToInt.find(scanCode);
    return it == scanCodeStrToInt.end() ? ScanCode::None : static_cast<ScanCode>(it->second);
}

inline QString toString(ScanCode scanCode)
{
    const size_t index = static_cast<size_t>(scanCode);
    return index < scanCodeIntToStr.size() ? scanCodeIntToStr[index] : QStringLiteral("None");
}

} // namespace ScanCodeUtils

// keyCodes.ts:473 `export const IMMUTABLE_CODE_TO_KEY_CODE: KeyCode[] = []`
inline std::vector<KeyCode> IMMUTABLE_CODE_TO_KEY_CODE = []() {
    std::vector<KeyCode> result(static_cast<size_t>(ScanCode::MAX_VALUE) + 1, KeyCode::DependsOnKbLayout);
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const int scanCodeInt = static_cast<int>(std::get<1>(mapping));
        if (seen.insert(scanCodeInt).second && std::get<0>(mapping))
        {
            result[static_cast<size_t>(scanCodeInt)] = std::get<3>(mapping);
        }
    }
    return result;
}();

// keyCodes.ts:478 `export const IMMUTABLE_KEY_CODE_TO_CODE: ScanCode[] = []`
inline std::vector<ScanCode> IMMUTABLE_KEY_CODE_TO_CODE = []() {
    std::vector<ScanCode> result(static_cast<size_t>(KeyCode::MAX_VALUE) + 1, ScanCode::DependsOnKbLayout);
    std::set<int> seen;
    for (const auto &mapping : mappings)
    {
        const int scanCodeInt = static_cast<int>(std::get<1>(mapping));
        if (!seen.insert(scanCodeInt).second || !std::get<0>(mapping))
        {
            continue;
        }
        const KeyCode keyCode = std::get<3>(mapping);
        if (keyCode != KeyCode::Unknown && keyCode != KeyCode::Enter && !isModifierKey(keyCode))
        {
            result[static_cast<size_t>(static_cast<int>(keyCode))] = static_cast<ScanCode>(scanCodeInt);
        }
    }
    // keyCodes.ts:767 手工补 Enter（上方因与 NumpadEnter 重复被排除）
    result[static_cast<size_t>(static_cast<int>(KeyCode::Enter))] = ScanCode::Enter;
    return result;
}();

// keyCodes.ts:771 `export namespace KeyCodeUtils`
namespace KeyCodeUtils {

inline QString toString(KeyCode keyCode) { return uiMap.keyCodeToStr(keyCode); }

inline KeyCode fromString(const QString &key) { return uiMap.strToKeyCode(key); }

inline QString toUserSettingsUS(KeyCode keyCode) { return userSettingsUSMap.keyCodeToStr(keyCode); }

inline QString toUserSettingsGeneral(KeyCode keyCode) { return userSettingsGeneralMap.keyCodeToStr(keyCode); }

inline KeyCode fromUserSettings(const QString &key)
{
    const KeyCode us = userSettingsUSMap.strToKeyCode(key);
    return us != KeyCode::Unknown ? us : userSettingsGeneralMap.strToKeyCode(key);
}

// keyCodes.ts:789 `toElectronAccelerator(keyCode): string | null`——基准的 null 用空 optional 承载。
inline std::optional<QString> toElectronAccelerator(KeyCode keyCode)
{
    if (keyCode >= KeyCode::Numpad0 && keyCode <= KeyCode::NumpadDivide)
    {
        return std::nullopt;
    }

    switch (keyCode)
    {
        case KeyCode::UpArrow: return QStringLiteral("Up");
        case KeyCode::DownArrow: return QStringLiteral("Down");
        case KeyCode::LeftArrow: return QStringLiteral("Left");
        case KeyCode::RightArrow: return QStringLiteral("Right");
        case KeyCode::Delete: return QStringLiteral("Delete");
        default: break;
    }

    return uiMap.keyCodeToStr(keyCode);
}

} // namespace KeyCodeUtils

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

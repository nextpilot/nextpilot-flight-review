#pragma once

// 对位 VSCode `src/vs/base/common/keybindingParser.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件搬 `KeybindingParser`（keybindingParser.ts:10-101）的全部静态成员：
//   `_readModifiers`（:12-69）、`parseChord`（:71-81）、`parseKeybinding`（:83-100）。
//
// 语言承载差异（如实标注）：
//   - 基准 `_readModifiers` 返回匿名对象 `{ remains, ctrl, shift, alt, meta, key }`；C++ 无匿名
//     结构类型，用 `std::tuple` 按同序承载（下标 0 = remains、1 = ctrl、2 = shift、3 = alt、
//     4 = meta、5 = key）。
//   - 基准 `parseChord` 返回 `[Chord, string]`，用 `std::pair<std::shared_ptr<Chord>, QString>` 承载。
//   - 基准 `Keybinding | null` → `std::optional<Keybinding>`。
//   - 基准的正则 `/^ctrl(\+|\-)/` 等前缀判定用 `startsWith` + 定长截断承载；
//     扫描码方括号形式 `/^\[([^\]]+)\]$/` 用 `QRegularExpression` 同名匹配。
//   - 基准私有静态成员在 C++ 用私有静态函数（同一名字）。

#include "base/common/keyCodes.h"
#include "base/common/keybindings.h"

#include <QRegularExpression>
#include <QString>

#include <memory>
#include <optional>
#include <tuple>
#include <utility>

namespace nextpilot::plotscope::base {

// keybindingParser.ts:10 `export class KeybindingParser`
class KeybindingParser
{
public:
    static std::optional<Keybinding> parseKeybinding(const QString &input);

private:
    static std::tuple<QString, bool, bool, bool, bool, QString> _readModifiers(QString input);
    static std::pair<std::shared_ptr<Chord>, QString> parseChord(const QString &input);
};

// keybindingParser.ts:12 `private static _readModifiers(input: string)`
inline std::tuple<QString, bool, bool, bool, bool, QString> KeybindingParser::_readModifiers(QString input)
{
    input = input.toLower().trimmed();

    bool ctrl = false;
    bool shift = false;
    bool alt = false;
    bool meta = false;

    bool matchedModifier;

    do
    {
        matchedModifier = false;
        if (input.startsWith(QStringLiteral("ctrl+")) || input.startsWith(QStringLiteral("ctrl-")))
        {
            ctrl = true;
            input = input.mid(QStringLiteral("ctrl-").length());
            matchedModifier = true;
        }
        if (input.startsWith(QStringLiteral("shift+")) || input.startsWith(QStringLiteral("shift-")))
        {
            shift = true;
            input = input.mid(QStringLiteral("shift-").length());
            matchedModifier = true;
        }
        if (input.startsWith(QStringLiteral("alt+")) || input.startsWith(QStringLiteral("alt-")))
        {
            alt = true;
            input = input.mid(QStringLiteral("alt-").length());
            matchedModifier = true;
        }
        if (input.startsWith(QStringLiteral("meta+")) || input.startsWith(QStringLiteral("meta-")))
        {
            meta = true;
            input = input.mid(QStringLiteral("meta-").length());
            matchedModifier = true;
        }
        if (input.startsWith(QStringLiteral("win+")) || input.startsWith(QStringLiteral("win-")))
        {
            meta = true;
            input = input.mid(QStringLiteral("win-").length());
            matchedModifier = true;
        }
        if (input.startsWith(QStringLiteral("cmd+")) || input.startsWith(QStringLiteral("cmd-")))
        {
            meta = true;
            input = input.mid(QStringLiteral("cmd-").length());
            matchedModifier = true;
        }
    } while (matchedModifier);

    QString key;

    const qsizetype firstSpaceIdx = input.indexOf(QStringLiteral(" "));
    if (firstSpaceIdx > 0)
    {
        key = input.left(firstSpaceIdx);
        input = input.mid(firstSpaceIdx);
    }
    else
    {
        key = input;
        input = QString();
    }

    return {input, ctrl, shift, alt, meta, key};
}

// keybindingParser.ts:71 `private static parseChord(input: string): [Chord, string]`
inline std::pair<std::shared_ptr<Chord>, QString> KeybindingParser::parseChord(const QString &input)
{
    const auto mods = _readModifiers(input);
    const QString &remains = std::get<0>(mods);
    const QString &key = std::get<5>(mods);

    static const QRegularExpression scanCodeRegex(QStringLiteral("^\\[([^\\]]+)\\]$"));
    const QRegularExpressionMatch scanCodeMatch = scanCodeRegex.match(key);
    if (scanCodeMatch.hasMatch())
    {
        const QString strScanCode = scanCodeMatch.captured(1);
        const ScanCode scanCode = ScanCodeUtils::lowerCaseToEnum(strScanCode);
        return {std::make_shared<ScanCodeChord>(std::get<1>(mods), std::get<2>(mods), std::get<3>(mods),
                                                std::get<4>(mods), scanCode),
                remains};
    }

    const KeyCode keyCode = KeyCodeUtils::fromUserSettings(key);
    return {std::make_shared<KeyCodeChord>(std::get<1>(mods), std::get<2>(mods), std::get<3>(mods), std::get<4>(mods),
                                           keyCode),
            remains};
}

// keybindingParser.ts:83 `static parseKeybinding(input: string): Keybinding | null`
inline std::optional<Keybinding> KeybindingParser::parseKeybinding(const QString &input)
{
    if (input.isEmpty())
    {
        return std::nullopt;
    }

    std::vector<std::shared_ptr<Chord>> chords;
    QString remaining = input;

    while (!remaining.isEmpty())
    {
        std::pair<std::shared_ptr<Chord>, QString> chord = parseChord(remaining);
        chords.push_back(chord.first);
        remaining = chord.second;
    }

    return chords.empty() ? std::nullopt : std::optional<Keybinding>(Keybinding(std::move(chords)));
}

} // namespace nextpilot::plotscope::base

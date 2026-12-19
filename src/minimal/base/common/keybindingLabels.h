#pragma once

// 对位 VSCode `src/vs/base/common/keybindingLabels.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `ModifierLabels`（:11）、`KeyLabelProvider`（:19）、`ModifierLabelProvider`（:23）、
// `UILabelProvider`（:53）、`AriaLabelProvider`（:80）、`ElectronAcceleratorLabelProvider`（:110）、
// `UserSettingsLabelProvider`（:133），以及模块私有的 `_simpleAsString`（:164）。
//
// 语言映射：
//   - `nls.localize(...)` 无本地化资源层，按仓库惯例取英文原文（key 与文案都保留在注释与常量里）。
//   - `KeyLabelProvider<T extends Modifiers> = (keybinding: T) => string | null` → 模板别名 + `std::function`，
//     `null` 用 `std::optional` 承载（“该键无法表达”）。
//   - `modifierLabels: ModifierLabels[]`（按 OperatingSystem 枚举值索引、0 位空占）→ 以 OperatingSystem
//     为键的只读表：C++ 的枚举不能当数组下标，索引语义由 map 承载。
//   - 返回值 `string | null` → `std::optional<QString>`。

#include "base/common/keybindings.h"
#include "base/common/platform.h"

#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 keybindingLabels.ts:11 ModifierLabels。
struct ModifierLabels
{
    QString ctrlKey;
    QString shiftKey;
    QString altKey;
    QString metaKey;
    QString separator;
};

// 对位 keybindingLabels.ts:19 KeyLabelProvider<T>。
template <typename T> using KeyLabelProvider = std::function<std::optional<QString>(const T &)>;

namespace {

// 对位 keybindingLabels.ts:154 _simpleAsString：按 Ctrl-Shift-Alt-Meta 顺序拼修饰键与主键。
inline QString _simpleAsString(const Modifiers &modifiers, const QString &key, const ModifierLabels &labels)
{
    QStringList result;

    if (modifiers.ctrlKey())
    {
        result.push_back(labels.ctrlKey);
    }
    if (modifiers.shiftKey())
    {
        result.push_back(labels.shiftKey);
    }
    if (modifiers.altKey())
    {
        result.push_back(labels.altKey);
    }
    if (modifiers.metaKey())
    {
        result.push_back(labels.metaKey);
    }

    // 主键本身
    if (!key.isEmpty())
    {
        result.push_back(key);
    }

    return result.join(labels.separator);
}

} // namespace

// 对位 keybindingLabels.ts:23 ModifierLabelProvider。
class ModifierLabelProvider
{
public:
    ModifierLabelProvider(const ModifierLabels &mac, const ModifierLabels &windows,
                          const ModifierLabels &linux = ModifierLabels{})
        // 基准的 0 号位空占在 map 承载下没有意义，只放三个真实操作系统条目；
        // linux 缺省取 windows（基准默认参数 `linux: ModifierLabels = windows`）。
        : modifierLabels{{OperatingSystem::Macintosh, mac},
                         {OperatingSystem::Windows, windows},
                         {OperatingSystem::Linux, linux.separator.isEmpty() ? windows : linux}}
    {
    }

    template <typename T>
    std::optional<QString> toLabel(OperatingSystem OS, const std::vector<T> &chords,
                                   const KeyLabelProvider<T> &keyLabelProvider) const
    {
        if (chords.empty())
        {
            return std::nullopt;
        }

        const auto labels = modifierLabels.find(OS);
        if (labels == modifierLabels.end())
        {
            return std::nullopt;
        }

        QStringList result;
        for (const T &chord : chords)
        {
            const std::optional<QString> keyLabel = keyLabelProvider(chord);
            if (!keyLabel)
            {
                // 该键无法表达
                return std::nullopt;
            }
            result.push_back(_simpleAsString(chord, *keyLabel, labels->second));
        }
        return result.join(QStringLiteral(" "));
    }

    const std::map<OperatingSystem, ModifierLabels> modifierLabels;
};

// 对位 keybindingLabels.ts:53 UILabelProvider：UI 显示的修饰键短样式。
inline const ModifierLabelProvider UILabelProvider{
    ModifierLabels{QStringLiteral("\u2303"), QStringLiteral("⇧"), QStringLiteral("⌥"), QStringLiteral("⌘"), QString()},
    ModifierLabels{QStringLiteral("Ctrl"), QStringLiteral("Shift"), QStringLiteral("Alt"), QStringLiteral("Windows"),
                   QStringLiteral("+")},
    ModifierLabels{QStringLiteral("Ctrl"), QStringLiteral("Shift"), QStringLiteral("Alt"), QStringLiteral("Super"),
                   QStringLiteral("+")}};

// 对位 keybindingLabels.ts:80 AriaLabelProvider：ARIA 长样式。
inline const ModifierLabelProvider AriaLabelProvider{
    ModifierLabels{QStringLiteral("Control"), QStringLiteral("Shift"), QStringLiteral("Option"),
                   QStringLiteral("Command"), QStringLiteral("+")},
    ModifierLabels{QStringLiteral("Control"), QStringLiteral("Shift"), QStringLiteral("Alt"), QStringLiteral("Windows"),
                   QStringLiteral("+")},
    ModifierLabels{QStringLiteral("Control"), QStringLiteral("Shift"), QStringLiteral("Alt"), QStringLiteral("Super"),
                   QStringLiteral("+")}};

// 对位 keybindingLabels.ts:110 ElectronAcceleratorLabelProvider：Electron 加速键样式（linux 复用 windows）。
inline const ModifierLabelProvider ElectronAcceleratorLabelProvider{
    ModifierLabels{QStringLiteral("Ctrl"), QStringLiteral("Shift"), QStringLiteral("Alt"), QStringLiteral("Cmd"),
                   QStringLiteral("+")},
    ModifierLabels{QStringLiteral("Ctrl"), QStringLiteral("Shift"), QStringLiteral("Alt"), QStringLiteral("Super"),
                   QStringLiteral("+")}};

// 对位 keybindingLabels.ts:130 UserSettingsLabelProvider：用户设置里的键位写法。
inline const ModifierLabelProvider UserSettingsLabelProvider{
    ModifierLabels{QStringLiteral("ctrl"), QStringLiteral("shift"), QStringLiteral("alt"), QStringLiteral("cmd"),
                   QStringLiteral("+")},
    ModifierLabels{QStringLiteral("ctrl"), QStringLiteral("shift"), QStringLiteral("alt"), QStringLiteral("win"),
                   QStringLiteral("+")},
    ModifierLabels{QStringLiteral("ctrl"), QStringLiteral("shift"), QStringLiteral("alt"), QStringLiteral("meta"),
                   QStringLiteral("+")}};

} // namespace nextpilot::plotscope::base

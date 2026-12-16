#pragma once

// 对位 VSCode `vs/base/common/themables.ts`：主题色/主题图标的纯数据类型与纯函数。
// 这里只放数据与判定，不做任何渲染 —— 渲染在浏览器层
// base/browser/ui/themeIconRenderer.h，Qt 适配特例）。

#include <QString>

#include <optional>

namespace nextpilot::plotscope::base {

// 对位 themables.ts:11 `ColorIdentifier` / `IconIdentifier`（均为字符串别名）。
using ColorIdentifier = QString;
using IconIdentifier = QString;

// 对位 themables.ts:15 `interface ThemeColor { id: string }`。
struct ThemeColor
{
    ColorIdentifier id;
};

// 对位 themables.ts:21 `ThemeColor.isThemeColor`。
inline bool isThemeColor(const ThemeColor &color) { return !color.id.isEmpty(); }

// 对位 themables.ts:25 `themeColorFromId(id)`。
inline ThemeColor themeColorFromId(const ColorIdentifier &id) { return ThemeColor{id}; }

// 对位 themables.ts:31 `interface ThemeIcon { readonly id: string; readonly color?: ThemeColor }`。
// 基准用 CSS 类 `codicon-<id>` 上色；Qt 无 CSS 变量链，`color` 交给渲染层解析成 QColor。
struct ThemeIcon
{
    // 对位 themables.ts:33-36 `ThemeIcon` 命名空间里的四个正则片段常量：C++ 的 struct 与
    // namespace 不能同名共存，故落成同名 struct 的静态常量，访问形态仍是 `ThemeIcon::xxx`。
    static inline const QString iconNameSegment = QStringLiteral("[A-Za-z0-9]+");
    static inline const QString iconNameExpression = QStringLiteral("[A-Za-z0-9-]+");
    static inline const QString iconModifierExpression = QStringLiteral("~[A-Za-z]+");
    static inline const QString iconNameCharacter = QStringLiteral("[A-Za-z0-9~-]");

    IconIdentifier id;
    std::optional<ThemeColor> color;
};

// 对位 themables.ts:78 `ThemeIcon.isThemeIcon`。
inline bool isThemeIcon(const ThemeIcon &icon) { return !icon.id.isEmpty(); }

// 对位 themables.ts:88 `ThemeIcon.fromId(id)`。
inline ThemeIcon themeIconFromId(const IconIdentifier &id) { return ThemeIcon{id, std::nullopt}; }

// 对位 themables.ts:92 `ThemeIcon.modify(icon, modifier)`：`~disabled` / `~spin` 修饰符。
inline ThemeIcon modifyThemeIcon(const ThemeIcon &icon, const QString &modifier)
{
    auto id = icon.id;
    const int tilde = id.lastIndexOf(QLatin1Char('~'));
    if (tilde != -1)
        id.truncate(tilde);
    if (!modifier.isEmpty())
        id += QLatin1Char('~') + modifier;
    return ThemeIcon{id, icon.color};
}

// 对位 themables.ts:102 `ThemeIcon.getModifier(icon)`。
inline QString themeIconModifier(const ThemeIcon &icon)
{
    const int tilde = icon.id.lastIndexOf(QLatin1Char('~'));
    return tilde == -1 ? QString() : icon.id.mid(tilde + 1);
}

// 对位 themables.ts:112 `ThemeIcon.isEqual(ti1, ti2)`。
inline bool isSameThemeIcon(const ThemeIcon &a, const ThemeIcon &b)
{
    return a.id == b.id && a.color.value_or(ThemeColor{}).id == b.color.value_or(ThemeColor{}).id;
}

} // namespace nextpilot::plotscope::base

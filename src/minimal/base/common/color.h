#pragma once

// 对位 VSCode `src/vs/base/common/color.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`roundFloat`（color.ts:9）、`RGBA`（:14）、`HSLA`（:46）、`HSVA`（:144）、
// `Color`（:234）、`Color.Format.CSS`（:521 起：formatRGB/formatRGBA/formatHSL/formatHSLA/
// _toTwoDigitHex/formatHex/formatHexA/format/parse/parseNamedKeyword/parseHex/_parseHexDigit）。
//
// 承载差异（如实标注）：
//   - 基准 `Color` 是 class + 同名 namespace 的声明合并（`Color.Format.CSS.*`）；C++ 不能给类追加
//     命名空间，故 `Format` / `CSS` 落成 `Color` 内的嵌套 struct，访问路径
//     `Color::Format::CSS::parseHex` 与基准逐段一致。
//   - 基准 `readonly r/g/b/a` 与 `readonly rgba` 落 `const` 成员（构造后不可变语义一致）。
//   - 基准 getter `get hsla()` / `get hsva()` 落同名取值方法 `hsla()` / `hsva()`（C++ 无属性）。
//   - 基准静态值 `Color.transparent` 与实例方法 `transparent(factor)` 在 TS 分属静态/实例两个域，
//     C++ 同类作用域不能重名，故静态值落 `transparentColor`（字段级改名承载，语义不变）。
//   - 基准 `_rgbaBrand` / `_hslaBrand` / `_hsvaBrand` 是 TS 名义类型品牌字段（无运行期行为），
//     C++ 无对应机制，不承载（如实缺失）。
//   - 基准 `constructor(arg: RGBA | HSLA | HSVA)` 落三个重载构造（参数类型即基准联合的三支）。
//   - 基准 `flatten(...backgrounds: Color[])` 的可变参数落 `std::vector<Color>`（调用形状差异）。
//   - 基准 `Math.round` / `| 0` / `>>> 0` 逐点落 `std::lround` / `static_cast<int>` /
//     `static_cast<uint32_t>`；`roundFloat` 的 `Math.pow(10, n)` 落 `std::pow(10.0, n)`。
//   - 基准 `readonly white/black/red/blue/green/cyan/lightgrey` 落 `inline static const Color`
//     （C++17 内联静态成员，取值语义一致）。
//   - 基准 `Color.Format.CSS.parse` 里的正则命名捕获组落 `QRegularExpressionMatch::captured(u"r")`，
//     未命中时基准抛 `Invalid color format <css>`，本仓同样抛 `std::runtime_error`。

#include "base/common/charCode.h"

#include <QRegularExpression>
#include <QString>

#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <vector>

namespace nextpilot::plotscope::base {

// color.ts:9 `function roundFloat(number: number, decimalPoints: number): number`
inline double roundFloat(double number, int decimalPoints)
{
    const double decimal = std::pow(10.0, decimalPoints);
    return std::round(number * decimal) / decimal;
}

// color.ts:14 `export class RGBA`
class RGBA
{
public:
    // Red: integer in [0-255]
    int r;
    // Green: integer in [0-255]
    int g;
    // Blue: integer in [0-255]
    int b;
    // Alpha: float in [0-1]
    double a;

    explicit RGBA(int r, int g, int b, double a = 1)
        : r(std::min(255, std::max(0, r))), g(std::min(255, std::max(0, g))), b(std::min(255, std::max(0, b))),
          a(roundFloat(std::max(std::min(1.0, a), 0.0), 3))
    {
    }

    // color.ts:37 `static equals(a: RGBA, b: RGBA): boolean`
    static bool equals(const RGBA &a, const RGBA &b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }
};

// color.ts:46 `export class HSLA`
class HSLA
{
public:
    // Hue: integer in [0, 360]
    int h;
    // Saturation: float in [0, 1]
    double s;
    // Luminosity: float in [0, 1]
    double l;
    // Alpha: float in [0, 1]
    double a;

    explicit HSLA(int h, double s, double l, double a)
        : h(std::max(std::min(360, h), 0)), s(roundFloat(std::max(std::min(1.0, s), 0.0), 3)),
          l(roundFloat(std::max(std::min(1.0, l), 0.0), 3)), a(roundFloat(std::max(std::min(1.0, a), 0.0), 3))
    {
    }

    // color.ts:78 `static equals(a: HSLA, b: HSLA): boolean`
    static bool equals(const HSLA &a, const HSLA &b) { return a.h == b.h && a.s == b.s && a.l == b.l && a.a == b.a; }

    // color.ts:83 `static fromRGBA(rgba: RGBA): HSLA`
    // Converts an RGB color value to HSL. Conversion formula adapted from
    // http://en.wikipedia.org/wiki/HSL_color_space. Assumes r, g, and b are contained in the set
    // [0, 255] and returns h in the set [0, 360], s, and l in the set [0, 1].
    static HSLA fromRGBA(const RGBA &rgba)
    {
        const double r = rgba.r / 255.0;
        const double g = rgba.g / 255.0;
        const double b = rgba.b / 255.0;
        const double a = rgba.a;

        const double max = std::max({r, g, b});
        const double min = std::min({r, g, b});
        double h = 0;
        double s = 0;
        const double l = (min + max) / 2;
        const double chroma = max - min;

        if (chroma > 0)
        {
            s = std::min((l <= 0.5 ? chroma / (2 * l) : chroma / (2 - (2 * l))), 1.0);

            if (max == r)
            {
                h = (g - b) / chroma + (g < b ? 6 : 0);
            }
            else if (max == g)
            {
                h = (b - r) / chroma + 2;
            }
            else if (max == b)
            {
                h = (r - g) / chroma + 4;
            }

            h *= 60;
            h = std::round(h);
        }
        return HSLA(static_cast<int>(h), s, l, a);
    }

private:
    // color.ts:117 `private static _hue2rgb(p: number, q: number, t: number): number`
    static double _hue2rgb(double p, double q, double t)
    {
        if (t < 0)
        {
            t += 1;
        }
        if (t > 1)
        {
            t -= 1;
        }
        if (t < 1.0 / 6)
        {
            return p + (q - p) * 6 * t;
        }
        if (t < 1.0 / 2)
        {
            return q;
        }
        if (t < 2.0 / 3)
        {
            return p + (q - p) * (2.0 / 3 - t) * 6;
        }
        return p;
    }

public:
    // color.ts:133 `static toRGBA(hsla: HSLA): RGBA`
    // Converts an HSL color value to RGB. Assumes h in the set [0, 360], s and l in the set [0, 1]
    // and returns r, g, and b in the set [0, 255].
    static RGBA toRGBA(const HSLA &hsla)
    {
        const double h = hsla.h / 360.0;
        const double s = hsla.s;
        const double l = hsla.l;
        const double a = hsla.a;
        double r = 0;
        double g = 0;
        double b = 0;

        if (s == 0)
        {
            r = g = b = l; // achromatic
        }
        else
        {
            const double q = l < 0.5 ? l * (1 + s) : l + s - l * s;
            const double p = 2 * l - q;
            r = HSLA::_hue2rgb(p, q, h + 1.0 / 3);
            g = HSLA::_hue2rgb(p, q, h);
            b = HSLA::_hue2rgb(p, q, h - 1.0 / 3);
        }

        return RGBA(static_cast<int>(std::round(r * 255)), static_cast<int>(std::round(g * 255)),
                    static_cast<int>(std::round(b * 255)), a);
    }
};

// color.ts:144 `export class HSVA`
class HSVA
{
public:
    // Hue: integer in [0, 360]
    int h;
    // Saturation: float in [0, 1]
    double s;
    // Value: float in [0, 1]
    double v;
    // Alpha: float in [0, 1]
    double a;

    explicit HSVA(int h, double s, double v, double a)
        : h(std::max(std::min(360, h), 0)), s(roundFloat(std::max(std::min(1.0, s), 0.0), 3)),
          v(roundFloat(std::max(std::min(1.0, v), 0.0), 3)), a(roundFloat(std::max(std::min(1.0, a), 0.0), 3))
    {
    }

    // color.ts:176 `static equals(a: HSVA, b: HSVA): boolean`
    static bool equals(const HSVA &a, const HSVA &b) { return a.h == b.h && a.s == b.s && a.v == b.v && a.a == b.a; }

    // color.ts:181 `static fromRGBA(rgba: RGBA): HSVA`
    // from http://www.rapidtables.com/convert/color/rgb-to-hsv.htm
    static HSVA fromRGBA(const RGBA &rgba)
    {
        const double r = rgba.r / 255.0;
        const double g = rgba.g / 255.0;
        const double b = rgba.b / 255.0;
        const double cmax = std::max({r, g, b});
        const double cmin = std::min({r, g, b});
        const double delta = cmax - cmin;
        const double s = cmax == 0 ? 0 : (delta / cmax);
        double m = 0;

        if (delta == 0)
        {
            m = 0;
        }
        else if (cmax == r)
        {
            // 基准 `((((g - b) / delta) % 6) + 6) % 6`：JS `%` 对负数保留符号，C++ 同（fmod 语义一致），
            // 但 std::fmod 与 JS `%` 对负零/负值的符号处理相同，故逐字搬运。
            m = std::fmod(std::fmod(((g - b) / delta), 6) + 6, 6);
        }
        else if (cmax == g)
        {
            m = ((b - r) / delta) + 2;
        }
        else
        {
            m = ((r - g) / delta) + 4;
        }

        return HSVA(static_cast<int>(std::round(m * 60)), s, cmax, rgba.a);
    }

    // color.ts:200 `static toRGBA(hsva: HSVA): RGBA`
    // from http://www.rapidtables.com/convert/color/hsv-to-rgb.htm
    static RGBA toRGBA(const HSVA &hsva)
    {
        const int h = hsva.h;
        const double s = hsva.s;
        const double v = hsva.v;
        const double a = hsva.a;
        const double c = v * s;
        const double x = c * (1 - std::abs(std::fmod(h / 60.0, 2) - 1));
        const double m = v - c;
        double r = 0;
        double g = 0;
        double b = 0;

        if (h < 60)
        {
            r = c;
            g = x;
        }
        else if (h < 120)
        {
            r = x;
            g = c;
        }
        else if (h < 180)
        {
            g = c;
            b = x;
        }
        else if (h < 240)
        {
            g = x;
            b = c;
        }
        else if (h < 300)
        {
            r = x;
            b = c;
        }
        else if (h <= 360)
        {
            r = c;
            b = x;
        }

        r = std::round((r + m) * 255);
        g = std::round((g + m) * 255);
        b = std::round((b + m) * 255);

        return RGBA(static_cast<int>(r), static_cast<int>(g), static_cast<int>(b), a);
    }
};

// color.ts:234 `export class Color`
class Color
{
private:
    // color.ts:250 `private _hsla?: HSLA`
    mutable std::optional<HSLA> _hsla;
    // color.ts:258 `private _hsva?: HSVA`
    mutable std::optional<HSVA> _hsva;

    // color.ts:311 `private static _relativeLuminanceForComponent(color: number): number`
    static double _relativeLuminanceForComponent(int color)
    {
        const double c = color / 255.0;
        return (c <= 0.03928) ? c / 12.92 : std::pow(((c + 0.055) / 1.055), 2.4);
    }

    // color.ts:503 `private static _flatten(foreground: Color, background: Color)`
    static Color _flatten(const Color &foreground, const Color &background)
    {
        const double backgroundAlpha = 1 - foreground.rgba.a;
        return Color(RGBA(static_cast<int>(backgroundAlpha * background.rgba.r + foreground.rgba.a * foreground.rgba.r),
                          static_cast<int>(backgroundAlpha * background.rgba.g + foreground.rgba.a * foreground.rgba.g),
                          static_cast<int>(backgroundAlpha * background.rgba.b + foreground.rgba.a * foreground.rgba.b),
                          1));
    }

    // color.ts:513 `private _toString?: string`
    mutable std::optional<QString> _toString;
    // color.ts:522 `private _toNumber32Bit?: number`
    mutable std::optional<uint32_t> _toNumber32Bit;

public:
    // color.ts:241 `readonly rgba: RGBA`
    RGBA rgba;

    // color.ts:236 `static fromHex(hex: string): Color`
    static Color fromHex(const QString &hex);

    // color.ts:240 `static equals(a: Color | null, b: Color | null): boolean`
    static bool equals(const std::optional<Color> &a, const std::optional<Color> &b)
    {
        if (!a && !b)
        {
            return true;
        }
        if (!a || !b)
        {
            return false;
        }
        return a->equals(*b);
    }

    // color.ts:243 `get hsla(): HSLA`
    HSLA hsla() const
    {
        if (this->_hsla)
        {
            return *this->_hsla;
        }
        return HSLA::fromRGBA(this->rgba);
    }

    // color.ts:251 `get hsva(): HSVA`
    HSVA hsva() const
    {
        if (this->_hsva)
        {
            return *this->_hsva;
        }
        return HSVA::fromRGBA(this->rgba);
    }

    // color.ts:263 `constructor(arg: RGBA | HSLA | HSVA)`（三支联合 → 三个重载）
    explicit Color(const RGBA &arg) : rgba(arg) {}
    explicit Color(const HSLA &arg) : _hsla(arg), rgba(HSLA::toRGBA(arg)) {}
    explicit Color(const HSVA &arg) : _hsva(arg), rgba(HSVA::toRGBA(arg)) {}

    // color.ts:279 `equals(other: Color | null): boolean`
    bool equals(const std::optional<Color> &other) const
    {
        return other.has_value() && RGBA::equals(this->rgba, other->rgba) &&
               HSLA::equals(this->hsla(), other->hsla()) && HSVA::equals(this->hsva(), other->hsva());
    }

    // color.ts:286 `getRelativeLuminance(): number`
    // http://www.w3.org/TR/WCAG20/#relativeluminancedef
    // Returns the number in the set [0, 1]. 0 => Darkest Black. 1 => Lightest white.
    double getRelativeLuminance() const
    {
        const double R = Color::_relativeLuminanceForComponent(this->rgba.r);
        const double G = Color::_relativeLuminanceForComponent(this->rgba.g);
        const double B = Color::_relativeLuminanceForComponent(this->rgba.b);
        const double luminance = 0.2126 * R + 0.7152 * G + 0.0722 * B;

        return roundFloat(luminance, 4);
    }

    // color.ts:297 `reduceRelativeLuminace(foreground: Color, ratio: number): Color`
    // Reduces the "foreground" color on this "background" color until it is below the relative
    // luminance ratio.
    Color reduceRelativeLuminace(const Color &foreground, double ratio) const
    {
        // This is a naive but fast approach to reducing luminance as converting to
        // HSL and back is expensive
        int fgR = foreground.rgba.r;
        int fgG = foreground.rgba.g;
        int fgB = foreground.rgba.b;

        double cr = this->getContrastRatio(foreground);
        while (cr < ratio && (fgR > 0 || fgG > 0 || fgB > 0))
        {
            // Reduce by 10% until the ratio is hit
            fgR -= std::max(0, static_cast<int>(std::ceil(fgR * 0.1)));
            fgG -= std::max(0, static_cast<int>(std::ceil(fgG * 0.1)));
            fgB -= std::max(0, static_cast<int>(std::ceil(fgB * 0.1)));
            cr = this->getContrastRatio(Color(RGBA(fgR, fgG, fgB)));
        }

        return Color(RGBA(fgR, fgG, fgB));
    }

    // color.ts:320 `increaseRelativeLuminace(foreground: Color, ratio: number): Color`
    // Increases the "foreground" color on this "background" color until it is above the relative
    // luminance ratio.
    Color increaseRelativeLuminace(const Color &foreground, double ratio) const
    {
        // This is a naive but fast approach to reducing luminance as converting to
        // HSL and back is expensive
        int fgR = foreground.rgba.r;
        int fgG = foreground.rgba.g;
        int fgB = foreground.rgba.b;
        double cr = this->getContrastRatio(foreground);
        while (cr < ratio && (fgR < 0xFF || fgG < 0xFF || fgB < 0xFF))
        {
            fgR = std::min(0xFF, fgR + static_cast<int>(std::ceil((255 - fgR) * 0.1)));
            fgG = std::min(0xFF, fgG + static_cast<int>(std::ceil((255 - fgG) * 0.1)));
            fgB = std::min(0xFF, fgB + static_cast<int>(std::ceil((255 - fgB) * 0.1)));
            cr = this->getContrastRatio(Color(RGBA(fgR, fgG, fgB)));
        }

        return Color(RGBA(fgR, fgG, fgB));
    }

    // color.ts:335 `getContrastRatio(another: Color): number`
    // http://www.w3.org/TR/WCAG20/#contrast-ratiodef
    // Returns the contrast ratio number in the set [1, 21].
    double getContrastRatio(const Color &another) const
    {
        const double lum1 = this->getRelativeLuminance();
        const double lum2 = another.getRelativeLuminance();
        return lum1 > lum2 ? (lum1 + 0.05) / (lum2 + 0.05) : (lum2 + 0.05) / (lum1 + 0.05);
    }

    // color.ts:347 `isDarker(): boolean`
    // http://24ways.org/2010/calculating-color-contrast
    bool isDarker() const
    {
        const double yiq = (this->rgba.r * 299 + this->rgba.g * 587 + this->rgba.b * 114) / 1000.0;
        return yiq < 128;
    }

    // color.ts:356 `isLighter(): boolean`
    // http://24ways.org/2010/calculating-color-contrast
    bool isLighter() const
    {
        const double yiq = (this->rgba.r * 299 + this->rgba.g * 587 + this->rgba.b * 114) / 1000.0;
        return yiq >= 128;
    }

    // color.ts:362 `isLighterThan(another: Color): boolean`
    bool isLighterThan(const Color &another) const
    {
        const double lum1 = this->getRelativeLuminance();
        const double lum2 = another.getRelativeLuminance();
        return lum1 > lum2;
    }

    // color.ts:368 `isDarkerThan(another: Color): boolean`
    bool isDarkerThan(const Color &another) const
    {
        const double lum1 = this->getRelativeLuminance();
        const double lum2 = another.getRelativeLuminance();
        return lum1 < lum2;
    }

    // color.ts:384 `ensureConstrast(foreground: Color, ratio: number): Color`
    // Based on xterm.js: given a foreground color and a background color, either increase or reduce
    // the luminance of the foreground color until the specified contrast ratio is met.
    Color ensureConstrast(const Color &foreground, double ratio) const
    {
        const double bgL = this->getRelativeLuminance();
        const double fgL = foreground.getRelativeLuminance();
        const double cr = this->getContrastRatio(foreground);
        if (cr < ratio)
        {
            if (fgL < bgL)
            {
                const Color resultA = this->reduceRelativeLuminace(foreground, ratio);
                const double resultARatio = this->getContrastRatio(resultA);
                if (resultARatio < ratio)
                {
                    const Color resultB = this->increaseRelativeLuminace(foreground, ratio);
                    const double resultBRatio = this->getContrastRatio(resultB);
                    return resultARatio > resultBRatio ? resultA : resultB;
                }
                return resultA;
            }
            const Color resultA = this->increaseRelativeLuminace(foreground, ratio);
            const double resultARatio = this->getContrastRatio(resultA);
            if (resultARatio < ratio)
            {
                const Color resultB = this->reduceRelativeLuminace(foreground, ratio);
                const double resultBRatio = this->getContrastRatio(resultB);
                return resultARatio > resultBRatio ? resultA : resultB;
            }
            return resultA;
        }

        return foreground;
    }

    // color.ts:420 `lighten(factor: number): Color`
    Color lighten(double factor) const
    {
        return Color(HSLA(this->hsla().h, this->hsla().s, this->hsla().l + this->hsla().l * factor, this->hsla().a));
    }

    // color.ts:424 `darken(factor: number): Color`
    Color darken(double factor) const
    {
        return Color(HSLA(this->hsla().h, this->hsla().s, this->hsla().l - this->hsla().l * factor, this->hsla().a));
    }

    // color.ts:428 `transparent(factor: number): Color`
    Color transparent(double factor) const
    {
        const RGBA &rgba = this->rgba;
        return Color(RGBA(rgba.r, rgba.g, rgba.b, rgba.a * factor));
    }

    // color.ts:433 `isTransparent(): boolean`
    bool isTransparent() const { return this->rgba.a == 0; }

    // color.ts:437 `isOpaque(): boolean`
    bool isOpaque() const { return this->rgba.a == 1; }

    // color.ts:441 `opposite(): Color`
    Color opposite() const
    {
        return Color(RGBA(255 - this->rgba.r, 255 - this->rgba.g, 255 - this->rgba.b, this->rgba.a));
    }

    // color.ts:445 `blend(c: Color): Color`
    Color blend(const Color &c) const
    {
        const RGBA &rgba = c.rgba;

        // Convert to 0..1 opacity
        const double thisA = this->rgba.a;
        const double colorA = rgba.a;

        const double a = thisA + colorA * (1 - thisA);
        if (a < 1e-6)
        {
            return Color::transparentColor;
        }

        const double r = this->rgba.r * thisA / a + rgba.r * colorA * (1 - thisA) / a;
        const double g = this->rgba.g * thisA / a + rgba.g * colorA * (1 - thisA) / a;
        const double b = this->rgba.b * thisA / a + rgba.b * colorA * (1 - thisA) / a;

        return Color(RGBA(static_cast<int>(r), static_cast<int>(g), static_cast<int>(b), a));
    }

    // color.ts:469 `mix(color: Color, factor: number = 0.5): Color`
    Color mix(const Color &color, double factor = 0.5) const
    {
        const double normalize = std::min(std::max(factor, 0.0), 1.0);
        const RGBA &thisRGBA = this->rgba;
        const RGBA &otherRGBA = color.rgba;

        const double r = thisRGBA.r + (otherRGBA.r - thisRGBA.r) * normalize;
        const double g = thisRGBA.g + (otherRGBA.g - thisRGBA.g) * normalize;
        const double b = thisRGBA.b + (otherRGBA.b - thisRGBA.b) * normalize;
        const double a = thisRGBA.a + (otherRGBA.a - thisRGBA.a) * normalize;

        return Color(RGBA(static_cast<int>(r), static_cast<int>(g), static_cast<int>(b), a));
    }

    // color.ts:483 `makeOpaque(opaqueBackground: Color): Color`
    Color makeOpaque(const Color &opaqueBackground) const
    {
        if (this->isOpaque() || opaqueBackground.rgba.a != 1)
        {
            // only allow to blend onto a non-opaque color onto a opaque color
            return *this;
        }

        const RGBA &rgba = this->rgba;
        const double a = rgba.a;

        // https://stackoverflow.com/questions/12228548/finding-equivalent-color-with-opacity
        return Color(RGBA(static_cast<int>(opaqueBackground.rgba.r - a * (opaqueBackground.rgba.r - rgba.r)),
                          static_cast<int>(opaqueBackground.rgba.g - a * (opaqueBackground.rgba.g - rgba.g)),
                          static_cast<int>(opaqueBackground.rgba.b - a * (opaqueBackground.rgba.b - rgba.b)), 1));
    }

    // color.ts:497 `flatten(...backgrounds: Color[]): Color`
    Color flatten(const std::vector<Color> &backgrounds) const;

    // color.ts:511 `toString(): string`（类外定义：需要 Format::CSS 完整类型）
    QString toString() const;

    // color.ts:520 `toNumber32Bit(): number`
    uint32_t toNumber32Bit() const
    {
        if (!this->_toNumber32Bit)
        {
            this->_toNumber32Bit =
                (static_cast<uint32_t>(this->rgba.r) << 24 | static_cast<uint32_t>(this->rgba.g) << 16 |
                 static_cast<uint32_t>(this->rgba.b) << 8 | static_cast<uint32_t>(this->rgba.a * 0xFF) << 0);
        }
        return *this->_toNumber32Bit;
    }

    // color.ts:532 `static getLighterColor(of: Color, relative: Color, factor?: number): Color`
    static Color getLighterColor(const Color &of, const Color &relative, std::optional<double> factor = std::nullopt)
    {
        if (of.isLighterThan(relative))
        {
            return of;
        }
        double effectiveFactor = factor ? *factor : 0.5;
        const double lum1 = of.getRelativeLuminance();
        const double lum2 = relative.getRelativeLuminance();
        effectiveFactor = effectiveFactor * (lum2 - lum1) / lum2;
        return of.lighten(effectiveFactor);
    }

    // color.ts:543 `static getDarkerColor(of: Color, relative: Color, factor?: number): Color`
    static Color getDarkerColor(const Color &of, const Color &relative, std::optional<double> factor = std::nullopt)
    {
        if (of.isDarkerThan(relative))
        {
            return of;
        }
        double effectiveFactor = factor ? *factor : 0.5;
        const double lum1 = of.getRelativeLuminance();
        const double lum2 = relative.getRelativeLuminance();
        effectiveFactor = effectiveFactor * (lum1 - lum2) / lum1;
        return of.darken(effectiveFactor);
    }

    // color.ts:553-561 静态色板（`transparent` 见文件头改名说明）。
    // 类内只声明、类外定义：自身类型 `Color` 的静态成员不能在内联定义处取自身完整类型。
    static const Color white;
    static const Color black;
    static const Color red;
    static const Color blue;
    static const Color green;
    static const Color cyan;
    static const Color lightgrey;
    static const Color transparentColor; // 基准 `Color.transparent`

    // color.ts:563 `export namespace Color { export namespace Format { export namespace CSS { ... } } }`
    struct Format;
};

// color.ts:553-561 静态色板定义（类内仅声明）
inline const Color Color::white{RGBA(255, 255, 255, 1)};
inline const Color Color::black{RGBA(0, 0, 0, 1)};
inline const Color Color::red{RGBA(255, 0, 0, 1)};
inline const Color Color::blue{RGBA(0, 0, 255, 1)};
inline const Color Color::green{RGBA(0, 255, 0, 1)};
inline const Color Color::cyan{RGBA(0, 255, 255, 1)};
inline const Color Color::lightgrey{RGBA(211, 211, 211, 1)};
inline const Color Color::transparentColor{RGBA(0, 0, 0, 0)}; // 基准 `Color.transparent`

struct Color::Format
{
    struct CSS
    {
        // color.ts:566 `formatRGB(color: Color): string`
        static QString formatRGB(const Color &color)
        {
            if (color.rgba.a == 1)
            {
                return QStringLiteral("rgb(%1, %2, %3)").arg(color.rgba.r).arg(color.rgba.g).arg(color.rgba.b);
            }

            return CSS::formatRGBA(color);
        }

        // color.ts:573 `formatRGBA(color: Color): string`
        static QString formatRGBA(const Color &color)
        {
            // 基准 ``+${(color.rgba.a).toFixed(2)}``：两位小数并去掉尾随零
            const auto fixed = [](double value) {
                QString text = QString::number(value, 'f', 2);
                if (text.contains(QLatin1Char('.')))
                {
                    while (text.endsWith(QLatin1Char('0')))
                    {
                        text.chop(1);
                    }
                    if (text.endsWith(QLatin1Char('.')))
                    {
                        text.chop(1);
                    }
                }
                return text;
            };

            return QStringLiteral("rgba(%1, %2, %3, %4)")
                .arg(color.rgba.r)
                .arg(color.rgba.g)
                .arg(color.rgba.b)
                .arg(fixed(color.rgba.a));
        }

        // color.ts:577 `formatHSL(color: Color): string`
        static QString formatHSL(const Color &color)
        {
            if (color.hsla().a == 1)
            {
                return QStringLiteral("hsl(%1, %2%, %3%)")
                    .arg(color.hsla().h)
                    .arg(static_cast<int>(std::round(color.hsla().s * 100)))
                    .arg(static_cast<int>(std::round(color.hsla().l * 100)));
            }

            return CSS::formatHSLA(color);
        }

        // color.ts:584 `formatHSLA(color: Color): string`
        static QString formatHSLA(const Color &color)
        {
            return QStringLiteral("hsla(%1, %2%, %3%, %4)")
                .arg(color.hsla().h)
                .arg(static_cast<int>(std::round(color.hsla().s * 100)))
                .arg(static_cast<int>(std::round(color.hsla().l * 100)))
                .arg(QString::number(color.hsla().a, 'f', 2)); // 基准 `a.toFixed(2)`
        }

    private:
        // color.ts:589 `function _toTwoDigitHex(n: number): string`
        static QString _toTwoDigitHex(int n)
        {
            const QString r = QString::number(n, 16);
            return r.length() != 2 ? QStringLiteral("0") + r : r;
        }

    public:
        // color.ts:597 `formatHex(color: Color): string`（#RRGGBB）
        static QString formatHex(const Color &color)
        {
            return QStringLiteral("#%1%2%3")
                .arg(CSS::_toTwoDigitHex(color.rgba.r))
                .arg(CSS::_toTwoDigitHex(color.rgba.g))
                .arg(CSS::_toTwoDigitHex(color.rgba.b));
        }

        // color.ts:605 `formatHexA(color: Color, compact = false): string`（#RRGGBBAA）
        static QString formatHexA(const Color &color, bool compact = false)
        {
            if (compact && color.rgba.a == 1)
            {
                return CSS::formatHex(color);
            }

            return QStringLiteral("#%1%2%3%4")
                .arg(CSS::_toTwoDigitHex(color.rgba.r))
                .arg(CSS::_toTwoDigitHex(color.rgba.g))
                .arg(CSS::_toTwoDigitHex(color.rgba.b))
                .arg(CSS::_toTwoDigitHex(static_cast<int>(std::round(color.rgba.a * 255))));
        }

        // color.ts:619 `format(color: Color): string`
        // The default format will use HEX if opaque and RGBA otherwise.
        static QString format(const Color &color)
        {
            if (color.isOpaque())
            {
                return CSS::formatHex(color);
            }

            return CSS::formatRGBA(color);
        }

        // color.ts:631 `parse(css: string): Color | null`
        // Parse a CSS color and return a Color.
        static std::optional<Color> parse(const QString &css)
        {
            if (css == QStringLiteral("transparent"))
            {
                return Color::transparentColor;
            }
            if (css.startsWith(QLatin1Char('#')))
            {
                return CSS::parseHex(css);
            }
            if (css.startsWith(QStringLiteral("rgba(")))
            {
                static const QRegularExpression rgbaPattern(QStringLiteral(
                    R"(rgba\((?<r>(?:\+|-)?\d+), *(?<g>(?:\+|-)?\d+), *(?<b>(?:\+|-)?\d+), *(?<a>(?:\+|-)?\d+(\.\d+)?)\))"));
                const QRegularExpressionMatch color = rgbaPattern.match(css);
                if (!color.hasMatch())
                {
                    throw std::runtime_error((QStringLiteral("Invalid color format ") + css).toStdString());
                }
                const int r = color.captured(QStringLiteral("r")).toInt();
                const int g = color.captured(QStringLiteral("g")).toInt();
                const int b = color.captured(QStringLiteral("b")).toInt();
                const double a = color.captured(QStringLiteral("a")).toDouble();
                return Color(RGBA(r, g, b, a));
            }
            if (css.startsWith(QStringLiteral("rgb(")))
            {
                static const QRegularExpression rgbPattern(
                    QStringLiteral(R"(rgb\((?<r>(?:\+|-)?\d+), *(?<g>(?:\+|-)?\d+), *(?<b>(?:\+|-)?\d+)\))"));
                const QRegularExpressionMatch color = rgbPattern.match(css);
                if (!color.hasMatch())
                {
                    throw std::runtime_error((QStringLiteral("Invalid color format ") + css).toStdString());
                }
                const int r = color.captured(QStringLiteral("r")).toInt();
                const int g = color.captured(QStringLiteral("g")).toInt();
                const int b = color.captured(QStringLiteral("b")).toInt();
                return Color(RGBA(r, g, b));
            }
            // TODO: Support more formats as needed
            return CSS::parseNamedKeyword(css);
        }

    private:
        // color.ts:667 `function parseNamedKeyword(css: string): Color | null`
        static std::optional<Color> parseNamedKeyword(const QString &css)
        {
            // https://drafts.csswg.org/css-color/#named-colors
            if (css == QStringLiteral("aliceblue"))
                return Color(RGBA(240, 248, 255, 1));
            if (css == QStringLiteral("antiquewhite"))
                return Color(RGBA(250, 235, 215, 1));
            if (css == QStringLiteral("aqua"))
                return Color(RGBA(0, 255, 255, 1));
            if (css == QStringLiteral("aquamarine"))
                return Color(RGBA(127, 255, 212, 1));
            if (css == QStringLiteral("azure"))
                return Color(RGBA(240, 255, 255, 1));
            if (css == QStringLiteral("beige"))
                return Color(RGBA(245, 245, 220, 1));
            if (css == QStringLiteral("bisque"))
                return Color(RGBA(255, 228, 196, 1));
            if (css == QStringLiteral("black"))
                return Color(RGBA(0, 0, 0, 1));
            if (css == QStringLiteral("blanchedalmond"))
                return Color(RGBA(255, 235, 205, 1));
            if (css == QStringLiteral("blue"))
                return Color(RGBA(0, 0, 255, 1));
            if (css == QStringLiteral("blueviolet"))
                return Color(RGBA(138, 43, 226, 1));
            if (css == QStringLiteral("brown"))
                return Color(RGBA(165, 42, 42, 1));
            if (css == QStringLiteral("burlywood"))
                return Color(RGBA(222, 184, 135, 1));
            if (css == QStringLiteral("cadetblue"))
                return Color(RGBA(95, 158, 160, 1));
            if (css == QStringLiteral("chartreuse"))
                return Color(RGBA(127, 255, 0, 1));
            if (css == QStringLiteral("chocolate"))
                return Color(RGBA(210, 105, 30, 1));
            if (css == QStringLiteral("coral"))
                return Color(RGBA(255, 127, 80, 1));
            if (css == QStringLiteral("cornflowerblue"))
                return Color(RGBA(100, 149, 237, 1));
            if (css == QStringLiteral("cornsilk"))
                return Color(RGBA(255, 248, 220, 1));
            if (css == QStringLiteral("crimson"))
                return Color(RGBA(220, 20, 60, 1));
            if (css == QStringLiteral("cyan"))
                return Color(RGBA(0, 255, 255, 1));
            if (css == QStringLiteral("darkblue"))
                return Color(RGBA(0, 0, 139, 1));
            if (css == QStringLiteral("darkcyan"))
                return Color(RGBA(0, 139, 139, 1));
            if (css == QStringLiteral("darkgoldenrod"))
                return Color(RGBA(184, 134, 11, 1));
            if (css == QStringLiteral("darkgray"))
                return Color(RGBA(169, 169, 169, 1));
            if (css == QStringLiteral("darkgreen"))
                return Color(RGBA(0, 100, 0, 1));
            if (css == QStringLiteral("darkgrey"))
                return Color(RGBA(169, 169, 169, 1));
            if (css == QStringLiteral("darkkhaki"))
                return Color(RGBA(189, 183, 107, 1));
            if (css == QStringLiteral("darkmagenta"))
                return Color(RGBA(139, 0, 139, 1));
            if (css == QStringLiteral("darkolivegreen"))
                return Color(RGBA(85, 107, 47, 1));
            if (css == QStringLiteral("darkorange"))
                return Color(RGBA(255, 140, 0, 1));
            if (css == QStringLiteral("darkorchid"))
                return Color(RGBA(153, 50, 204, 1));
            if (css == QStringLiteral("darkred"))
                return Color(RGBA(139, 0, 0, 1));
            if (css == QStringLiteral("darksalmon"))
                return Color(RGBA(233, 150, 122, 1));
            if (css == QStringLiteral("darkseagreen"))
                return Color(RGBA(143, 188, 143, 1));
            if (css == QStringLiteral("darkslateblue"))
                return Color(RGBA(72, 61, 139, 1));
            if (css == QStringLiteral("darkslategray"))
                return Color(RGBA(47, 79, 79, 1));
            if (css == QStringLiteral("darkslategrey"))
                return Color(RGBA(47, 79, 79, 1));
            if (css == QStringLiteral("darkturquoise"))
                return Color(RGBA(0, 206, 209, 1));
            if (css == QStringLiteral("darkviolet"))
                return Color(RGBA(148, 0, 211, 1));
            if (css == QStringLiteral("deeppink"))
                return Color(RGBA(255, 20, 147, 1));
            if (css == QStringLiteral("deepskyblue"))
                return Color(RGBA(0, 191, 255, 1));
            if (css == QStringLiteral("dimgray"))
                return Color(RGBA(105, 105, 105, 1));
            if (css == QStringLiteral("dimgrey"))
                return Color(RGBA(105, 105, 105, 1));
            if (css == QStringLiteral("dodgerblue"))
                return Color(RGBA(30, 144, 255, 1));
            if (css == QStringLiteral("firebrick"))
                return Color(RGBA(178, 34, 34, 1));
            if (css == QStringLiteral("floralwhite"))
                return Color(RGBA(255, 250, 240, 1));
            if (css == QStringLiteral("forestgreen"))
                return Color(RGBA(34, 139, 34, 1));
            if (css == QStringLiteral("fuchsia"))
                return Color(RGBA(255, 0, 255, 1));
            if (css == QStringLiteral("gainsboro"))
                return Color(RGBA(220, 220, 220, 1));
            if (css == QStringLiteral("ghostwhite"))
                return Color(RGBA(248, 248, 255, 1));
            if (css == QStringLiteral("gold"))
                return Color(RGBA(255, 215, 0, 1));
            if (css == QStringLiteral("goldenrod"))
                return Color(RGBA(218, 165, 32, 1));
            if (css == QStringLiteral("gray"))
                return Color(RGBA(128, 128, 128, 1));
            if (css == QStringLiteral("green"))
                return Color(RGBA(0, 128, 0, 1));
            if (css == QStringLiteral("greenyellow"))
                return Color(RGBA(173, 255, 47, 1));
            if (css == QStringLiteral("grey"))
                return Color(RGBA(128, 128, 128, 1));
            if (css == QStringLiteral("honeydew"))
                return Color(RGBA(240, 255, 240, 1));
            if (css == QStringLiteral("hotpink"))
                return Color(RGBA(255, 105, 180, 1));
            if (css == QStringLiteral("indianred"))
                return Color(RGBA(205, 92, 92, 1));
            if (css == QStringLiteral("indigo"))
                return Color(RGBA(75, 0, 130, 1));
            if (css == QStringLiteral("ivory"))
                return Color(RGBA(255, 255, 240, 1));
            if (css == QStringLiteral("khaki"))
                return Color(RGBA(240, 230, 140, 1));
            if (css == QStringLiteral("lavender"))
                return Color(RGBA(230, 230, 250, 1));
            if (css == QStringLiteral("lavenderblush"))
                return Color(RGBA(255, 240, 245, 1));
            if (css == QStringLiteral("lawngreen"))
                return Color(RGBA(124, 252, 0, 1));
            if (css == QStringLiteral("lemonchiffon"))
                return Color(RGBA(255, 250, 205, 1));
            if (css == QStringLiteral("lightblue"))
                return Color(RGBA(173, 216, 230, 1));
            if (css == QStringLiteral("lightcoral"))
                return Color(RGBA(240, 128, 128, 1));
            if (css == QStringLiteral("lightcyan"))
                return Color(RGBA(224, 255, 255, 1));
            if (css == QStringLiteral("lightgoldenrodyellow"))
                return Color(RGBA(250, 250, 210, 1));
            if (css == QStringLiteral("lightgray"))
                return Color(RGBA(211, 211, 211, 1));
            if (css == QStringLiteral("lightgreen"))
                return Color(RGBA(144, 238, 144, 1));
            if (css == QStringLiteral("lightgrey"))
                return Color(RGBA(211, 211, 211, 1));
            if (css == QStringLiteral("lightpink"))
                return Color(RGBA(255, 182, 193, 1));
            if (css == QStringLiteral("lightsalmon"))
                return Color(RGBA(255, 160, 122, 1));
            if (css == QStringLiteral("lightseagreen"))
                return Color(RGBA(32, 178, 170, 1));
            if (css == QStringLiteral("lightskyblue"))
                return Color(RGBA(135, 206, 250, 1));
            if (css == QStringLiteral("lightslategray"))
                return Color(RGBA(119, 136, 153, 1));
            if (css == QStringLiteral("lightslategrey"))
                return Color(RGBA(119, 136, 153, 1));
            if (css == QStringLiteral("lightsteelblue"))
                return Color(RGBA(176, 196, 222, 1));
            if (css == QStringLiteral("lightyellow"))
                return Color(RGBA(255, 255, 224, 1));
            if (css == QStringLiteral("lime"))
                return Color(RGBA(0, 255, 0, 1));
            if (css == QStringLiteral("limegreen"))
                return Color(RGBA(50, 205, 50, 1));
            if (css == QStringLiteral("linen"))
                return Color(RGBA(250, 240, 230, 1));
            if (css == QStringLiteral("magenta"))
                return Color(RGBA(255, 0, 255, 1));
            if (css == QStringLiteral("maroon"))
                return Color(RGBA(128, 0, 0, 1));
            if (css == QStringLiteral("mediumaquamarine"))
                return Color(RGBA(102, 205, 170, 1));
            if (css == QStringLiteral("mediumblue"))
                return Color(RGBA(0, 0, 205, 1));
            if (css == QStringLiteral("mediumorchid"))
                return Color(RGBA(186, 85, 211, 1));
            if (css == QStringLiteral("mediumpurple"))
                return Color(RGBA(147, 112, 219, 1));
            if (css == QStringLiteral("mediumseagreen"))
                return Color(RGBA(60, 179, 113, 1));
            if (css == QStringLiteral("mediumslateblue"))
                return Color(RGBA(123, 104, 238, 1));
            if (css == QStringLiteral("mediumspringgreen"))
                return Color(RGBA(0, 250, 154, 1));
            if (css == QStringLiteral("mediumturquoise"))
                return Color(RGBA(72, 209, 204, 1));
            if (css == QStringLiteral("mediumvioletred"))
                return Color(RGBA(199, 21, 133, 1));
            if (css == QStringLiteral("midnightblue"))
                return Color(RGBA(25, 25, 112, 1));
            if (css == QStringLiteral("mintcream"))
                return Color(RGBA(245, 255, 250, 1));
            if (css == QStringLiteral("mistyrose"))
                return Color(RGBA(255, 228, 225, 1));
            if (css == QStringLiteral("moccasin"))
                return Color(RGBA(255, 228, 181, 1));
            if (css == QStringLiteral("navajowhite"))
                return Color(RGBA(255, 222, 173, 1));
            if (css == QStringLiteral("navy"))
                return Color(RGBA(0, 0, 128, 1));
            if (css == QStringLiteral("oldlace"))
                return Color(RGBA(253, 245, 230, 1));
            if (css == QStringLiteral("olive"))
                return Color(RGBA(128, 128, 0, 1));
            if (css == QStringLiteral("olivedrab"))
                return Color(RGBA(107, 142, 35, 1));
            if (css == QStringLiteral("orange"))
                return Color(RGBA(255, 165, 0, 1));
            if (css == QStringLiteral("orangered"))
                return Color(RGBA(255, 69, 0, 1));
            if (css == QStringLiteral("orchid"))
                return Color(RGBA(218, 112, 214, 1));
            if (css == QStringLiteral("palegoldenrod"))
                return Color(RGBA(238, 232, 170, 1));
            if (css == QStringLiteral("palegreen"))
                return Color(RGBA(152, 251, 152, 1));
            if (css == QStringLiteral("paleturquoise"))
                return Color(RGBA(175, 238, 238, 1));
            if (css == QStringLiteral("palevioletred"))
                return Color(RGBA(219, 112, 147, 1));
            if (css == QStringLiteral("papayawhip"))
                return Color(RGBA(255, 239, 213, 1));
            if (css == QStringLiteral("peachpuff"))
                return Color(RGBA(255, 218, 185, 1));
            if (css == QStringLiteral("peru"))
                return Color(RGBA(205, 133, 63, 1));
            if (css == QStringLiteral("pink"))
                return Color(RGBA(255, 192, 203, 1));
            if (css == QStringLiteral("plum"))
                return Color(RGBA(221, 160, 221, 1));
            if (css == QStringLiteral("powderblue"))
                return Color(RGBA(176, 224, 230, 1));
            if (css == QStringLiteral("purple"))
                return Color(RGBA(128, 0, 128, 1));
            if (css == QStringLiteral("rebeccapurple"))
                return Color(RGBA(102, 51, 153, 1));
            if (css == QStringLiteral("red"))
                return Color(RGBA(255, 0, 0, 1));
            if (css == QStringLiteral("rosybrown"))
                return Color(RGBA(188, 143, 143, 1));
            if (css == QStringLiteral("royalblue"))
                return Color(RGBA(65, 105, 225, 1));
            if (css == QStringLiteral("saddlebrown"))
                return Color(RGBA(139, 69, 19, 1));
            if (css == QStringLiteral("salmon"))
                return Color(RGBA(250, 128, 114, 1));
            if (css == QStringLiteral("sandybrown"))
                return Color(RGBA(244, 164, 96, 1));
            if (css == QStringLiteral("seagreen"))
                return Color(RGBA(46, 139, 87, 1));
            if (css == QStringLiteral("seashell"))
                return Color(RGBA(255, 245, 238, 1));
            if (css == QStringLiteral("sienna"))
                return Color(RGBA(160, 82, 45, 1));
            if (css == QStringLiteral("silver"))
                return Color(RGBA(192, 192, 192, 1));
            if (css == QStringLiteral("skyblue"))
                return Color(RGBA(135, 206, 235, 1));
            if (css == QStringLiteral("slateblue"))
                return Color(RGBA(106, 90, 205, 1));
            if (css == QStringLiteral("slategray"))
                return Color(RGBA(112, 128, 144, 1));
            if (css == QStringLiteral("slategrey"))
                return Color(RGBA(112, 128, 144, 1));
            if (css == QStringLiteral("snow"))
                return Color(RGBA(255, 250, 250, 1));
            if (css == QStringLiteral("springgreen"))
                return Color(RGBA(0, 255, 127, 1));
            if (css == QStringLiteral("steelblue"))
                return Color(RGBA(70, 130, 180, 1));
            if (css == QStringLiteral("tan"))
                return Color(RGBA(210, 180, 140, 1));
            if (css == QStringLiteral("teal"))
                return Color(RGBA(0, 128, 128, 1));
            if (css == QStringLiteral("thistle"))
                return Color(RGBA(216, 191, 216, 1));
            if (css == QStringLiteral("tomato"))
                return Color(RGBA(255, 99, 71, 1));
            if (css == QStringLiteral("turquoise"))
                return Color(RGBA(64, 224, 208, 1));
            if (css == QStringLiteral("violet"))
                return Color(RGBA(238, 130, 238, 1));
            if (css == QStringLiteral("wheat"))
                return Color(RGBA(245, 222, 179, 1));
            if (css == QStringLiteral("white"))
                return Color(RGBA(255, 255, 255, 1));
            if (css == QStringLiteral("whitesmoke"))
                return Color(RGBA(245, 245, 245, 1));
            if (css == QStringLiteral("yellow"))
                return Color(RGBA(255, 255, 0, 1));
            if (css == QStringLiteral("yellowgreen"))
                return Color(RGBA(154, 205, 50, 1));
            return std::nullopt;
        }

    public:
        // color.ts:826 `parseHex(hex: string): Color | null`
        // Converts a Hex color value to a Color: #RGB, #RGBA, #RRGGBB or #RRGGBBAA.
        static std::optional<Color> parseHex(const QString &hex)
        {
            const int length = static_cast<int>(hex.size());

            if (length == 0)
            {
                // Invalid color
                return std::nullopt;
            }

            if (static_cast<foundation::CharCode>(hex.at(0).unicode()) != foundation::CharCode::Hash)
            {
                // Does not begin with a #
                return std::nullopt;
            }

            if (length == 7)
            {
                // #RRGGBB format
                const int r = 16 * CSS::_parseHexDigit(hex.at(1)) + CSS::_parseHexDigit(hex.at(2));
                const int g = 16 * CSS::_parseHexDigit(hex.at(3)) + CSS::_parseHexDigit(hex.at(4));
                const int b = 16 * CSS::_parseHexDigit(hex.at(5)) + CSS::_parseHexDigit(hex.at(6));
                return Color(RGBA(r, g, b, 1));
            }

            if (length == 9)
            {
                // #RRGGBBAA format
                const int r = 16 * CSS::_parseHexDigit(hex.at(1)) + CSS::_parseHexDigit(hex.at(2));
                const int g = 16 * CSS::_parseHexDigit(hex.at(3)) + CSS::_parseHexDigit(hex.at(4));
                const int b = 16 * CSS::_parseHexDigit(hex.at(5)) + CSS::_parseHexDigit(hex.at(6));
                const int a = 16 * CSS::_parseHexDigit(hex.at(7)) + CSS::_parseHexDigit(hex.at(8));
                return Color(RGBA(r, g, b, a / 255.0));
            }

            if (length == 4)
            {
                // #RGB format
                const int r = CSS::_parseHexDigit(hex.at(1));
                const int g = CSS::_parseHexDigit(hex.at(2));
                const int b = CSS::_parseHexDigit(hex.at(3));
                return Color(RGBA(16 * r + r, 16 * g + g, 16 * b + b));
            }

            if (length == 5)
            {
                // #RGBA format
                const int r = CSS::_parseHexDigit(hex.at(1));
                const int g = CSS::_parseHexDigit(hex.at(2));
                const int b = CSS::_parseHexDigit(hex.at(3));
                const int a = CSS::_parseHexDigit(hex.at(4));
                return Color(RGBA(16 * r + r, 16 * g + g, 16 * b + b, (16 * a + a) / 255.0));
            }

            // Invalid color
            return std::nullopt;
        }

    private:
        // color.ts:899 `function _parseHexDigit(charCode: CharCode): number`
        static int _parseHexDigit(QChar charCode)
        {
            switch (static_cast<foundation::CharCode>(charCode.unicode()))
            {
                case foundation::CharCode::Digit0: return 0;
                case foundation::CharCode::Digit1: return 1;
                case foundation::CharCode::Digit2: return 2;
                case foundation::CharCode::Digit3: return 3;
                case foundation::CharCode::Digit4: return 4;
                case foundation::CharCode::Digit5: return 5;
                case foundation::CharCode::Digit6: return 6;
                case foundation::CharCode::Digit7: return 7;
                case foundation::CharCode::Digit8: return 8;
                case foundation::CharCode::Digit9: return 9;
                case foundation::CharCode::a:
                case foundation::CharCode::A: return 10;
                case foundation::CharCode::b:
                case foundation::CharCode::B: return 11;
                case foundation::CharCode::c:
                case foundation::CharCode::C: return 12;
                case foundation::CharCode::d:
                case foundation::CharCode::D: return 13;
                case foundation::CharCode::e:
                case foundation::CharCode::E: return 14;
                case foundation::CharCode::f:
                case foundation::CharCode::F: return 15;
                default: break;
            }
            return 0;
        }
    };
};

// color.ts:511 `toString(): string`
inline QString Color::toString() const
{
    if (!this->_toString)
    {
        this->_toString = Color::Format::CSS::format(*this);
    }
    return *this->_toString;
}

// color.ts:236 `static fromHex(hex: string): Color`
inline Color Color::fromHex(const QString &hex)
{
    const std::optional<Color> parsed = Color::Format::CSS::parseHex(hex);
    return parsed ? *parsed : Color::red;
}

// color.ts:497 `flatten(...backgrounds: Color[]): Color`
inline Color Color::flatten(const std::vector<Color> &backgrounds) const
{
    // 基准 `backgrounds.reduceRight((accumulator, color) => Color._flatten(color, accumulator))`
    Color background = Color::transparentColor;
    bool hasBackground = false;
    for (auto it = backgrounds.rbegin(); it != backgrounds.rend(); ++it)
    {
        background = hasBackground ? Color::_flatten(*it, background) : *it;
        hasBackground = true;
    }
    if (!hasBackground)
    {
        // 基准 `reduceRight` 空数组不调回调，返回 undefined；C++ 无 undefined，落透明色。
        background = Color::transparentColor;
    }
    return Color::_flatten(*this, background);
}

} // namespace nextpilot::plotscope::base

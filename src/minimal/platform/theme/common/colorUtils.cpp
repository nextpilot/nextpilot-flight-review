#include "platform/theme/common/colorUtils.h"

#include <QColor>

#include <algorithm>
#include <cmath>
#include <mutex>

namespace nextpilot::plotscope::theme {
namespace {

// 对位 colorUtils.ts:220 `resolveDefaultColor` 内 `defaults[theme.type]`：本仓 theme.type 只有
// DARK/LIGHT（ColorScheme），hcDark/hcLight 因无高对比表裁剪。
const std::optional<ColorValue> *defaultsFor(const ColorDefaults &d, ColorScheme type)
{
    return type == ColorScheme::DARK ? &d.dark : &d.light;
}

} // namespace

// ---- ColorRegistry（对位 colorUtils.ts:146）----

ColorIdentifier ColorRegistry::registerColor(const QString &id,
                                             const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults,
                                             const QString &description, bool needsTransparency)
{
    // 对位 :172-195：登记 ColorContribution。schema 相关字段（本仓无 JSON 设置编辑器消费者）已裁剪。
    ColorContribution contribution;
    contribution.id = id;
    contribution.description = description;
    contribution.defaults = defaults;
    contribution.needsTransparency = needsTransparency;
    m_colorsById.insert(id, contribution);
    return id;
}

void ColorRegistry::deregisterColor(const QString &id) { m_colorsById.remove(id); }

QList<ColorContribution> ColorRegistry::getColors() const { return m_colorsById.values(); }

std::optional<QColor> ColorRegistry::resolveDefaultColor(const ColorIdentifier &id,
                                                         const workbench::IColorTheme &theme) const
{
    // 对位 :220-227：查 contribution.defaults，按 theme.type 取分支，再 resolveColorValue。
    auto it = m_colorsById.constFind(id);
    if (it == m_colorsById.constEnd())
        return std::nullopt;
    const auto &defaults = it.value().defaults;
    if (std::holds_alternative<std::monostate>(defaults))
        return std::nullopt;
    if (std::holds_alternative<ColorDefaults>(defaults))
    {
        // 对位 :223 `isColorDefaults(defaults) ? defaults[theme.type] : defaults`。
        const auto *value = defaultsFor(std::get<ColorDefaults>(defaults), theme.type());
        if (value && value->has_value())
            return resolveColorValue(**value, theme);
        return std::nullopt;
    }
    // defaults 是单个 ColorValue（基准非 ColorDefaults 分支）。
    return resolveColorValue(std::get<ColorValue>(defaults), theme);
}

void ColorRegistry::updateDefaultColor(const QString &id,
                                       const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults)
{
    // 对位 :198-203：保留其余字段，仅替换 defaults。
    auto it = m_colorsById.find(id);
    if (it == m_colorsById.end())
        return;
    it.value().defaults = defaults;
}

ColorRegistry &getColorRegistry()
{
    // 对位 colorUtils.ts:252 模块级单例。
    static ColorRegistry registry;
    return registry;
}

ColorIdentifier registerColor(const QString &id,
                              const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults,
                              const QString &description, bool needsTransparency)
{
    return getColorRegistry().registerColor(id, defaults, description, needsTransparency);
}

// 对位 colorRegistry.ts:9-19 顶层 `export * from './colors/*.js'`：聚合加载所有色表模块。
// 五个注册函数定义在 colors/*.cpp（各自的 colors 子命名空间）。
namespace colors {
void registerBaseColors();
void registerEditorColors();
void registerMiscColors();
void registerChartsColors();
// workbench 色表（panel.border / tab.border 等）不在本聚合内：基准里它们由
// workbench/common/theme.ts 自己注册，platform 只提供 registerColor 机制。
// 由 WorkbenchThemeService 装配期调 theme::colors::registerWorkbenchColors()。
} // namespace colors

void ensureBuiltinColors()
{
    // 模块加载即注册 platform 色表；幂等，装配期/首次取色时调用一次。
    static std::once_flag flag;
    std::call_once(flag, [] {
        colors::registerBaseColors();
        colors::registerEditorColors();
        colors::registerMiscColors();
        colors::registerChartsColors();
    });
}

namespace {
// 无实例的固定 scheme 上下文（供 resolveDefaultColor 选 defaults[theme.type]）。
// 实现 themeService.ts:43 的 IColorTheme：label 取当前 scheme 名，token 面本仓未实现语义高亮，
// 如实返回空（不做假实现）。
class FixedSchemeTheme final : public workbench::IColorTheme
{
public:
    explicit FixedSchemeTheme(ColorScheme scheme) : m_scheme(scheme) {}
    ColorScheme type() const override { return m_scheme; }
    QString label() const override
    {
        return m_scheme == ColorScheme::DARK ? QStringLiteral("Dark") : QStringLiteral("Light");
    }
    std::optional<QColor> getColor(const QString &id, bool = true) const override
    {
        return getColorRegistry().resolveDefaultColor(id, *this);
    }
    bool defines(const QString &) const override { return false; }
    std::optional<workbench::ITokenStyle> getTokenStyleMetadata(const QString &, const QStringList &,
                                                                const QString &) const override
    {
        return std::nullopt; // 本仓无语义高亮（token 着色规则）来源，未实现。
    }

private:
    ColorScheme m_scheme;
};
} // namespace

std::optional<QColor> resolveDefaultColorForScheme(ColorScheme scheme, const ColorIdentifier &id)
{
    // 保证任何入口（含 headless 无主题服务实例）取色前 registry 已注册；幂等。
    ensureBuiltinColors();
    const FixedSchemeTheme ctx(scheme);
    return getColorRegistry().resolveDefaultColor(id, ctx);
}

// ---- resolveColorValue / executeTransform（对位 colorUtils.ts:266 / :366）----

std::optional<QColor> resolveColorValue(const ColorValue &value, const workbench::IColorTheme &theme)
{
    if (std::holds_alternative<QColor>(value))
        return std::get<QColor>(value);
    if (std::holds_alternative<QString>(value))
    {
        const QString &s = std::get<QString>(value);
        if (s.startsWith(QLatin1Char('#')))
            return QColor(s);
        return theme.getColor(s);
    }
    const auto &transform = std::get<std::shared_ptr<ColorTransform>>(value);
    if (!transform)
        return std::nullopt;
    return executeTransform(*transform, theme);
}

std::optional<QColor> executeTransform(const ColorTransform &t, const workbench::IColorTheme &theme)
{
    switch (t.type)
    {
        case ColorTransformType::Darken: {
            auto c = resolveColorValue(t.value, theme);
            return c ? std::optional<QColor>(colorDarken(*c, t.factor)) : std::nullopt;
        }
        case ColorTransformType::Lighten: {
            auto c = resolveColorValue(t.value, theme);
            return c ? std::optional<QColor>(colorLighten(*c, t.factor)) : std::nullopt;
        }
        case ColorTransformType::Transparent: {
            auto c = resolveColorValue(t.value, theme);
            return c ? std::optional<QColor>(colorTransparent(*c, t.factor)) : std::nullopt;
        }
        case ColorTransformType::Opacity: {
            auto c = resolveColorValue(t.value, theme);
            if (!c)
                return std::nullopt;
            QColor out = *c;
            out.setAlphaF(std::clamp(t.opacity, 0.0, 1.0));
            return out;
        }
        case ColorTransformType::Mix: {
            // 对位 :290-295：缺省透明色参与 mix。
            const QColor primary = resolveColorValue(t.value, theme).value_or(QColor(Qt::transparent));
            const QColor other = resolveColorValue(t.with, theme).value_or(QColor(Qt::transparent));
            return colorMix(primary, other, t.ratio);
        }
        case ColorTransformType::Opaque: {
            // 对位 :299-306：背景未定义则回退 value 原值。
            auto bg = resolveColorValue(t.background, theme);
            auto c = resolveColorValue(t.value, theme);
            if (!bg)
                return c;
            return c ? std::optional<QColor>(colorMakeOpaque(*c, *bg)) : std::nullopt;
        }
        case ColorTransformType::OneOf: {
            // 对位 :308-315：取第一个可解析者。
            for (const auto &candidate : t.values)
            {
                auto c = resolveColorValue(candidate, theme);
                if (c)
                    return c;
            }
            return std::nullopt;
        }
        case ColorTransformType::IfDefinedThenElse: {
            // 对位 :318：按 theme.defines 选分支。
            return resolveColorValue(theme.defines(t.colorId) ? t.thenValue : t.elseValue, theme);
        }
        case ColorTransformType::LessProminent: {
            // 对位 :320-340。
            auto from = resolveColorValue(t.value, theme);
            if (!from)
                return std::nullopt;
            auto bg = resolveColorValue(t.background, theme);
            if (!bg)
                return colorTransparent(*from, t.factor * t.transparency);
            QColor result =
                colorIsDarkerThan(*from, *bg) ? colorLighten(*from, t.factor) : colorDarken(*from, t.factor);
            return colorTransparent(result, t.transparency);
        }
    }
    return std::nullopt;
}

// ---- transform 函数族（对位 colorUtils.ts:328-357）----

std::shared_ptr<ColorTransform> darken(const ColorValue &value, double factor)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::Darken;
    t->value = value;
    t->factor = factor;
    return t;
}

std::shared_ptr<ColorTransform> lighten(const ColorValue &value, double factor)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::Lighten;
    t->value = value;
    t->factor = factor;
    return t;
}

std::shared_ptr<ColorTransform> transparent(const ColorValue &value, double factor)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::Transparent;
    t->value = value;
    t->factor = factor;
    return t;
}

std::shared_ptr<ColorTransform> withOpacity(const ColorValue &value, double opacity)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::Opacity;
    t->value = value;
    t->opacity = opacity;
    return t;
}

std::shared_ptr<ColorTransform> opaque(const ColorValue &value, const ColorValue &background)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::Opaque;
    t->value = value;
    t->background = background;
    return t;
}

std::shared_ptr<ColorTransform> oneOf(const std::vector<ColorValue> &values)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::OneOf;
    t->values = values;
    return t;
}

std::shared_ptr<ColorTransform> ifDefinedThenElse(const ColorIdentifier &ifArg, const ColorValue &thenArg,
                                                  const ColorValue &elseArg)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::IfDefinedThenElse;
    t->colorId = ifArg;
    t->thenValue = thenArg;
    t->elseValue = elseArg;
    return t;
}

std::shared_ptr<ColorTransform> lessProminent(const ColorValue &value, const ColorValue &background, double factor,
                                              double transparency)
{
    auto t = std::make_shared<ColorTransform>();
    t->type = ColorTransformType::LessProminent;
    t->value = value;
    t->background = background;
    t->factor = factor;
    t->transparency = transparency;
    return t;
}

// ---- Color 算法（对位 base/common/color.ts，以 QColor 承载）----

QColor colorDarken(const QColor &c, double factor)
{
    // 对位 color.ts:458 `new HSLA(h, s, l - l*factor, a)`。
    float h = 0.0F, s = 0.0F, l = 0.0F;
    c.getHslF(&h, &s, &l);
    const float nl = static_cast<float>(l - l * factor);
    return QColor::fromHslF(std::clamp(h, 0.0F, 1.0F), std::clamp(s, 0.0F, 1.0F), std::clamp(nl, 0.0F, 1.0F),
                            c.alphaF());
}

QColor colorLighten(const QColor &c, double factor)
{
    // 对位 color.ts:454 `new HSLA(h, s, l + l*factor, a)`。
    float h = 0.0F, s = 0.0F, l = 0.0F;
    c.getHslF(&h, &s, &l);
    const float nl = static_cast<float>(l + l * factor);
    return QColor::fromHslF(std::clamp(h, 0.0F, 1.0F), std::clamp(s, 0.0F, 1.0F), std::clamp(nl, 0.0F, 1.0F),
                            c.alphaF());
}

QColor colorTransparent(const QColor &c, double factor)
{
    // 对位 color.ts:461 `new RGBA(r, g, b, a*factor)`。
    QColor out = c;
    out.setAlphaF(std::clamp(c.alphaF() * factor, 0.0, 1.0));
    return out;
}

QColor colorMix(const QColor &primary, const QColor &other, double ratio)
{
    // 对位 color.ts:503-514：分量线性插值，ratio 截到 [0,1]。
    const double n = std::clamp(ratio, 0.0, 1.0);
    const auto lerp = [n](double a, double b) { return a + (b - a) * n; };
    return QColor::fromRgbF(std::clamp(lerp(primary.redF(), other.redF()), 0.0, 1.0),
                            std::clamp(lerp(primary.greenF(), other.greenF()), 0.0, 1.0),
                            std::clamp(lerp(primary.blueF(), other.blueF()), 0.0, 1.0),
                            std::clamp(lerp(primary.alphaF(), other.alphaF()), 0.0, 1.0));
}

QColor colorMakeOpaque(const QColor &c, const QColor &background)
{
    // 对位 color.ts:516-531：非透明色叠到不透明背景上，按 alpha 反解实色。
    if (colorIsOpaque(c) || !colorIsOpaque(background))
        return c;
    const double a = c.alphaF();
    const auto blend = [a](double bg, double fg) { return bg - a * (bg - fg); };
    return QColor::fromRgbF(std::clamp(blend(background.redF(), c.redF()), 0.0, 1.0),
                            std::clamp(blend(background.greenF(), c.greenF()), 0.0, 1.0),
                            std::clamp(blend(background.blueF(), c.blueF()), 0.0, 1.0), 1.0);
}

bool colorIsOpaque(const QColor &c) { return c.alphaF() >= 1.0 - 1e-9; }

bool colorIsDarkerThan(const QColor &a, const QColor &b)
{
    // 对位 color.ts:406-410 + :367-370：WCAG 相对亮度比较。
    const auto lum = [](const QColor &c) {
        const auto comp = [](double v) {
            v /= 255.0;
            return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * comp(c.red()) + 0.7152 * comp(c.green()) + 0.0722 * comp(c.blue());
    };
    return lum(a) < lum(b);
}

} // namespace nextpilot::plotscope::theme

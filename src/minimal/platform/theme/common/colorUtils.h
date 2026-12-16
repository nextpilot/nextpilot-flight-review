#pragma once

// 对位 VSCode `vs/platform/theme/common/colorUtils.ts`：色表注册机制。
//
// 基准色表不是静态查表，而是三层：
//   1) `registerColor(id, defaults, description)` 把 ColorContribution 注册进全局 ColorRegistry；
//   2) `IColorRegistry.resolveDefaultColor(id, theme)` 按 theme.type 取对应默认值；
//   3) `IColorTheme.getColor(id)`（WorkbenchThemeService 实现）先查主题覆盖、再回退默认值。
// 本仓用 QColor 承载基准的 `Color` 值类型（平台形式差异，QtGui 值类型、headless 可链），
// 其余类型/契约/方法名逐字符对位基准。
//
// 注：基准 `Color` 是 base/common/color.ts 的自研 RGBA/HSLA 类；本仓以 QColor 承载，
// 需要的变换暗色/提亮/透明/mix 在 colorUtils.cpp 内按基准算法实现。

#include "platform/theme/common/theme.h"

#include <QColor>
#include <QHash>
#include <QString>
#include <QVariantMap>

#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::theme {

// 对位 colorUtils.ts:19 `export type ColorIdentifier = string`。
using ColorIdentifier = QString;

// 对位 colorUtils.ts:143-144 两个 JSON schema 交叉类型（ColorRegistry 私有字段类型）。
// 基准为 IJSONSchema & {...} 的交叉类型；本仓无 base/common/jsonSchema.ts 对位文件，
// 以 QVariantMap 承载 schema 对象形状，保留基准具名 type。
using IJSONSchemaWithSnippets = QVariantMap;
using IJSONSchemaForColors = QVariantMap;

// 对位 colorUtils.ts:84 `ColorValue = Color | string | ColorIdentifier | ColorTransform`。
// 本仓：QColor=Color 字面量；QString=hex 串或 ColorIdentifier 引用；ColorTransform=派生色。
struct ColorTransform;
using ColorValue = std::variant<QColor, QString, std::shared_ptr<ColorTransform>>;

// 对位 colorUtils.ts:47 `const enum ColorTransformType`。
enum class ColorTransformType
{
    Darken,
    Lighten,
    Transparent,
    Opacity,
    Opaque,
    OneOf,
    LessProminent,
    IfDefinedThenElse,
    Mix,
};

// 对位 colorUtils.ts:59 `ColorTransform`（判别联合）。C++ 用带 type 标签的结构承载各分支字段。
struct ColorTransform
{
    ColorTransformType type = ColorTransformType::Darken;
    ColorValue value;               // Darken/Lighten/Transparent/Opacity/Opaque/LessProminent
    ColorValue background;          // Opaque/LessProminent
    ColorValue with;                // Mix
    std::vector<ColorValue> values; // OneOf
    QString colorId;                // IfDefinedThenElse.if
    ColorValue thenValue;           // IfDefinedThenElse.then
    ColorValue elseValue;           // IfDefinedThenElse.else
    double factor = 0.0;            // Darken/Lighten/Transparent/LessProminent
    double opacity = 0.0;           // Opacity
    double transparency = 0.0;      // LessProminent
    double ratio = 0.5;             // Mix
};

// 对位 colorUtils.ts:70 `interface ColorDefaults { light, dark, hcDark, hcLight }`。
// 本仓无高对比色表支撑，hcDark/hcLight 保留契约字段但可空（内容可裁剪，补值即空壳）。
struct ColorDefaults
{
    std::optional<ColorValue> light;
    std::optional<ColorValue> dark;
    std::optional<ColorValue> hcDark;
    std::optional<ColorValue> hcLight;
};

// 对位 colorUtils.ts:21 `interface ColorContribution`。
struct ColorContribution
{
    ColorIdentifier id;
    QString description;
    std::variant<std::monostate, ColorDefaults, ColorValue> defaults; // null | ColorDefaults | ColorValue
    bool needsTransparency = false;
    QString deprecationMessage;
};

// 对位 themeService.ts:40 `interface IColorTheme`：type/label/getColor/defines。
// 前方声明：具体实现在 workbench 层（WorkbenchThemeService）。
// 基准 colorUtils.ts 通过 IColorTheme.type 选默认值分支、getColor 解析 ColorValue（主题覆盖优先）。
class IColorTheme
{
public:
    virtual ~IColorTheme() = default;
    // 对位 IColorTheme.type（基准为 ColorScheme）。本仓无高对比色表，仅 LIGHT/DARK。
    virtual ColorScheme type() const = 0;
    virtual std::optional<QColor> getColor(const ColorIdentifier &id, bool useDefault = true) const = 0;
    virtual bool defines(const ColorIdentifier &id) const = 0;
};

// 对位 colorUtils.ts:93 `interface IColorRegistry`（本仓裁剪 schema 相关面：JSON schema 生成
// 属 VSCode 设置编辑器产物，本仓无消费者；保留注册/撤销/读回/解析/更新默认色契约）。
class IColorRegistry
{
public:
    virtual ~IColorRegistry() = default;
    virtual ColorIdentifier registerColor(const QString &id,
                                          const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults,
                                          const QString &description, bool needsTransparency = false) = 0;
    virtual void deregisterColor(const QString &id) = 0;
    virtual QList<ColorContribution> getColors() const = 0;
    virtual std::optional<QColor> resolveDefaultColor(const ColorIdentifier &id, const IColorTheme &theme) const = 0;
    virtual void updateDefaultColor(const QString &id,
                                    const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults) = 0;
};

// 对位 colorUtils.ts:146 `class ColorRegistry extends Disposable implements IColorRegistry`。
class ColorRegistry final : public IColorRegistry
{
public:
    ColorIdentifier registerColor(const QString &id,
                                  const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults,
                                  const QString &description, bool needsTransparency = false) override;
    void deregisterColor(const QString &id) override;
    QList<ColorContribution> getColors() const override;
    std::optional<QColor> resolveDefaultColor(const ColorIdentifier &id, const IColorTheme &theme) const override;
    void updateDefaultColor(const QString &id,
                            const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults) override;

private:
    QHash<QString, ColorContribution> m_colorsById;
};

// 对位 colorUtils.ts:252 `const colorRegistry = new ColorRegistry()` + :256/:260 导出函数。
ColorRegistry &getColorRegistry();
ColorIdentifier registerColor(const QString &id,
                              const std::variant<std::monostate, ColorDefaults, ColorValue> &defaults,
                              const QString &description, bool needsTransparency = false);

// 注册全部内置色表（对位 colorRegistry.ts 顶层 export * from './colors/*'）。幂等。
// 由主题服务装配期调用一次；不放在 getColorRegistry() 内以避免 call_once 内 registerColor 重入。
void ensureBuiltinColors();

// 对位 colorUtils.ts:266 `executeTransform` + :366 `resolveColorValue`。
std::optional<QColor> executeTransform(const ColorTransform &transform, const IColorTheme &theme);
std::optional<QColor> resolveColorValue(const ColorValue &value, const IColorTheme &theme);

// 按指定 ColorScheme 离线解析 registry 默认色（基准 resolveDefaultColor(id, theme) 的
// 无实例便捷形式，供无主题服务时的 headless fallback 取色）。defines 恒 false（无主题覆盖）。
std::optional<QColor> resolveDefaultColorForScheme(ColorScheme scheme, const ColorIdentifier &id);

// 对位 colorUtils.ts:328-357 transform 函数族。
std::shared_ptr<ColorTransform> darken(const ColorValue &value, double factor);
std::shared_ptr<ColorTransform> lighten(const ColorValue &value, double factor);
std::shared_ptr<ColorTransform> transparent(const ColorValue &value, double factor);
std::shared_ptr<ColorTransform> withOpacity(const ColorValue &value, double opacity);
std::shared_ptr<ColorTransform> opaque(const ColorValue &value, const ColorValue &background);
std::shared_ptr<ColorTransform> oneOf(const std::vector<ColorValue> &values);
std::shared_ptr<ColorTransform> ifDefinedThenElse(const ColorIdentifier &ifArg, const ColorValue &thenArg,
                                                  const ColorValue &elseArg);
std::shared_ptr<ColorTransform> lessProminent(const ColorValue &value, const ColorValue &background, double factor,
                                              double transparency);

// 对位 base/common/color.ts 的 Color 算法（以 QColor 承载）：按基准 HSL/RGBA 公式照抄。
QColor colorDarken(const QColor &c, double factor);
QColor colorLighten(const QColor &c, double factor);
QColor colorTransparent(const QColor &c, double factor);
QColor colorMix(const QColor &primary, const QColor &other, double ratio);
QColor colorMakeOpaque(const QColor &c, const QColor &background);
bool colorIsDarkerThan(const QColor &a, const QColor &b);
bool colorIsOpaque(const QColor &c);

} // namespace nextpilot::plotscope::theme

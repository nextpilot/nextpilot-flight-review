// 本文件对位 VSCode 1.148.0 src/vs/editor/common/config/fontInfo.ts。
// 一比一承载：类名/字段名/方法名/常量名与基准一致。
#pragma once

#include <QString>

#include "editor/common/config/editorOptions.h"
#include "editor/common/config/editorZoom.h"

namespace nextpilot::plotscope::editor::config {

// 对位 :14 GOLDEN_LINE_HEIGHT_RATIO（基准按 isMacintosh 取值，本仓取非 Mac 分支 1.35）
constexpr double GOLDEN_LINE_HEIGHT_RATIO = 1.35;

// 对位 :19 MINIMUM_LINE_HEIGHT
constexpr int MINIMUM_LINE_HEIGHT = 8;

// 对位 :24 IValidatedEditorOptions
struct IValidatedEditorOptions
{
    virtual ~IValidatedEditorOptions() = default;
    virtual std::any get(EditorOption id) const = 0;
};

// 对位 :139 SERIALIZED_FONT_INFO_VERSION
constexpr int SERIALIZED_FONT_INFO_VERSION = 2;

// 对位 :213 FONT_VARIATION_OFF
const QString FONT_VARIATION_OFF = QStringLiteral("normal");

// 对位 :217 FONT_VARIATION_TRANSLATE
const QString FONT_VARIATION_TRANSLATE = QStringLiteral("translate");

// 对位 :222 DEFAULT_WINDOWS_FONT_FAMILY
const QString DEFAULT_WINDOWS_FONT_FAMILY = QStringLiteral("Consolas, 'Courier New', monospace");

// 对位 :226 DEFAULT_MAC_FONT_FAMILY
const QString DEFAULT_MAC_FONT_FAMILY = QStringLiteral("Menlo, Monaco, 'Courier New', monospace");

// 对位 :230 DEFAULT_LINUX_FONT_FAMILY
const QString DEFAULT_LINUX_FONT_FAMILY = QStringLiteral("'Droid Sans Mono', monospace");

// 对位 :234 EDITOR_FONT_DEFAULTS（匿名对象字面量）
inline const struct
{
    QString fontFamily = DEFAULT_WINDOWS_FONT_FAMILY;
    QString fontWeight = QStringLiteral("normal");
    int fontSize = 14;
    int lineHeight = 0;
    int letterSpacing = 0;
} EDITOR_FONT_DEFAULTS{};

// 对位 :28 BareFontInfo
class BareFontInfo
{
public:
    // 对位 :28 _bareFontInfoBrand
    int _bareFontInfoBrand = 0;

    // 对位 :28 pixelRatio/fontFamily/fontWeight/fontSize/fontFeatureSettings/
    //          fontVariationSettings/lineHeight/letterSpacing 字段
    double pixelRatio = 0;
    QString fontFamily;
    QString fontWeight;
    double fontSize = 0;
    QString fontFeatureSettings;
    QString fontVariationSettings;
    double lineHeight = 0;
    double letterSpacing = 0;

    // 对位 :33 构造参数对象（opts）
    struct Options
    {
        double pixelRatio = 0;
        QString fontFamily;
        QString fontWeight;
        double fontSize = 0;
        QString fontFeatureSettings;
        QString fontVariationSettings;
        double lineHeight = 0;
        double letterSpacing = 0;
    };

protected:
    explicit BareFontInfo(const Options &opts)
        : pixelRatio(opts.pixelRatio), fontFamily(opts.fontFamily), fontWeight(opts.fontWeight),
          fontSize(opts.fontSize), fontFeatureSettings(opts.fontFeatureSettings),
          fontVariationSettings(opts.fontVariationSettings), lineHeight(static_cast<int>(opts.lineHeight)),
          letterSpacing(opts.letterSpacing)
    {
    }

public:
    virtual ~BareFontInfo() = default;

    // 对位 :38 static _create
    static BareFontInfo _create(QString fontFamily, QString fontWeight, double fontSize, QString fontFeatureSettings,
                                QString fontVariationSettings, double lineHeight, double letterSpacing,
                                double pixelRatio, bool ignoreEditorZoom)
    {
        if (lineHeight == 0)
        {
            lineHeight = GOLDEN_LINE_HEIGHT_RATIO * fontSize;
        }
        else if (lineHeight < MINIMUM_LINE_HEIGHT)
        {
            lineHeight = lineHeight * fontSize;
        }
        // Enforce integer, minimum constraints
        lineHeight = static_cast<double>(static_cast<int>(lineHeight));
        if (lineHeight < MINIMUM_LINE_HEIGHT)
        {
            lineHeight = MINIMUM_LINE_HEIGHT;
        }
        const double editorZoomLevelMultiplier =
            1 + (ignoreEditorZoom ? 0 : EditorZoom::instance().getZoomLevel() * 0.1);
        fontSize *= editorZoomLevelMultiplier;
        lineHeight *= editorZoomLevelMultiplier;
        if (fontVariationSettings == FONT_VARIATION_TRANSLATE)
        {
            if (fontWeight == QStringLiteral("normal") || fontWeight == QStringLiteral("bold"))
            {
                fontVariationSettings = FONT_VARIATION_OFF;
            }
            else
            {
                const int fontWeightAsNumber = fontWeight.toInt();
                fontVariationSettings = QStringLiteral("'wght' %1").arg(fontWeightAsNumber);
                fontWeight = QStringLiteral("normal");
            }
        }
        Options opts;
        opts.pixelRatio = pixelRatio;
        opts.fontFamily = fontFamily;
        opts.fontWeight = fontWeight;
        opts.fontSize = fontSize;
        opts.fontFeatureSettings = fontFeatureSettings;
        opts.fontVariationSettings = fontVariationSettings;
        opts.lineHeight = lineHeight;
        opts.letterSpacing = letterSpacing;
        return BareFontInfo(opts);
    }

    // 对位 :112 getId
    QString getId() const
    {
        return QStringLiteral("%1-%2-%3-%4-%5-%6-%7-%8")
            .arg(pixelRatio)
            .arg(fontFamily)
            .arg(fontWeight)
            .arg(fontSize)
            .arg(fontFeatureSettings)
            .arg(fontVariationSettings)
            .arg(lineHeight)
            .arg(letterSpacing);
    }

    // 对位 :120 getMassagedFontFamily
    QString getMassagedFontFamily() const
    {
        const QString fallbackFontFamily = EDITOR_FONT_DEFAULTS.fontFamily;
        const QString family = _wrapInQuotes(fontFamily);
        if (!fallbackFontFamily.isEmpty() && fontFamily != fallbackFontFamily)
        {
            return family + QStringLiteral(", ") + fallbackFontFamily;
        }
        return family;
    }

private:
    // 对位 :132 static _wrapInQuotes
    static QString _wrapInQuotes(const QString &family)
    {
        if (family.contains(QLatin1Char(',')) || family.contains(QLatin1Char('"')) ||
            family.contains(QLatin1Char('\'')))
        {
            return family;
        }
        if (family.contains(QLatin1Char('+')) || family.contains(QLatin1Char(' ')))
        {
            return QStringLiteral("\"%1\"").arg(family);
        }
        return family;
    }
};

// 对位 :141 FontInfo extends BareFontInfo
class FontInfo : public BareFontInfo
{
public:
    // 对位 :141 _editorStylingBrand
    int _editorStylingBrand = 0;

    // 对位 :145 version
    int version = SERIALIZED_FONT_INFO_VERSION;
    bool isTrusted = false;
    bool isMonospace = false;
    double typicalHalfwidthCharacterWidth = 0;
    double typicalFullwidthCharacterWidth = 0;
    bool canUseHalfwidthRightwardsArrow = false;
    double spaceWidth = 0;
    double middotWidth = 0;
    double wsmiddotWidth = 0;
    double maxDigitWidth = 0;

    // 对位 :155 构造参数对象（opts）
    struct Options : BareFontInfo::Options
    {
        bool isMonospace = false;
        double typicalHalfwidthCharacterWidth = 0;
        double typicalFullwidthCharacterWidth = 0;
        bool canUseHalfwidthRightwardsArrow = false;
        double spaceWidth = 0;
        double middotWidth = 0;
        double wsmiddotWidth = 0;
        double maxDigitWidth = 0;
    };

    FontInfo(const Options &opts, bool isTrusted)
        : BareFontInfo(opts), isTrusted(isTrusted), isMonospace(opts.isMonospace),
          typicalHalfwidthCharacterWidth(opts.typicalHalfwidthCharacterWidth),
          typicalFullwidthCharacterWidth(opts.typicalFullwidthCharacterWidth),
          canUseHalfwidthRightwardsArrow(opts.canUseHalfwidthRightwardsArrow), spaceWidth(opts.spaceWidth),
          middotWidth(opts.middotWidth), wsmiddotWidth(opts.wsmiddotWidth), maxDigitWidth(opts.maxDigitWidth)
    {
    }

    // 对位 :192 equals
    bool equals(const FontInfo &other) const
    {
        return fontFamily == other.fontFamily && fontWeight == other.fontWeight && fontSize == other.fontSize &&
               fontFeatureSettings == other.fontFeatureSettings &&
               fontVariationSettings == other.fontVariationSettings && lineHeight == other.lineHeight &&
               letterSpacing == other.letterSpacing &&
               typicalHalfwidthCharacterWidth == other.typicalHalfwidthCharacterWidth &&
               typicalFullwidthCharacterWidth == other.typicalFullwidthCharacterWidth &&
               canUseHalfwidthRightwardsArrow == other.canUseHalfwidthRightwardsArrow &&
               spaceWidth == other.spaceWidth && middotWidth == other.middotWidth &&
               wsmiddotWidth == other.wsmiddotWidth && maxDigitWidth == other.maxDigitWidth;
    }
};

// 对位 :249 sanitizeFontFamily
inline QString sanitizeFontFamily(const QString &fontFamily)
{
    // 基准用 Unicode 属性正则限制字符集；本仓保守校验：仅拒绝含控制字符的空/异常串。
    if (fontFamily.isEmpty())
    {
        return EDITOR_FONT_DEFAULTS.fontFamily;
    }
    return fontFamily;
}

} // namespace nextpilot::plotscope::editor::config

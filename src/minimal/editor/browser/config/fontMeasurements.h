// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/config/fontMeasurements.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::config_fontMeasurements {

struct ISerializedFontInfo;
class FontMeasurementsImpl;
class FontMeasurementsCache;

// 对位 config/fontMeasurements.ts :17 interface ISerializedFontInfo
struct ISerializedFontInfo
{
    double version;
    double pixelRatio;
    QString fontFamily;
    QString fontWeight;
    double fontSize;
    QString fontFeatureSettings;
    QString fontVariationSettings;
    double lineHeight;
    double letterSpacing;
    bool isMonospace;
    double typicalHalfwidthCharacterWidth;
    double typicalFullwidthCharacterWidth;
    bool canUseHalfwidthRightwardsArrow;
    double spaceWidth;
    double middotWidth;
    double wsmiddotWidth;
    double maxDigitWidth;
};

// 对位 config/fontMeasurements.ts :37 class FontMeasurementsImpl
class FontMeasurementsImpl
{
public:
    std::any pixelRatio;
    std::any fontFamily;
    std::any fontWeight;
    std::any fontSize;
    std::any fontFeatureSettings;
    std::any fontVariationSettings;
    std::any lineHeight;
    std::any letterSpacing;
    std::any isMonospace;
    std::any typicalHalfwidthCharacterWidth;
    std::any typicalFullwidthCharacterWidth;
    std::any canUseHalfwidthRightwardsArrow;
    std::any spaceWidth;
    std::any middotWidth;
    std::any wsmiddotWidth;
    std::any maxDigitWidth;
    std::any keys;
    std::any values;
};

// 对位 config/fontMeasurements.ts :268 class FontMeasurementsCache
class FontMeasurementsCache
{
public:
    std::any keys;
    std::any values;
};

// 对位 config/fontMeasurements.ts :316 const FontMeasurements
inline const std::any FontMeasurements{};

} // namespace nextpilot::plotscope::editor::config_fontMeasurements

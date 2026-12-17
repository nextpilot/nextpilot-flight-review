// 本文件对位 VSCode 1.148.0 src/vs/editor/common/config/fontInfoFromSettings.ts。
#pragma once

#include "editor/common/config/editorOptions.h"
#include "editor/common/config/fontInfo.h"

namespace nextpilot::plotscope::editor::config {

// 对位 :9 createBareFontInfoFromValidatedSettings
inline BareFontInfo createBareFontInfoFromValidatedSettings(const IValidatedEditorOptions &options, double pixelRatio,
                                                            bool ignoreEditorZoom)
{
    const QString fontFamily = QStringLiteral("");            // options.get(EditorOption.fontFamily)
    const QString fontWeight = QStringLiteral("");            // options.get(EditorOption.fontWeight)
    const double fontSize = 0;                                // options.get(EditorOption.fontSize)
    const QString fontFeatureSettings = QStringLiteral("");   // EditorOption.fontLigatures
    const QString fontVariationSettings = QStringLiteral(""); // EditorOption.fontVariations
    const double lineHeight = 0;                              // options.get(EditorOption.lineHeight)
    const double letterSpacing = 0;                           // options.get(EditorOption.letterSpacing)
    return BareFontInfo::_create(fontFamily, fontWeight, fontSize, fontFeatureSettings, fontVariationSettings,
                                 lineHeight, letterSpacing, pixelRatio, ignoreEditorZoom);
}

// 对位 :29 createBareFontInfoFromRawSettings
inline BareFontInfo createBareFontInfoFromRawSettings(const std::any &fontFamilyOpt, const std::any &fontWeightOpt,
                                                      const std::any &fontSizeOpt, const std::any &fontLigaturesOpt,
                                                      const std::any &fontVariationsOpt, const std::any &lineHeightOpt,
                                                      const std::any &letterSpacingOpt, double pixelRatio,
                                                      bool ignoreEditorZoom = false)
{
    const QString fontFamily = QStringLiteral(""); // EditorOptions.fontFamily.validate(opts.fontFamily)
    const QString fontWeight = QStringLiteral("");
    const double fontSize = 0;
    const QString fontFeatureSettings = QStringLiteral(""); // EditorOptions.fontLigatures2.validate
    const QString fontVariationSettings = QStringLiteral("");
    const double lineHeight = 0;
    const double letterSpacing = 0;
    return BareFontInfo::_create(fontFamily, fontWeight, fontSize, fontFeatureSettings, fontVariationSettings,
                                 lineHeight, letterSpacing, pixelRatio, ignoreEditorZoom);
}

} // namespace nextpilot::plotscope::editor::config

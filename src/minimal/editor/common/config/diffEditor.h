// 本文件对位 VSCode 1.148.0 src/vs/editor/common/config/diffEditor.ts。
#pragma once

#include <QString>

namespace nextpilot::plotscope::editor::config {

// 对位 :6 diffEditorDefaultOptions（satisfies ValidDiffEditorBaseOptions）
inline const struct
{
    bool enableSplitViewResizing = true;
    double splitViewDefaultRatio = 0.5;
    bool renderSideBySide = true;
    bool renderMarginRevertIcon = true;
    bool renderGutterMenu = true;
    int maxComputationTime = 5000;
    int maxFileSize = 50;
    bool ignoreTrimWhitespace = true;
    bool renderIndicators = true;
    bool originalEditable = false;
    bool diffCodeLens = false;
    bool renderOverviewRuler = true;
    QString diffWordWrap = QStringLiteral("inherit");
    QString diffAlgorithm = QStringLiteral("advanced");
    bool accessibilityVerbose = false;
    const struct
    {
        bool showMoves = false;
        bool showEmptyDecorations = true;
        bool useTrueInlineView = false;
    } experimental{};
    const struct
    {
        bool enabled = false;
        int contextLineCount = 3;
        int minimumLineCount = 3;
        int revealLineCount = 20;
    } hideUnchangedRegions{};
    bool isInEmbeddedEditor = false;
    bool onlyShowAccessibleDiffViewer = false;
    int renderSideBySideInlineBreakpoint = 900;
    bool useInlineViewWhenSpaceIsLimited = true;
    bool compactMode = false;
    bool hideOriginalLineNumbers = false;
} diffEditorDefaultOptions{};

} // namespace nextpilot::plotscope::editor::config

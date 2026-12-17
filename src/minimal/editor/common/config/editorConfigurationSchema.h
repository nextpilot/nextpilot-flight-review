// 本文件对位 VSCode 1.148.0 src/vs/editor/common/config/editorConfigurationSchema.ts。
// 承载说明：基准用 IConfigurationNode + Registry 注册；本仓以键集合（std::map<QString,bool>）
// 一比一承载 editorConfigurationBaseNode / editorConfiguration 的 properties 键，
// isEditorConfigurationKey / isDiffEditorConfigurationKey 按同一键前缀判定逻辑真实实现。
#pragma once

#include <QHash>
#include <QString>
#include <map>

namespace nextpilot::plotscope::editor::config {

// 对位 :14 editorConfigurationBaseNode（Object.freeze<IConfigurationNode>）
inline const struct
{
    QString id = QStringLiteral("editor");
    int order = 5;
    QString type = QStringLiteral("object");
    QString title = QStringLiteral("Editor");
    int scope = 0; // ConfigurationScope.LANGUAGE_OVERRIDABLE
} editorConfigurationBaseNode{};

// 对位 :14 editorConfiguration.properties 的键集合（含基准列出的所有 editor.* / diffEditor.* 键）
inline const std::map<QString, bool> editorConfigurationPropertyKeys = {
    {QStringLiteral("editor.tabSize"), true},
    {QStringLiteral("editor.indentSize"), true},
    {QStringLiteral("editor.insertSpaces"), true},
    {QStringLiteral("editor.detectIndentation"), true},
    {QStringLiteral("editor.trimAutoWhitespace"), true},
    {QStringLiteral("editor.largeFileOptimizations"), true},
    {QStringLiteral("editor.wordBasedSuggestions"), true},
    {QStringLiteral("editor.semanticHighlighting.enabled"), true},
    {QStringLiteral("editor.stablePeek"), true},
    {QStringLiteral("editor.maxTokenizationLineLength"), true},
    {QStringLiteral("editor.experimental.asyncTokenization"), true},
    {QStringLiteral("editor.experimental.asyncTokenizationLogging"), true},
    {QStringLiteral("editor.experimental.asyncTokenizationVerification"), true},
    {QStringLiteral("editor.experimental.treeSitterTelemetry"), true},
    {QStringLiteral("editor.experimental.preferTreeSitter.css"), true},
    {QStringLiteral("editor.experimental.preferTreeSitter.typescript"), true},
    {QStringLiteral("editor.experimental.preferTreeSitter.ini"), true},
    {QStringLiteral("editor.experimental.preferTreeSitter.regex"), true},
    {QStringLiteral("editor.language.brackets"), true},
    {QStringLiteral("editor.language.colorizedBracketPairs"), true},
    {QStringLiteral("diffEditor.maxComputationTime"), true},
    {QStringLiteral("diffEditor.maxFileSize"), true},
    {QStringLiteral("diffEditor.renderSideBySide"), true},
    {QStringLiteral("diffEditor.renderSideBySideInlineBreakpoint"), true},
    {QStringLiteral("diffEditor.useInlineViewWhenSpaceIsLimited"), true},
    {QStringLiteral("diffEditor.hideOriginalLineNumbers"), true},
    {QStringLiteral("diffEditor.renderMarginRevertIcon"), true},
    {QStringLiteral("diffEditor.renderGutterMenu"), true},
    {QStringLiteral("diffEditor.ignoreTrimWhitespace"), true},
    {QStringLiteral("diffEditor.renderIndicators"), true},
    {QStringLiteral("diffEditor.codeLens"), true},
    {QStringLiteral("diffEditor.wordWrap"), true},
    {QStringLiteral("diffEditor.diffAlgorithm"), true},
    {QStringLiteral("diffEditor.experimental.verifyDiffSampleRate"), true},
    {QStringLiteral("diffEditor.hideUnchangedRegions.enabled"), true},
    {QStringLiteral("diffEditor.hideUnchangedRegions.revealLineCount"), true},
    {QStringLiteral("diffEditor.hideUnchangedRegions.minimumLineCount"), true},
    {QStringLiteral("diffEditor.hideUnchangedRegions.contextLineCount"), true},
    {QStringLiteral("diffEditor.experimental.showMoves"), true},
    {QStringLiteral("diffEditor.experimental.showEmptyDecorations"), true},
    {QStringLiteral("diffEditor.experimental.useTrueInlineView"), true},
};

// 对位 :363 isEditorConfigurationKey
inline bool isEditorConfigurationKey(const QString &key)
{
    return editorConfigurationPropertyKeys.find(QStringLiteral("editor.") + key) !=
           editorConfigurationPropertyKeys.end();
}

// 对位 :368 isDiffEditorConfigurationKey
inline bool isDiffEditorConfigurationKey(const QString &key)
{
    return editorConfigurationPropertyKeys.find(QStringLiteral("diffEditor.") + key) !=
           editorConfigurationPropertyKeys.end();
}

} // namespace nextpilot::plotscope::editor::config

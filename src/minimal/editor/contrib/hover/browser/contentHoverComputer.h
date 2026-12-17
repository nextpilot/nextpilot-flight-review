#pragma once

// contentHoverComputer.h —— 对位 VSCode `editor/contrib/hover/browser/`
// contentHoverComputer.ts + hoverOperation.ts + contentHoverController.ts（1.148.0）。
//
// 基准出处：contentHoverComputer.ts :30 ContentHoverComputer（:60 computeAsync ——
// registry 逐 participant/provider 收集 hover + :100 _computeAtPosition）、
// hoverOperation.ts :30 HoverOperation（FirstSuccess/Continue 模式面——载体：同步承载）、
// contentHoverController.ts :90 ContentHoverController（ID
// 'editor.contrib.contentHoverController'，:150 showContentHover、:220 hideContentHover、
// isHoverVisible 记账、scrollUp/Down/Left/Right/pageUp/pageDown/goToTop/goToBottom/
// focus 与 :370 increase/decreaseHoverVerbosityLevel 面）。
//
// 载体差异（登记）：
//   1. ContentHoverWidget（contentHoverWidget.ts 悬浮卡片）/resizableContentWidget/
//      contentHoverRendered/statusBar/copyButton 呈现面不承载——计算 + 记账 + 命令面承载
//      （呈现面 workbench 装配，登记 gap）。
//   2. HoverOperation 的异步节流（startWithTimeout/Delayed 模式 :50-90）不承载——同步
//      compute 承载（同 linkedEditing 差异 2 触发面收敛）。
//   3. glyph hover（glyphHoverComputer/Widget）→ contentHoverWidget.h 同构覆层承载
//      （dwellStart 信号 x < 正文左缘判定 margin，对位基准
//      hoverContribution.ts :22 的
//      GlyphHoverController 注册分支）。
//   4. markdownHoverParticipant/markerHoverParticipant 两 participant：本仓以
//      HoverProvider 契约统一承载（participant 机制 = provider registry 同构，载体差异）。

#include <QString>
#include <QVariant>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/hover/browser/contentHoverWidget.h"
#include "editor/common/editorCommon.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 contentHoverComputer.ts :20 HoverResult（hover + provider 对）。
struct ContentHoverResult
{
    QStringList contents; // 载体差异：MarkdownString[] → 文本串列表
    core::IRange range;
    bool hasRange = false;
};

// 对位 contentHoverComputer.ts :14 ContentHoverComputerOptions（computeAsync 入参包）。
// 载体差异：anchor: HoverAnchor → Range（本仓锚点即 hover 区间）、source: HoverStartSource →
// int（枚举状态值）、insistOnKeepingHoverVisible 逐字段照基准。
struct ContentHoverComputerOptions
{
    bool shouldFocus = false;                 // 对位 shouldFocus
    core::IRange anchor;                      // 对位 anchor（HoverAnchor → core::IRange）
    int source = 0;                           // 对位 source（HoverStartSource → int）
    bool insistOnKeepingHoverVisible = false; // 对位 insistOnKeepingHoverVisible
};

// 对位 :30 ContentHoverComputer。
class ContentHoverComputer
{
public:
    explicit ContentHoverComputer(scintillaeditor::ScintillaEditorWidget *editor) : m_editor(editor) {}

    // 对位 :60 computeAsync(range, token)：registry 序逐 provider 收集，首个非空返回
    // （基准 participant 收集语义同构——载体差异 4）。
    bool compute(const core::IRange &range, ContentHoverResult &out);

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
};

// 对位 contentHoverController.ts :90 ContentHoverController。
// QObject 挂载：widget 呈现 + dwell 挂点（载体差异 1 清理后 widget 面存在）。
class ContentHoverController final : public QObject, public IEditorContribution
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.contrib.contentHoverController"; // 对位 :91

    explicit ContentHoverController(scintillaeditor::ScintillaEditorWidget *editor);

    void dispose() override;
    static ContentHoverController *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :150 showContentHover(range, mode, source, focus)：立即计算 + 记账。
    bool showContentHover(const core::IRange &range);
    // 对位 :220 hideContentHover。
    void hideContentHover();
    // 对位 isHoverVisible 记账面（载体差异 1：无 widget，记账 = 计算结果缓存）。
    bool isHoverVisible() const { return m_visible; }
    // 对位 :370 increase/decreaseHoverVerbosityLevel（多 provider 时的冗长度游标；
    // 载体差异 1：无 widget，游标记账承载）。
    bool increaseVerbosity();
    bool decreaseVerbosity();
    // 呈现面数据源（载体差异 1）。
    const ContentHoverResult &lastResult() const { return m_lastResult; }
    int verbosityLevel() const { return m_verbosity; }

private:
    ContentHoverWidget *m_widget = nullptr; // 呈现面（载体差异 1 清理补录）
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    bool m_visible = false;
    int m_verbosity = 0;
    ContentHoverResult m_lastResult;
};

} // namespace nextpilot::plotscope::editor

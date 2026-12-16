#pragma once

// contentHoverWidget.h —— 对位 VSCode `editor/contrib/hover/browser/`
// contentHoverWidget.ts + glyphHoverWidget.ts（1.148.0）。
//
// 基准出处：contentHoverWidget.ts ContentHoverWidget（IContentWidget，'editor.widget.hover'
// —— hover 内容浮动呈现 + visible class 切换 + position 定位）、glyphHoverWidget.ts
// GlyphHoverWidget（margin hover 呈现，hoverContribution.ts :22 装配）。
//
// 载体差异（登记）：
//   1. IContentWidget 浮动布局 → editor 子 QWidget 覆层承载（SCI_POINTX/Y 定位，
//      同 renameWidget/parameterHintsWidget 载体差异 1）。
//   2. markdown 渲染 + 操作条（hover toolbar / statusbar 按钮，基准 :60-160）→ 纯文本
//      RichText 承载（markdown 随 workbench 拉起，同 parameterHintsWidget 差异 3）。
//   3. glyph/margin hover：dwell（SCN_DWELLSTART）在行号槽/边槽的挂点以编辑器信号
//      dwellStart 承载（x → margin 判定）。

#include <QObject>
#include <QPointer>

class QLabel;

namespace nextpilot::plotscope
{
namespace scintillaeditor
{
class ScintillaEditorWidget;
} // namespace scintillaeditor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::editor {

// 对位 contentHoverWidget.ts ContentHoverWidget + glyphHoverWidget.ts
// GlyphHoverWidget（同构覆层，glyph 面以 margin 判定区分，登记差异 3）。
class ContentHoverWidget : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.widget.hover"; // 对位基准 hover widget id

    explicit ContentHoverWidget(scintillaeditor::ScintillaEditorWidget *editor,
                                QObject *parent = nullptr);
    ~ContentHoverWidget() override;

    // 对位 contentHoverWidget show(range, contents)：光标/锚点正下方呈现。
    void showAt(const QStringList &contents, int line1, int column1);
    // 对位 glyph hover showAt：margin 呈现（x,y 视口坐标直挂，载体差异 3）。
    void showAtGlyph(const QStringList &contents, int x, int y);

    void hide();
    bool isVisible() const;

private:
    QPointer<scintillaeditor::ScintillaEditorWidget> m_editor;
    QLabel *m_label = nullptr;
};

} // namespace nextpilot::plotscope::editor

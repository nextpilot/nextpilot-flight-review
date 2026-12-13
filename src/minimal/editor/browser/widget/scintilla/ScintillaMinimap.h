#pragma once

#include <QTimer>
#include <QWidget>

class QEnterEvent;
class QMouseEvent;
class QPaintEvent;

namespace nextpilot::plotscope::scintillaeditor {

class ScintillaEditorWidget;

// 编辑器右侧 minimap —— 对位 VSCode 的 editor/minimap（minimap.ts）：
// 把整篇文档缩略成彩色小方块（每字符一个像素条，颜色取 lexer 的 style 前景色，
// 因此自动跟随主题），并画一个半透明视口框标出当前可见区。点击/拖动按 y 定位到
// 对应文档行（对位 VSCode minimap 的 gotoLine，落点行落在视口中央）。
//
// 不自造编辑器能力：文本、样式、滚动位置、行数全部经 ScintillaEditBase::send()
// 从宿主编辑器读回；本类只负责绘制与输入命中，不持有文档副本。
//
// 性能：数据变化走 QTimer 节流（避免逐键全量重绘）；style 颜色缓存只在主题切换
// 时重建（避免每帧 512 次同步 send）。
class ScintillaMinimap final : public QWidget
{
    Q_OBJECT
public:
    explicit ScintillaMinimap(ScintillaEditorWidget *editor, QWidget *parent = nullptr);

    QSize sizeHint() const override;

    // 对齐 VSCode editor.minimap.renderCharacters：关时每行画一条纯色块（更快）。
    void setRenderCharacters(bool on);
    // VSCode editor.minimap.showSlider：true='mouseover'（默认，悬停才高亮视口框），
    // false='always'（始终高亮）。
    void setShowSliderMouseOver(bool mouseOver);
    // VSCode editor.minimap.maxColumn（默认 120）：每行最多渲染的列数。
    void setMaxColumn(int maxColumn);

    // 对位基准 editor.minimap.size（editorOptions.ts:2904）：三档缩放策略。
    enum class Size
    {
        Proportional, // 行高固定，与文档等高、超出可滚动，自第 1 行绘制（默认）
        Fill,         // 每行缩放到填满 minimap 高度；内容少时可放大，上限 2 倍基础行高
        Fit           // 缩放到放得下，但不放大；放不下才退化为 fill 的压缩
    };
    void setSize(Size size);

    // 数据/滚动变化：节流后重绘（对位基准 Minimap 的 scheduleRefresh）。
    void scheduleRefresh();
    // 主题切换：style 颜色缓存失效，下次绘制前重建。
    void invalidateStyleColors();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    // 文档行 → widget 内 y 的映射；返回千分比缩放比。
    int layoutMetrics(int *docHeight, int *viewportHeight, int *firstVisible) const;
    // 每行在 widget 坐标下的像素高（压缩态会是 1）。
    int lineHeightPx() const;
    void scrollToY(int y);
    void refreshStyleColors();

    ScintillaEditorWidget *m_editor = nullptr;
    bool m_renderCharacters = true;
    bool m_sliderMouseOver = true;
    bool m_hovered = false;
    bool m_styleColorsDirty = true;
    int m_maxColumn = 120;
    Size m_size = Size::Proportional;
    // proportional 档的绘制起点行（minimap 以视口为中心，随滚动跟随）。
    mutable int m_offsetLines = 0;
    QTimer m_refreshTimer;
    // style 编号（0..255）→ Scintilla style 前景/背景色，随主题 applyTheme 刷新。
    unsigned int m_foreColors[256] = {};
    unsigned int m_backColors[256] = {};
    // STYLE_DEFAULT 背景色（= editor.background）：minimap 底色与 slider 蒙层基色。
    unsigned int m_background = 0;
};

} // namespace nextpilot::plotscope::scintillaeditor

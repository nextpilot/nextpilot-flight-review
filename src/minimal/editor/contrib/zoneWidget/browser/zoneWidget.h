#ifndef NEXTPLOT_MINIMAL_EDITOR_CONTRIB_ZONEWIDGET_BROWSER_ZONEWIDGET_H
#define NEXTPLOT_MINIMAL_EDITOR_CONTRIB_ZONEWIDGET_BROWSER_ZONEWIDGET_H

/*---------------------------------------------------------------------------------------------
 * 对位 VSCode 1.148.0 src/vs/editor/contrib/zoneWidget/browser/zoneWidget.ts（584 行）。
 *
 * 载体差异登记（DOM/Scintilla 承载，逐条）：
 * 1. 基准 view zone（IViewZoneChangeAccessor 把 DOM 插进正文并推挤行）→ Scintilla 无 view zone，
 *    用 SCI_ANNOTATIONSETTEXT（空串）+ SCI_ANNOTATIONSETLINES（N 行让位）承载"正文推挤"，
 *    widget 本体（QWidget 子控件）锚定在让位区顶端，随 updateUi/verticalScrolled 信号重定位。
 *    与 codelensController 同行冲突（annotation per-line 单值），锚定行互斥，登记。
 * 2. 基准 OverlayWidgetDelegate（IOverlayWidget 生命周期）→ QWidget 直接子控件承载，不建类。
 * 3. 基准 Arrow 用 decorations collection + 动态 CSS 规则画三角 → paintEvent 自绘三角 QWidget
 *    （color/height/show/hide 方法面逐字对位）。
 * 4. 基准 Sash（base/browser/ui/sash，onDidStart/End/Change 信号）→ 底部 4px 拖动条 QWidget
 *    直接回调；_initSash/_getResizeBounds/_relayout/_updateSashEnablement/_usesResizeHeight、
 *    getHorizontalSashLeft/Top/Width 方法面保留。
 * 5. 基准 _positionMarkerId 用 decorations collection 回读 position → 直接存 Range（m_positionRange）。
 * 6. 基准构造收 ICodeEditor → 收 ScintillaEditorWidget*（FindWidget 先例同款；本仓 ICodeEditor 是
 *    workbench 契约，无 view zone/几何能力）。
 * 7. 基准 EditorLayoutInfo（width/minimap/scrollbar/lineHeight）→ 视口尺寸 + SCI_GETTEXTWIDTH
 *    承载；minimap 让位/左侧偏移的 _getLeft 恒 0（本仓 minimap 为独立子控件，登记）。
 * 8. revealRange 的 revealLineNearTop 精确视口算法 → SCI_ENSUREVISIBLEENFORCEPOLICY +
 *    首行视口对齐近似，登记。
 * 9. 基准 showInHiddenAreas / IViewZone.ordinal → Scintilla 折叠隐藏行 annotation 不渲染，
 *    widget 同步隐藏（不承载 showInHiddenAreas）；ordinal 保留字段（多 zone 排序时用）。
 * 10. 基准 domNode/container 双层 DOM（.zone-widget / .zone-widget-container）→ QWidget 层级
 *     this(m_container 内嵌 QFrame) 承载，className 对位 objectName/property。
 */

#include <QPair>
#include <QPoint>
#include <QVariant>
#include <QWidget>

#include <optional>
#include <variant>

#include "Scintilla.h"
#include "ScintillaEditBase.h"
#include "editor/browser/editorBrowser.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"

class QFrame;

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 对位 zoneWidget.ts :92 OverlayWidgetDelegate implements IOverlayWidget：
// 把 domNode（本仓 QWidget→QVariant 承载）挂到编辑器 overlay 层，position 恒 null。
class OverlayWidgetDelegate : public IOverlayWidget
{
public:
    OverlayWidgetDelegate(const QString &id, const QVariant &domNode) : m_id(id), m_domNode(domNode) {}

    QString getId() const override { return m_id; }
    QVariant getDomNode() const override { return m_domNode; }
    std::optional<IOverlayWidgetPosition> getPosition() const override { return std::nullopt; }

private:
    QString m_id;       // 对位 _id
    QVariant m_domNode; // 对位 _domNode（HTMLElement → QVariant/QWidget 承载）
};

// 对位 :21 `export interface IOptions`。
struct IOptions
{
    std::optional<bool> showFrame;         // :22
    std::optional<bool> showArrow;         // :23
    std::optional<int> frameWidth;         // :24
    QString className;                     // :25
    bool isAccessible = false;             // :26
    bool isResizeable = false;             // :27
    std::optional<QColor> frameColor;      // :28（Color | string → QColor）
    std::optional<QColor> arrowColor;      // :29
    bool keepEditorSelection = false;      // :30
    std::optional<int> ordinal;            // :31
    std::optional<bool> showInHiddenAreas; // :32（不承载，见头注 9）
};

// 对位 :35 `export interface IStyles`。虚析构使类型多态（TS 结构化子类型下派生样式
// IPeekViewStyles 可直接传入；C++ dynamic_cast 回读需要，见 peekView.h 头注 5）。
struct IStyles
{
    virtual ~IStyles() = default;
    std::optional<QColor> frameColor; // :36（Color | string | null → optional<QColor>）
    std::optional<QColor> arrowColor; // :37
};

// 对位 :40 `const defaultColor = new Color(new RGBA(0, 122, 204));`
inline QColor zoneWidgetDefaultColor() { return QColor(0, 122, 204); }

// 对位 :42 `const defaultOptions: IOptions`。
inline IOptions defaultZoneWidgetOptions()
{
    IOptions o;
    o.showArrow = true;
    o.showFrame = true;
    o.className = QStringLiteral("");
    o.frameColor = zoneWidgetDefaultColor();
    o.arrowColor = zoneWidgetDefaultColor();
    o.keepEditorSelection = false;
    return o;
}

// 对位 :52 `const WIDGET_ID = 'vs.editor.contrib.zoneWidget';`
inline const char *zoneWidgetId() { return "vs.editor.contrib.zoneWidget"; }

// 对位 :55 `class ViewZoneDelegate implements IViewZone`：让位区参数包（字段逐字对位）。
// 载体差异：不实现 IViewZone 接口——由 ZoneWidget 内 SCI_ANNOTATION 让位消费（头注 1）。
class ViewZoneDelegate
{
public:
    QString domNode;                 // :57 DOM 结构 → 空串（annotation 内容），保留字段名
    QString id = QStringLiteral(""); // :58 基准注释"A valid zone id should be greater than 0"
    int afterLineNumber = 0;
    int afterColumn = 0;
    int heightInLines = 0;
    bool showInHiddenAreas = false;
    std::optional<int> ordinal;

    ViewZoneDelegate(int afterLineNumber, int afterColumn, int heightInLines, bool showInHiddenAreas,
                     std::optional<int> ordinal)
        : afterLineNumber(afterLineNumber), afterColumn(afterColumn), heightInLines(heightInLines),
          showInHiddenAreas(showInHiddenAreas), ordinal(std::move(ordinal))
    {
    }
};

// 对位 :128 `class Arrow`：锚点位置的三角箭头。基准用 decorations + CSS border 三角，
// C++ 自绘（头注 3）。
class Arrow final : public QWidget
{
    Q_OBJECT
public:
    explicit Arrow(scintillaeditor::ScintillaEditorWidget *editor, QWidget *parent);

    void dispose();                         // 对位 :144 dispose（hide）
    void setColor(const QColor &value);     // 对位 :148 `set color`
    void setHeight(int value);              // 对位 :156 `set height`
    void show(const core::Position &where); // 对位 :173 show(where: IPosition)
    void hide();                            // 对位 :188 hide（QWidget::hide 非 virtual，遮蔽而非 override）

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    scintillaeditor::ScintillaEditorWidget *_editor;
    QColor _color;
    int _height = -1;
};

// 对位 :197 `export abstract class ZoneWidget implements IHorizontalSashLayoutProvider`。
class ZoneWidget : public QWidget
{
    Q_OBJECT
public:
    // 对位 :218 constructor(editor: ICodeEditor, options: IOptions = {})（头注 6）。
    ZoneWidget(scintillaeditor::ScintillaEditorWidget *editor, const IOptions &options = IOptions());
    ~ZoneWidget() override;

    // dispose/style/applyStyles 声明为 virtual（TS 方法默认虚；peekView.ts 的 PeekViewWidget
    // 对三者均有 override，C++ 需显式虚才能多态——语义与基准一致，非行为变更）。
    virtual void dispose();                    // 对位 :233 dispose
    void create();                             // 对位 :255 create
    virtual void style(const IStyles &styles); // 对位 :276 style
    // 对位 :328 `get position(): Position | undefined` → optional<Position>。
    std::optional<core::Position> position() const;
    bool hasFocus() const;                                                                     // 对位 :338
    void show(const std::variant<core::Range, core::Position> &rangeOrPos, int heightInLines); // 对位 :343 show
    void updatePositionAndHeight(const std::variant<core::Range, core::Position> &rangeOrPos,
                                 std::optional<int> heightInLines = std::nullopt); // 对位 :352
    void hide(); // 对位 :368 hide（遮蔽 QWidget::hide：非虚遮蔽合法，基类调用走 QWidget::hide 显式作用域）
    void revealRange(const core::Range &range, bool isLastLine); // 对位 :554 protected revealRange

    // 对位 :594 protected get _usesResizeHeight → C++ 成员函数。
    bool usesResizeHeight() const { return _isSashResizeHeight; }
    // 对位 :601 _getResizeBounds。
    QPair<int, int> resizeBounds() const { return {5, 35}; }
    // 对位 :606 getHorizontalSashLeft / :609 getHorizontalSashTop / :612 getHorizontalSashWidth。
    int horizontalSashLeft() const;
    int horizontalSashTop() const;
    int horizontalSashWidth() const;

protected:
    void paintEvent(QPaintEvent *event) override; // 定位层无绘制（基准 .zone-widget 层）；边框在 container QFrame
    bool eventFilter(QObject *watched, QEvent *event) override; // 对位 :651-684 Sash onDidStart/End/Change（头注 4）

    // 对位 :283 _getWidth(info: EditorLayoutInfo) / :290 _getLeft(info) → 无参（视口直读，头注 7）。
    int getWidth() const;
    int getLeft() const;

    virtual void applyStyles();           // 对位 :286 _applyStyles（protected；TS 默认虚，显式化）
    int viewZoneTop() const;              // 对位 :297 _onViewZoneTop 的取值面
    int viewZoneHeight() const;           // 对位 :302 _onViewZoneHeight 的取值面
    int decoratingElementsHeight() const; // 对位 :380 _decoratingElementsHeight
    int maximumHeightInLines();           // 对位 :394 _getMaximumHeightInLines

    bool isShowing_ = false; // 对位 :341 `protected _isShowing: boolean = false`

    void showImpl(const core::Range &where, int heightInLines);                            // 对位 :402 _showImpl
    void setCssClass(const QString &className, const QString &classToReplace = QString()); // 对位 :567

    virtual void fillContainer(QFrame *container) = 0;                // 对位 :577 abstract _fillContainer
    virtual void onWidth(int widthInPixel) { Q_UNUSED(widthInPixel) } // 对位 :580
    virtual void doLayout(int heightInPixel, int widthInPixel)
    {
        Q_UNUSED(heightInPixel);
        Q_UNUSED(widthInPixel)
    } // 对位 :583
    void relayout(int newHeightInLines, bool useMax = false); // 对位 :588 _relayout

    // 对位 :641 _initSash（Sash 信号 → 拖动条事件直连，头注 4）。
    void initSash();
    void updateSashEnablement(); // 对位 :666

    scintillaeditor::ScintillaEditorWidget *editor_ = nullptr;
    IOptions options_;
    ViewZoneDelegate *_viewZone = nullptr;
    QFrame *container = nullptr; // 对位 :207 `container: HTMLElement | null`
    QWidget *domNode = nullptr;  // 对位 :209 `domNode: HTMLElement` → this 即 domNode，保留字段指向自身

protected:
    // 基准 protected 成员对位（:199-206）：
    Arrow *_arrow = nullptr;
    bool _isSashResizeHeight = false;

private:
    void onViewZoneTop(int top);
    void onViewZoneHeight(int height);
    void relayoutInternal(int newHeightInLines);
    void updateGeometryFromViewZone();
    void applyZoneAnnotation(const core::Range &anchor);
    void removeZoneAnnotation();
    bool anchorLineVisible() const;
    int lineHeight() const;
    QPoint zoneAnchorPoint() const;

    // 对位 _resizeSash / _positionMarkerId（头注 5：Range 直存）：
    QWidget *_resizeSash = nullptr;
    std::optional<core::Range> m_positionRange; // 对位 _positionMarkerId.getRange(0)（空集合 → nullopt）
    int m_currentFrameWidth = 0;                // 对位基准 borderTopWidth 的当前值（applyStyles 落 styleSheet）
    struct SashDragState
    {
        int startY = 0;
        int heightInLines = 0;
        int minLines = 0;
        int maxLines = 0;
        bool active = false;
    } _sashData;
};

} // namespace nextpilot::plotscope::editor

#endif

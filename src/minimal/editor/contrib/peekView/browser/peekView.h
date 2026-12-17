#ifndef NEXTPLOT_MINIMAL_EDITOR_CONTRIB_PEEKVIEW_BROWSER_PEEKVIEW_H
#define NEXTPLOT_MINIMAL_EDITOR_CONTRIB_PEEKVIEW_BROWSER_PEEKVIEW_H

/*---------------------------------------------------------------------------------------------
 * 对位 VSCode 1.148.0 src/vs/editor/contrib/peekView/browser/peekView.ts（297 行）。
 *
 * 载体差异登记（DOM/Qt 承载，逐条）：
 * 1. 基准 registerSingleton(IPeekViewService, ..., InstantiationType.Delayed) 模块顶层副作用
 *    → C++ PeekViewService 实现类在 peekView.cpp 承载 + registerPeekViewService() 显式装配
 *    （supportsDelayedInstantiation = true 对位 Delayed）；取服务经
 *    ServiceIdentifier<IPeekViewService>（对位 createDecorator）。
 *    基准 Map<ICodeEditor, {widget, listener}> → QHash<ScintillaEditorWidget*, {widget,
 *    QMetaObject::Connection}>；onDidClose 事件 → Qt 信号。
 * 2. 基准 PeekContext（RawContextKey inReferenceSearchEditor / notInPeekEditor）与
 *    PeekContextController（EmbeddedCodeEditorWidget instanceof 判断）→ 不承载：本仓无
 *    contextkey 服务与嵌入编辑器承载件（register）。
 * 3. 基准 ActionBar/Action('peekview.close')/createActionViewItem（menuEntryActionViewItem）→
 *    头部行 QWidget+QHBoxLayout + QToolButton（SP_TitleBarCloseButton 图标）承载；
 *    actionViewItemProvider 不承载；构造不收 IInstantiationService；
 *    _getActionBarOptions 保留方法面、仅 orientation（HORIZONTAL）承载。
 * 4. 基准 observableCodeEditor(this.editor).openedPeekWidgets 计数 → 模块级静态计数
 *    （peekOpenedPeekWidgets(editor) 取值面，构造 ++ / dispose --）。
 * 5. 基准 IPeekViewStyles extends IStyles、style(styles: IPeekViewStyles) override：C++ 虚函数
 *    不能收窄参数类型 → override style(const IStyles&) 内 dynamic_cast<const IPeekViewStyles*>
 *    回读派生字段（基准结构化子类型 → 显式向下转型）。
 * 6. 基准 DOM 结构（.head/.body/.peekview-title/span.filename/span.dirname/span.meta/
 *    .peekview-actions + peekViewWidget.css）→ QWidget/QLabel 层级承载，className 对位
 *    objectName，颜色经 styleSheet；innerText→setText、setAttribute('title')→setToolTip、
 *    clearNode→clear()、dom.show/hide→show/hide；_disposables.add（ActionBar）→ Qt 父子
 *    所有权，无操作。
 * 7. 基准 EditorOption.lineHeight → SCI_TEXTHEIGHT(0)（zoneWidget 同款取值面）。
 * 8. 基准 _doLayoutHead 的 line-height = height 样式 → 不承载（QLabel 垂直居中由布局给）。
 * 9. 基准 supportOnTitleClick 的 addStandardDisposableListener('click') → title 事件过滤器 +
 *    onTitleClick()（IMouseEvent 参数裁剪：本仓无鼠标事件合成层）。
 * 10. 基座 zoneWidget 的 dispose/style/applyStyles 由非虚提升 virtual（TS 方法默认虚，
 *     :126/:138/:152 的 override 需要；语义与基准一致，见 zoneWidget.h 内注释）。
 */

#include <QColor>
#include <QWidget>

#include <optional>

#include "editor/contrib/zoneWidget/browser/zoneWidget.h"

#include "platform/instantiation/common/instantiation.h"

class QFrame;
class QLabel;
class QToolButton;

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// ===== IPeekViewService（对位 :31-35 createDecorator + interface）=====

class PeekViewWidget;

class IPeekViewService
{
public:
    virtual ~IPeekViewService() = default;
    virtual void addExclusiveWidget(scintillaeditor::ScintillaEditorWidget *editor, PeekViewWidget *widget) = 0;
};

// 对位 :31 `export const IPeekViewService = createDecorator<IPeekViewService>('IPeekViewService')`。
// 变量名带 Id 后缀：C++ 同名变量会遮蔽类型名（TS 无此约束）。
inline constexpr instantiation::ServiceIdentifier<IPeekViewService> IPeekViewServiceId{"IPeekViewService"};

// 对位 :37-57 registerSingleton（实现类在 peekView.cpp）+ InstantiationType.Delayed。
void registerPeekViewService();

// 对位 :123/:134 openedPeekWidgets 计数取值面（载体差异 4）。
int peekOpenedPeekWidgets(const scintillaeditor::ScintillaEditorWidget *editor);

// ===== 样式/选项契约（对位 :82-96）=====

// 对位 :82 `export interface IPeekViewStyles extends IStyles`。
struct IPeekViewStyles : IStyles
{
    std::optional<QColor> headerBackgroundColor; // :83
    std::optional<QColor> primaryHeadingColor;   // :84
    std::optional<QColor> secondaryHeadingColor; // :85
};

// 对位 :88 `export type IPeekViewOptions = IOptions & IPeekViewStyles & { supportOnTitleClick }`。
struct IPeekViewOptions : IOptions
{
    std::optional<QColor> headerBackgroundColor;
    std::optional<QColor> primaryHeadingColor;
    std::optional<QColor> secondaryHeadingColor;
    bool supportOnTitleClick = false;
};

// 对位 :92 `const defaultOptions: IPeekViewOptions`。
inline IPeekViewOptions defaultPeekViewOptions()
{
    IPeekViewOptions o;
    o.headerBackgroundColor = QColor(Qt::white);              // Color.white
    o.primaryHeadingColor = QColor(0x33, 0x33, 0x33);         // '#333333'
    o.secondaryHeadingColor = QColor(0x6c, 0x6c, 0x6c, 0xb3); // '#6c6c6cb3'（#RRGGBBAA 基准语义）
    return o;
}

// ===== PeekContextController（对位 :64 implements IEditorContribution）=====

// 对位 peekView.ts :64 PeekContextController：在嵌入编辑器中绑定 inReferenceSearchEditor
// context key。载体差异：IContextKeyService/RawContextKey → bool 记账（onDidActiveEditorChange 面）。
class PeekContextController : public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.referenceController"; // 对位 :66

    explicit PeekContextController(scintillaeditor::ScintillaEditorWidget *editor, bool embedded = false);

    void dispose() override;

    // 对位 PeekContext.inPeekEditor 记账（context key → bool 承载）。
    bool inPeekEditor() const { return m_inPeekEditor; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    bool m_inPeekEditor = false;
};

// ===== PeekViewWidget（对位 :98 `export abstract class PeekViewWidget extends ZoneWidget`）=====

class PeekViewWidget : public ZoneWidget
{
    Q_OBJECT
public:
    // 对位 :114 constructor(editor: ICodeEditor, options: IPeekViewOptions, @IInstantiationService)（头注 3）。
    PeekViewWidget(scintillaeditor::ScintillaEditorWidget *editor,
                   const IPeekViewOptions &options = IPeekViewOptions());
    ~PeekViewWidget() override;

    void dispose() override;                    // 对位 :126 override dispose
    void style(const IStyles &styles) override; // 对位 :138 override style（头注 5）

    void setTitle(const QString &primaryHeading, const QString &secondaryHeading = QString()); // 对位 :225
    void setMetaTitle(const QString &value);                                                   // 对位 :237

Q_SIGNALS:
    // 对位 :102-103 `Emitter<PeekViewWidget>` 的 onDidClose 事件。
    void onDidClose(PeekViewWidget *widget);

protected:
    void applyStyles() override;                                   // 对位 :152 override _applyStyles
    void fillContainer(QFrame *container) override;                // 对位 :169 _fillContainer
    void fillHead(QWidget *container, bool noCloseAction = false); // 对位 :182 _fillHead
    // 对位 :211 _fillTitleIcon（基准空实现，派生类挂钩）。
    virtual void fillTitleIcon(QWidget *container) { Q_UNUSED(container) }
    // 对位 :214 _getActionBarOptions（actionViewItemProvider 不承载，头注 3）。
    struct ActionBarOptions
    {
        int orientation = 0; // ActionsOrientation.HORIZONTAL
    };
    virtual ActionBarOptions getActionBarOptions() const;
    virtual void onTitleClick(); // 对位 :221 _onTitleClick（头注 9）
    // 对位 :248 abstract _fillBody。
    virtual void fillBody(QFrame *container) = 0;
    void doLayout(int heightInPixel, int widthInPixel) override; // 对位 :250 override _doLayout
    void doLayoutHead(int heightInPixel, int widthInPixel);      // 对位 :265 _doLayoutHead
    void doLayoutBody(int heightInPixel, int widthInPixel);      // 对位 :272 _doLayoutBody

    bool eventFilter(QObject *watched, QEvent *event) override; // 对位 :186 title click listener（头注 9）

    // 对位 :106-112 protected DOM 成员 → QWidget 成员（字段名逐字，去下划线对位本仓先例）。
    QWidget *headElement = nullptr;     // :106 _headElement
    QWidget *titleElement = nullptr;    // :107 _titleElement
    QLabel *primaryHeading = nullptr;   // :108 _primaryHeading
    QLabel *secondaryHeading = nullptr; // :109 _secondaryHeading
    QLabel *metaHeading = nullptr;      // :110 _metaHeading
    QWidget *actionbarWidget = nullptr; // :111 _actionbarWidget（ActionBar → 容器 QWidget，头注 3）
    QFrame *bodyElement = nullptr;      // :112 _bodyElement

    // 基准 options 即 IPeekViewOptions、对派生类可见（基座 options_ 只存 IOptions 面）。
    IPeekViewOptions m_peekOptions;

private:
    int peekLineHeight() const; // 对位 :258 editor.getOption(EditorOption.lineHeight)（头注 7）

    bool _disposed = false;              // :104 `private disposed?: true`
    QToolButton *_closeAction = nullptr; // 对位 :204 Action('peekview.close')（头注 3）
};

// ===== 色表（对位 :280-297 registerColor × 16，模块顶层副作用 → 显式调用）=====
void registerPeekViewColors();

} // namespace nextpilot::plotscope::editor

#endif

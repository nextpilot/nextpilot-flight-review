/*---------------------------------------------------------------------------------------------
 * 对位 VSCode 1.148.0 src/vs/editor/contrib/peekView/browser/peekView.ts（实现面）。
 * 载体差异见 peekView.h 头注。
 */

#include "editor/contrib/peekView/browser/peekView.h"

#include <QEvent>
#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "platform/instantiation/common/extensions.h"
#include "platform/theme/common/colorUtils.h"

namespace nextpilot::plotscope::editor {

// 对位 peekView.ts :64 PeekContextController。
PeekContextController::PeekContextController(scintillaeditor::ScintillaEditorWidget *editor, bool embedded)
    : m_editor(editor), m_inPeekEditor(embedded)
{
}

void PeekContextController::dispose()
{
    m_inPeekEditor = false;
    m_editor = nullptr;
}

namespace {

// 对位 :40 `Map<ICodeEditor, { widget, listener }>`（载体差异 1）：
// listener 是 widget.onDidClose(remove) 的订阅 → QMetaObject::Connection。
struct PeekServiceEntry
{
    PeekViewWidget *widget = nullptr;
    QMetaObject::Connection listener;
};

// 对位 :37-57 registerSingleton 的实现类（匿名承载，经 SyncDescriptor 暴露）。
class PeekViewService : public QObject, public IPeekViewService
{
public:
    void addExclusiveWidget(scintillaeditor::ScintillaEditorWidget *editor, PeekViewWidget *widget) override;

private:
    QHash<scintillaeditor::ScintillaEditorWidget *, PeekServiceEntry> _widgets;
};

// 对位 :123/:134 openedPeekWidgets 计数（载体差异 4）。
QHash<const QObject *, int> &openedPeekWidgetsMap()
{
    static QHash<const QObject *, int> map;
    return map;
}

// 基准语义 hex 解析（#RRGGBBAA 后位 alpha），与 editorColorRegistry.cpp 的 hexColor 同款
// （该助手在彼处匿名 namespace，不导出，此处按先例复制）。
QColor hexColor(const QString &s)
{
    const auto hexVal = [](QChar c) -> int {
        const ushort u = c.unicode();
        if (u >= '0' && u <= '9')
            return u - '0';
        if (u >= 'a' && u <= 'f')
            return u - 'a' + 10;
        if (u >= 'A' && u <= 'F')
            return u - 'A' + 10;
        return 0;
    };
    QColor out;
    if (s.length() == 5) // #RGBA
    {
        out = QColor(hexVal(s[1]) * 17, hexVal(s[2]) * 17, hexVal(s[3]) * 17);
        out.setAlphaF((hexVal(s[4]) * 17) / 255.0);
    }
    else if (s.length() == 9) // #RRGGBBAA
    {
        out = QColor(hexVal(s[1]) * 16 + hexVal(s[2]), hexVal(s[3]) * 16 + hexVal(s[4]),
                     hexVal(s[5]) * 16 + hexVal(s[6]));
        out.setAlphaF((hexVal(s[7]) * 16 + hexVal(s[8])) / 255.0);
    }
    return out;
}

using theme::ColorDefaults;
using theme::ColorValue;
using theme::registerColor;

// 含 alpha 的 hex 必须经 hexColor（Qt 原生 8 位按 #AARRGGBB，顺序相反——editorColorRegistry 先例）。
ColorValue cv(const char *hex)
{
    const QString s = QString::fromLatin1(hex);
    if (s.length() == 5 || s.length() == 9)
    {
        return ColorValue{hexColor(s)};
    }
    return ColorValue{s};
}
ColorValue cv(const QColor &c) { return ColorValue{c}; }
ColorValue cvId(const char *id) { return ColorValue{QString::fromLatin1(id)}; }
std::optional<ColorValue> opt(const char *hex) { return cv(hex); }
std::optional<ColorValue> opt(const QColor &c) { return ColorValue{c}; }
std::optional<ColorValue> optRef(const char *id) { return ColorValue{QString::fromLatin1(id)}; }

ColorDefaults defaults4(const std::optional<ColorValue> &light, const std::optional<ColorValue> &dark,
                        const std::optional<ColorValue> &hcDark, const std::optional<ColorValue> &hcLight)
{
    ColorDefaults d;
    d.light = light;
    d.dark = dark;
    d.hcDark = hcDark;
    d.hcLight = hcLight;
    return d;
}

} // namespace

// ===== IPeekViewService 实现（对位 :37-57）=====

void PeekViewService::addExclusiveWidget(scintillaeditor::ScintillaEditorWidget *editor, PeekViewWidget *widget)
{
    // 对位 :43-47：已有 widget → 先摘 listener 再 dispose（dispose 触发 onDidClose，
    // listener 先摘避免 remove 回调抢跑，基准顺序一致）。
    const auto existing = _widgets.constFind(editor);
    if (existing != _widgets.constEnd())
    {
        if (existing->listener)
        {
            QObject::disconnect(existing->listener);
        }
        existing->widget->dispose();
        _widgets.erase(existing);
    }
    // 对位 :48-55 remove()：data.widget === widget 才删（防止后续 widget 的关闭误删）。
    _widgets.insert(
        editor,
        PeekServiceEntry{widget, QObject::connect(widget, &PeekViewWidget::onDidClose, this, [this, editor, widget]() {
                             const auto it = _widgets.constFind(editor);
                             if (it != _widgets.constEnd() && it->widget == widget)
                             {
                                 if (it->listener)
                                 {
                                     QObject::disconnect(it->listener);
                                 }
                                 _widgets.erase(it);
                             }
                         })});
}

void registerPeekViewService()
{
    using namespace nextpilot::plotscope::instantiation;
    registerSingleton(IPeekViewServiceId,
                      SyncDescriptor<IPeekViewService>(
                          [](const ServicesAccessor &) -> IPeekViewService * { return new PeekViewService(); },
                          true)); // supportsDelayedInstantiation，对位 InstantiationType.Delayed
}

int peekOpenedPeekWidgets(const scintillaeditor::ScintillaEditorWidget *editor)
{
    return openedPeekWidgetsMap().value(editor, 0);
}

// ===== PeekViewWidget（对位 :98）=====

PeekViewWidget::PeekViewWidget(scintillaeditor::ScintillaEditorWidget *editor, const IPeekViewOptions &options)
    : ZoneWidget(editor, options), m_peekOptions(options)
{
    // 对位 :120 `objects.mixin(this.options, defaultOptions, false)`：只补缺省字段。
    const IPeekViewOptions defaults = defaultPeekViewOptions();
    if (!m_peekOptions.headerBackgroundColor.has_value())
    {
        m_peekOptions.headerBackgroundColor = defaults.headerBackgroundColor;
    }
    if (!m_peekOptions.primaryHeadingColor.has_value())
    {
        m_peekOptions.primaryHeadingColor = defaults.primaryHeadingColor;
    }
    if (!m_peekOptions.secondaryHeadingColor.has_value())
    {
        m_peekOptions.secondaryHeadingColor = defaults.secondaryHeadingColor;
    }

    // 对位 :122-124 `e.openedPeekWidgets.set(get() + 1)`（载体差异 4）。
    // 基准 openedPeekWidgets 是 editor 对象上的字段（随 editor 生死）；C++ 以 static
    // map 承载，须挂 editor destroyed 清条目，否则析构后地址复用会读到幻影计数。
    ++openedPeekWidgetsMap()[editor];
    QObject::connect(editor, &QObject::destroyed, editor, [editor]() { openedPeekWidgetsMap().remove(editor); });
}

PeekViewWidget::~PeekViewWidget()
{
    // 基准无显式析构（GC + dispose 链）；C++ 兜底：未显式 dispose 时走基类 dispose。
    if (!_disposed)
    {
        ZoneWidget::dispose();
    }
}

void PeekViewWidget::dispose() // 对位 :126
{
    if (!_disposed)
    {
        _disposed = true; // 对位 :128 防止 onDidClose 消费者再 dispose 造成回环
        ZoneWidget::dispose();
        emit onDidClose(this); // 对位 :130 _onDidClose.fire(this)
        // 对位 :131 _onDidClose.dispose() → Qt 信号无需释放。
        if (editor_ != nullptr)
        {
            auto &map = openedPeekWidgetsMap();
            auto it = map.find(editor_);
            if (it != map.end() && it.value() > 0)
            {
                --it.value();
            }
        }
    }
}

void PeekViewWidget::style(const IStyles &styles) // 对位 :138
{
    // 对位 :139-148：三个 peek 专属字段经向下转型回读（载体差异 5）。
    const auto *peek = dynamic_cast<const IPeekViewStyles *>(&styles);
    if (peek != nullptr)
    {
        if (peek->headerBackgroundColor.has_value())
        {
            m_peekOptions.headerBackgroundColor = peek->headerBackgroundColor;
        }
        if (peek->primaryHeadingColor.has_value())
        {
            m_peekOptions.primaryHeadingColor = peek->primaryHeadingColor;
        }
        if (peek->secondaryHeadingColor.has_value())
        {
            m_peekOptions.secondaryHeadingColor = peek->secondaryHeadingColor;
        }
    }
    ZoneWidget::style(styles); // 对位 :149 super.style(styles)
}

void PeekViewWidget::applyStyles() // 对位 :152 _applyStyles
{
    ZoneWidget::applyStyles(); // 对位 :153 super._applyStyles()
    if (headElement != nullptr && m_peekOptions.headerBackgroundColor.has_value())
    {
        // 对位 :155-157 head backgroundColor（HexArgb 保 alpha）。
        headElement->setStyleSheet(QStringLiteral("QWidget#head { background-color: %1; }")
                                       .arg(m_peekOptions.headerBackgroundColor->name(QColor::HexArgb)));
    }
    if (primaryHeading != nullptr && m_peekOptions.primaryHeadingColor.has_value())
    {
        // 对位 :158-160 primaryHeading color。
        primaryHeading->setStyleSheet(
            QStringLiteral("color: %1;").arg(m_peekOptions.primaryHeadingColor->name(QColor::HexArgb)));
    }
    if (secondaryHeading != nullptr && m_peekOptions.secondaryHeadingColor.has_value())
    {
        // 对位 :162-164 secondaryHeading color。
        secondaryHeading->setStyleSheet(
            QStringLiteral("color: %1;").arg(m_peekOptions.secondaryHeadingColor->name(QColor::HexArgb)));
    }
    if (bodyElement != nullptr && options_.frameColor.has_value())
    {
        // 对位 :164-166 body borderColor（基准 CSS .peekview .body 的 border-top 承载）。
        bodyElement->setStyleSheet(
            QStringLiteral("QFrame#body { border-top: 1px solid %1; }").arg(options_.frameColor->name(QColor::HexRgb)));
    }
}

void PeekViewWidget::fillContainer(QFrame *container) // 对位 :169
{
    setCssClass(QStringLiteral("peekview-widget")); // 对位 :170

    // 对位 :172-173 dom.$('.head')/dom.$('.body') → QWidget 子控件，className 对位 objectName。
    headElement = new QWidget(container);
    headElement->setObjectName(QStringLiteral("head"));
    bodyElement = new QFrame(container);
    bodyElement->setObjectName(QStringLiteral("body"));

    fillHead(headElement); // 对位 :175
    fillBody(bodyElement); // 对位 :176（抽象面，派生类承载）

    // 对位 :178-179 appendChild → 垂直布局（head 上 / body 下）。
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(headElement);
    layout->addWidget(bodyElement, 1);
}

void PeekViewWidget::fillHead(QWidget *container, bool noCloseAction) // 对位 :182
{
    Q_UNUSED(container) // 基准 :182 收 container 参数、:188 实际 append 到 _headElement（怪癖保留）
    // 对位 :183-187 .peekview-title + supportOnTitleClick 可点击（载体差异 9）。
    titleElement = new QWidget(headElement);
    titleElement->setObjectName(QStringLiteral("peekview-title"));
    if (m_peekOptions.supportOnTitleClick)
    {
        titleElement->setProperty("clickable", true); // classList.add('clickable')
        titleElement->setCursor(Qt::PointingHandCursor);
        titleElement->installEventFilter(this); // click listener → 事件过滤器
    }
    auto *headLayout = qobject_cast<QHBoxLayout *>(headElement->layout());
    if (headLayout == nullptr)
    {
        headLayout = new QHBoxLayout(headElement);
        headLayout->setContentsMargins(0, 0, 0, 0);
    }
    headLayout->addWidget(titleElement, 1);

    fillTitleIcon(titleElement); // 对位 :190

    // 对位 :191-194 span.filename / span.dirname / span.meta。
    auto *titleLayout = new QHBoxLayout(titleElement);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(0);
    primaryHeading = new QLabel(titleElement);
    primaryHeading->setObjectName(QStringLiteral("filename"));
    secondaryHeading = new QLabel(titleElement);
    secondaryHeading->setObjectName(QStringLiteral("dirname"));
    metaHeading = new QLabel(titleElement);
    metaHeading->setObjectName(QStringLiteral("meta"));
    titleLayout->addWidget(primaryHeading);
    titleLayout->addWidget(secondaryHeading);
    titleLayout->addWidget(metaHeading, 1);

    // 对位 :196-197 .peekview-actions。
    auto *actionsContainer = new QWidget(headElement);
    actionsContainer->setObjectName(QStringLiteral("peekview-actions"));
    if (auto *headLayout = qobject_cast<QHBoxLayout *>(headElement->layout()))
    {
        headLayout->addWidget(actionsContainer);
    }

    // 对位 :199-201 ActionBar → 容器 QWidget（载体差异 3）；_disposables.add → 父子所有权。
    const ActionBarOptions actionBarOptions = getActionBarOptions();
    Q_UNUSED(actionBarOptions) // orientation 仅 HORIZONTAL 一种承载，Qt 布局即水平
    actionbarWidget = actionsContainer;
    auto *barLayout = new QHBoxLayout(actionsContainer);
    barLayout->setContentsMargins(0, 0, 0, 0);

    if (!noCloseAction)
    {
        // 对位 :203-208 Action('peekview.close', "Close", Codicon.close) → QToolButton。
        _closeAction = new QToolButton(actionsContainer);
        _closeAction->setObjectName(QStringLiteral("peekview.close"));
        // QWidget::style() 显式作用域：派生 style(const IStyles&) 重载遮蔽了无参 QWidget::style。
        _closeAction->setIcon(QWidget::style()->standardIcon(QStyle::SP_TitleBarCloseButton)); // Codicon.close 对位
        _closeAction->setToolTip(QStringLiteral("Close"));                                     // nls 'label.close'
        _closeAction->setAutoRaise(true);
        barLayout->addWidget(_closeAction);
        QObject::connect(_closeAction, &QToolButton::clicked, this, [this]() { dispose(); });
    }
}

PeekViewWidget::ActionBarOptions PeekViewWidget::getActionBarOptions() const // 对位 :214
{
    // actionViewItemProvider 不承载（头注 3）；orientation: ActionsOrientation.HORIZONTAL。
    return ActionBarOptions{};
}

void PeekViewWidget::onTitleClick() // 对位 :221
{
    // implement me if supportOnTitleClick option is set
}

void PeekViewWidget::setTitle(const QString &primaryHeading_, const QString &secondaryHeading_) // 对位 :225
{
    if (primaryHeading != nullptr && secondaryHeading != nullptr)
    {
        primaryHeading->setText(primaryHeading_);    // innerText
        primaryHeading->setToolTip(primaryHeading_); // setAttribute('title')
        if (!secondaryHeading_.isEmpty())
        {
            secondaryHeading->setText(secondaryHeading_);
        }
        else
        {
            secondaryHeading->clear(); // dom.clearNode
        }
    }
}

void PeekViewWidget::setMetaTitle(const QString &value) // 对位 :237
{
    if (metaHeading != nullptr)
    {
        if (!value.isEmpty())
        {
            metaHeading->setText(value);
            metaHeading->show(); // dom.show
        }
        else
        {
            metaHeading->hide(); // dom.hide
        }
    }
}

void PeekViewWidget::doLayout(int heightInPixel, int widthInPixel) // 对位 :250
{
    if (!isShowing_ && heightInPixel < 0)
    {
        // 对位 :252-255 Looks like the view zone got folded away!
        dispose();
        return;
    }

    // 对位 :258 headHeight = Math.ceil(lineHeight * 1.2)
    const int headHeight = static_cast<int>(std::ceil(peekLineHeight() * 1.2));
    // 对位 :259 bodyHeight = Math.round(height - (headHeight + 1))（+1 是 border-top 宽）
    const int bodyHeight = static_cast<int>(std::lround(heightInPixel - (headHeight + 1)));

    doLayoutHead(headHeight, widthInPixel); // 对位 :261
    doLayoutBody(bodyHeight, widthInPixel); // 对位 :262
}

void PeekViewWidget::doLayoutHead(int heightInPixel, int widthInPixel) // 对位 :265
{
    Q_UNUSED(widthInPixel)
    if (headElement != nullptr)
    {
        headElement->setFixedHeight(heightInPixel); // 对位 :267 style.height
        // 对位 :268 line-height = height → QLabel 垂直居中由布局给（载体差异 8，不承载）。
    }
}

void PeekViewWidget::doLayoutBody(int heightInPixel, int widthInPixel) // 对位 :272
{
    Q_UNUSED(widthInPixel)
    if (bodyElement != nullptr)
    {
        bodyElement->setFixedHeight(heightInPixel); // 对位 :274 style.height
    }
}

bool PeekViewWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == titleElement && event->type() == QEvent::MouseButtonPress)
    {
        // 对位 :186 addStandardDisposableListener('click', event => this._onTitleClick(event))
        onTitleClick();
        return true;
    }
    return ZoneWidget::eventFilter(watched, event); // 基座 sash 事件链
}

int PeekViewWidget::peekLineHeight() const
{
    // 对位 :258 editor.getOption(EditorOption.lineHeight) → SCI_TEXTHEIGHT(0)（头注 7）。
    return editor_ ? static_cast<int>(editor_->send(SCI_TEXTHEIGHT, 0)) : 0;
}

// ===== 色表（对位 :280-297）=====

void registerPeekViewColors()
{
    // peekViewTitleBackground (:280)
    registerColor("peekViewTitle.background",
                  defaults4(opt("#F3F3F3"), opt("#252526"), opt(QColor(Qt::black)), opt(QColor(Qt::white))),
                  "Background color of the peek view title area.");
    // peekViewTitleForeground (:281)
    registerColor(
        "peekViewTitleLabel.foreground",
        defaults4(opt(QColor(Qt::black)), opt(QColor(Qt::white)), opt(QColor(Qt::white)), optRef("editorForeground")),
        "Color of the peek view title.");
    // peekViewTitleInfoForeground (:282)
    registerColor("peekViewTitleDescription.foreground",
                  defaults4(opt("#616161"), opt("#ccccccb3"), opt("#FFFFFF99"), opt("#292929")),
                  "Color of the peek view title info.");
    // peekViewBorder (:283)
    registerColor("peekView.border",
                  defaults4(optRef("editorInfoForeground"), optRef("editorInfoForeground"), optRef("contrastBorder"),
                            optRef("contrastBorder")),
                  "Color of the peek view borders and arrow.");
    // peekViewResultsBackground (:285)
    registerColor("peekViewResult.background",
                  defaults4(opt("#F3F3F3"), opt("#252526"), opt(QColor(Qt::black)), opt(QColor(Qt::white))),
                  "Background color of the peek view result list.");
    // peekViewResultsMatchForeground (:286)
    registerColor("peekViewResult.lineForeground",
                  defaults4(opt("#646465"), opt("#bbbbbb"), opt(QColor(Qt::white)), optRef("editorForeground")),
                  "Foreground color for line nodes in the peek view result list.");
    // peekViewResultsFileForeground (:287)
    registerColor("peekViewResult.fileForeground",
                  defaults4(opt("#1E1E1E"), opt(QColor(Qt::white)), opt(QColor(Qt::white)), optRef("editorForeground")),
                  "Foreground color for file nodes in the peek view result list.");
    // peekViewResultsSelectionBackground (:288) { hcDark: null, hcLight: null }
    registerColor("peekViewResult.selectionBackground",
                  defaults4(opt("#3399ff33"), opt("#3399ff33"), std::nullopt, std::nullopt),
                  "Background color of the selected entry in the peek view result list.");
    // peekViewResultsSelectionForeground (:289)
    registerColor("peekViewResult.selectionForeground",
                  defaults4(opt("#6C6C6C"), opt(QColor(Qt::white)), opt(QColor(Qt::white)), optRef("editorForeground")),
                  "Foreground color of the selected entry in the peek view result list.");
    // peekViewEditorBackground (:290)
    registerColor("peekViewEditor.background",
                  defaults4(opt("#F2F8FC"), opt("#001F33"), opt(QColor(Qt::black)), opt(QColor(Qt::white))),
                  "Background color of the peek view editor.");
    // peekViewEditorGutterBackground (:291) { defaults: peekViewEditorBackground }
    registerColor("peekViewEditorGutter.background", cvId("peekViewEditor.background"),
                  "Background color of the gutter in the peek view editor.");
    // peekViewEditorStickyScrollBackground (:292)
    registerColor("peekViewEditorStickyScroll.background", cvId("peekViewEditor.background"),
                  "Background color of sticky scroll in the peek view editor.");
    // peekViewEditorStickyScrollGutterBackground (:293)
    registerColor("peekViewEditorStickyScrollGutter.background", cvId("peekViewEditor.background"),
                  "Background color of the gutter part of sticky scroll in the peek view editor.");
    // peekViewResultsMatchHighlight (:295) { hcDark: null, hcLight: null }
    registerColor("peekViewResult.matchHighlightBackground",
                  defaults4(opt("#ea5c004d"), opt("#ea5c004d"), std::nullopt, std::nullopt),
                  "Match highlight color in the peek view result list.");
    // peekViewEditorMatchHighlight (:296) { hcDark: null, hcLight: null }
    registerColor("peekViewEditor.matchHighlightBackground",
                  defaults4(opt("#f5d802de"), opt("#ff8f0099"), std::nullopt, std::nullopt),
                  "Match highlight color in the peek view editor.");
    // peekViewEditorMatchHighlightBorder (:297) { dark: null, light: null }
    registerColor("peekViewEditor.matchHighlightBorder",
                  defaults4(std::nullopt, std::nullopt, optRef("activeContrastBorder"), optRef("activeContrastBorder")),
                  "Match highlight border in the peek view editor.");
}

} // namespace nextpilot::plotscope::editor

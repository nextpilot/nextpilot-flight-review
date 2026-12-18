/*---------------------------------------------------------------------------------------------
 * 对位 VSCode 1.148.0 src/vs/editor/contrib/zoneWidget/browser/zoneWidget.ts（实现面）。
 * 载体差异见 zoneWidget.h 头注。
 */

#include "zoneWidget.h"

#include "editor/browser/editorBrowser.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>


namespace nextpilot::plotscope::editor {

// ===== Arrow（对位 :128 class Arrow）=====

Arrow::Arrow(editor::ICodeEditor *editor, QWidget *parent) : QWidget(parent), _editor(editor)
{
    // 对位 :130-133（_ruleName/装饰集合 → 自绘控件，无 CSS 规则）
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
}

void Arrow::dispose() // 对位 :144 dispose
{
    hide();
}

void Arrow::setColor(const QColor &value) // 对位 :148 set color
{
    if (_color != value)
    {
        _color = value;
        update();
    }
}

void Arrow::setHeight(int value) // 对位 :156 set height
{
    if (_height != value)
    {
        _height = value;
        setGeometry(x(), y(), _height * 2, _height);
        update();
    }
}

void Arrow::show(const core::Position &where) // 对位 :173 show(where: IPosition)
{
    core::Position pos = where;
    if (pos.column == 1)
    {
        // 对位 :175-177：column 1 的箭头不美观，外推一列
        pos.column = 2;
    }
    // 对位 :178-186 decorations.set → 自绘：定位到锚点列的 x 坐标（视口坐标）。
    // 基准用 decoration className + CSS border-width 三角（border-bottom-color 即下边三角），
    // 这里直接画下指三角，宽 = 2 * 高。
    auto *w = _editor;
    if (w == nullptr || !w->hasModel())
    {
        QWidget::hide();
        return;
    }
    // 列 → 字节位置走契约 getOffsetAt，像素定位复用 positionPoint 助手
    // （清零 SCI_FINDCOLUMN / POINTX/POINTYFROMPOSITION）。
    const QPoint pt = w->positionPoint(w->getModel()->getOffsetAt(core::Position(pos.lineNumber, pos.column)));
    // 视口坐标 → 编辑器控件坐标（margin 行号栏 + viewport 偏移）。
    const QPoint viewportOrigin = w->viewportOrigin();
    const int x = pt.x() + viewportOrigin.x();
    const int y = pt.y() + viewportOrigin.y();
    if (_height > 0)
    {
        setGeometry(x - _height, y, _height * 2, _height);
    }
    QWidget::show();
}

void Arrow::hide() // 对位 :188 hide
{
    QWidget::hide();
}

void Arrow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    if (_height <= 0 || !_color.isValid())
    {
        return;
    }
    // 对位 CSS `border-bottom-color: color; border-width: height`：下指三角。
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(_color);
    const QPointF pts[3] = {QPointF(0, 0), QPointF(_height * 2, 0), QPointF(_height, _height)};
    p.drawPolygon(pts, 3);
}

// ===== ZoneWidget（对位 :197）=====

ZoneWidget::ZoneWidget(editor::ICodeEditor *editor, const IOptions &options)
    : QWidget(editor ? editor->getDomNode() : nullptr), editor_(editor), options_(options)
{
    // 对位 :219-221（editor/_positionMarkerId 赋值）+ :222-223（options deepClone + defaultOptions mixin）
    const IOptions defaults = defaultZoneWidgetOptions();
    if (!options_.showFrame.has_value())
        options_.showFrame = defaults.showFrame;
    if (!options_.showArrow.has_value())
        options_.showArrow = defaults.showArrow;
    if (options_.className.isEmpty())
        options_.className = defaults.className;
    if (!options_.frameColor.has_value())
        options_.frameColor = defaults.frameColor;
    if (!options_.arrowColor.has_value())
        options_.arrowColor = defaults.arrowColor;
    if (!options_.keepEditorSelection && !options.keepEditorSelection)
        options_.keepEditorSelection = defaults.keepEditorSelection;
    // className 的"空即默认"无法用 optional 区分——基准 mixin 只补缺省字段；QString 空串即缺省（登记）。

    // 对位 :224-229 domNode 创建 + aria 属性 → QWidget 自身即 domNode。
    domNode = this;
    if (!options_.isAccessible)
    {
        // aria-hidden / role=presentation → Qt 无障碍层不承载，objectName 保留 className 挂点。
        setObjectName(QStringLiteral("zone-widget"));
    }
    if (!options_.className.isEmpty())
    {
        setObjectName(options_.className); // 对位 :258-262 classList.add(className)
    }

    // 对位 :231-239 onDidLayoutChange → 无独立事件源（视口尺寸随父控件 resizeEvent 变化），
    // 宽度在 _showImpl/重定位时实时取（updateGeometryFromViewZone），不订阅。
}

ZoneWidget::~ZoneWidget() { dispose(); }

void ZoneWidget::dispose() // 对位 :233
{
    if (_arrow != nullptr)
    {
        _arrow->dispose();
        _arrow->deleteLater();
        _arrow = nullptr;
    }
    hide();
    QWidget::hide();
    // 对位 :246-248 _positionMarkerId.clear() → m_positionRange 重置。
    m_positionRange.reset();
}

void ZoneWidget::create() // 对位 :255
{
    // 对位 :257-262：domNode classList（zone-widget/className）→ objectName 已在构造挂。
    container = new QFrame(this);
    container->setObjectName(QStringLiteral("zone-widget-container"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(container);

    if (options_.showArrow.value_or(false))
    {
        _arrow = new Arrow(editor_, parentWidget() ? parentWidget() : this);
    }
    fillContainer(container); // 对位 :268 _fillContainer
    initSash();               // 对位 :269 _initSash
    applyStyles();            // 对位 :270 _applyStyles
}

void ZoneWidget::style(const IStyles &styles) // 对位 :276
{
    if (styles.frameColor.has_value())
    {
        options_.frameColor = styles.frameColor;
    }
    if (styles.arrowColor.has_value())
    {
        options_.arrowColor = styles.arrowColor;
    }
    applyStyles();
}

void ZoneWidget::applyStyles() // 对位 :286
{
    if (container != nullptr && options_.frameColor.has_value())
    {
        // 对位 :288-292 borderTopColor/borderBottomColor + :455-461 borderTopWidth（宽度由 _showImpl
        // 独立设置 → QFrame styleSheet 一次承载；宽度读 m_currentFrameWidth）。
        container->setStyleSheet(
            QStringLiteral("QFrame#zone-widget-container { border-top: %1px solid %2; "
                           "border-bottom: %1px solid %2; border-left: none; border-right: none; }")
                .arg(m_currentFrameWidth)
                .arg(options_.frameColor->name(QColor::HexRgb)));
    }
    if (_arrow != nullptr && options_.arrowColor.has_value())
    {
        _arrow->setColor(*options_.arrowColor);
    }
}

int ZoneWidget::getWidth() const // 对位 :297 _getWidth：info.width - minimap - scrollbar → 视口宽
{
    return editor_ ? static_cast<int>(editor_->getLayoutInfo().width) : 0;
}

int ZoneWidget::getLeft() const // 对位 :304 _getLeft：minimap 在左时让位 → 本仓恒 0（头注 7）
{
    return 0;
}

void ZoneWidget::onViewZoneTop(int top) // 对位 :311 _onViewZoneTop
{
    move(x(), top);
}

void ZoneWidget::onViewZoneHeight(int height) // 对位 :316 _onViewZoneHeight
{
    setFixedHeight(height);
    if (container != nullptr)
    {
        const int containerHeight = height - decoratingElementsHeight();
        container->setFixedHeight(containerHeight);
        doLayout(containerHeight, getWidth()); // 对位 :322 _doLayout
    }
    // 对位 :325 _resizeSash?.layout() → sash 是子控件随布局重排，无需显式。
}

std::optional<core::Position> ZoneWidget::position() const // 对位 :328 get position
{
    if (!m_positionRange.has_value())
    {
        return std::nullopt;
    }
    return m_positionRange->getStartPosition();
}

bool ZoneWidget::hasFocus() const // 对位 :338
{
    return QWidget::hasFocus();
}

void ZoneWidget::show(const std::variant<core::Range, core::Position> &rangeOrPos, int heightInLines) // 对位 :343
{
    // 对位 :344 Range.isIRange ? Range.lift : Range.fromPositions
    core::Range range = std::holds_alternative<core::Range>(rangeOrPos)
                            ? std::get<core::Range>(rangeOrPos)
                            : core::Range::fromPositions(std::get<core::Position>(rangeOrPos));
    isShowing_ = true;
    showImpl(range, heightInLines);
    isShowing_ = false;
    m_positionRange = range; // 对位 :347 _positionMarkerId.set
}

void ZoneWidget::updatePositionAndHeight(const std::variant<core::Range, core::Position> &rangeOrPos,
                                         std::optional<int> heightInLines) // 对位 :352
{
    if (_viewZone != nullptr)
    {
        const int line = std::holds_alternative<core::Range>(rangeOrPos)
                             ? std::get<core::Range>(rangeOrPos).getStartPosition().lineNumber
                             : std::get<core::Position>(rangeOrPos).lineNumber;
        // 对位 :354-356（基准 Range.getStartPosition → 本仓显式分支）。
        // 对位 :359-363 accessor.layoutZone → 先 remove 旧 zone，再 applyZoneAnnotation 落新行。
        removeZoneAnnotation();
        _viewZone->afterLineNumber = line;
        _viewZone->afterColumn = std::holds_alternative<core::Range>(rangeOrPos)
                                     ? std::get<core::Range>(rangeOrPos).getStartPosition().column
                                     : std::get<core::Position>(rangeOrPos).column;
        if (heightInLines.has_value())
        {
            _viewZone->heightInLines = *heightInLines;
        }
        applyZoneAnnotation(core::Range(line, _viewZone->afterColumn, line, _viewZone->afterColumn));
        updateGeometryFromViewZone();
        m_positionRange = std::holds_alternative<core::Range>(rangeOrPos)
                              ? std::get<core::Range>(rangeOrPos)
                              : core::Range::fromPositions(std::get<core::Position>(rangeOrPos));
        updateSashEnablement();
    }
}

void ZoneWidget::hide() // 对位 :368
{
    if (_viewZone != nullptr)
    {
        removeZoneAnnotation(); // 对位 :369-377 accessor.removeZone
        delete _viewZone;
        _viewZone = nullptr;
    }
    if (_arrow != nullptr)
    {
        _arrow->hide(); // 对位 :382 _arrow?.hide()
    }
    m_positionRange.reset();     // 对位 :383 _positionMarkerId.clear()
    _isSashResizeHeight = false; // 对位 :384
    QWidget::hide();
}

int ZoneWidget::decoratingElementsHeight() const // 对位 :380
{
    const int lh = lineHeight();
    int result = 0;
    if (options_.showArrow.value_or(false))
    {
        const int arrowHeight = static_cast<int>(std::lround(lh / 3.0)); // 基准 Math.round(lineHeight / 3)
        result += 2 * arrowHeight;
    }
    if (options_.showFrame.value_or(false))
    {
        const int frameThickness = options_.frameWidth.value_or(static_cast<int>(std::lround(lh / 9.0)));
        result += 2 * frameThickness;
    }
    return result;
}

int ZoneWidget::maximumHeightInLines() // 对位 :394
{
    const int lh = lineHeight();
    return std::max(12, static_cast<int>((editor_ ? static_cast<int>(editor_->getLayoutInfo().height) : 0) /
                                         static_cast<double>(lh) * 0.8));
}

void ZoneWidget::showImpl(const core::Range &where, int heightInLines) // 对位 :402 _showImpl
{
    const core::Position position = where.getStartPosition();
    const int width = getWidth();
    resize(width, height()); // 对位 :404-405 domNode.width/left → 宽度实时取

    const int lineHeightPx = lineHeight();

    // 对位 :413-417 adjust heightInLines to viewport
    const std::optional<int> maxHeightInLines = maximumHeightInLines();
    if (maxHeightInLines.has_value())
    {
        heightInLines = std::min(heightInLines, *maxHeightInLines);
    }

    int arrowHeight = 0;
    int frameThickness = 0;

    if (_arrow != nullptr && options_.showArrow.value_or(false))
    {
        // 对位 :421-424 arrow 一行高的 1/3
        arrowHeight = static_cast<int>(std::lround(lineHeightPx / 3.0));
        _arrow->setHeight(arrowHeight);
        _arrow->show(position);
    }

    if (options_.showFrame.value_or(false))
    {
        // 对位 :427-430 frame 一行高的 1/9
        frameThickness = static_cast<int>(std::lround(lineHeightPx / 9.0));
        m_currentFrameWidth = options_.frameWidth.value_or(frameThickness);
    }

    // 对位 :433-453 changeViewZones（remove 旧 zone + add 新 zone + overlayWidget）→ annotation 让位。
    if (_viewZone != nullptr)
    {
        removeZoneAnnotation();
        delete _viewZone;
        _viewZone = nullptr;
    }
    _viewZone = new ViewZoneDelegate(position.lineNumber, position.column, heightInLines,
                                     options_.showInHiddenAreas.value_or(false), options_.ordinal);
    _viewZone->id =
        QStringLiteral("%1%2").arg(QLatin1String(zoneWidgetId())).arg(reinterpret_cast<quintptr>(_viewZone));
    applyZoneAnnotation(where);
    updateGeometryFromViewZone();

    if (container != nullptr && options_.showFrame.value_or(false))
    {
        // 对位 :455-461 borderTopWidth = frameWidth（缺省 frameThickness）→ applyStyles 的 styleSheet 重落。
        applyStyles();
    }

    const int containerHeight = heightInLines * lineHeightPx - decoratingElementsHeight();
    if (container != nullptr)
    {
        container->setFixedHeight(containerHeight); // 对位 :463-467 container top/height/overflow
    }
    doLayout(containerHeight, width); // 对位 :469 _doLayout

    if (!options_.keepEditorSelection)
    {
        // 对位 :471-474 editor.setSelection(where)：置位走契约 setPosition
        // （清零 SCI_SETSEL / SCI_POSITIONFROMLINE）。
        editor_->setSelection(core::Selection::liftSelection(
            core::Selection(where.startLineNumber, where.startColumn, where.startLineNumber, where.startColumn)));
    }

    // 对位 :476-483 validateRange + revealRange
    if (editor_ != nullptr && editor_->hasModel())
    {
        // 行数走契约 getLineCount（清零 SCI_GETLINECOUNT）。
        const int lineCount = editor_->getModel()->getLineCount();
        const core::Range validated(std::min(where.startLineNumber, lineCount), 1,
                                    std::min(where.endLineNumber + 1, lineCount + 1), 1);
        revealRange(validated, validated.startLineNumber == lineCount);
    }
    QWidget::show();
    raise();
}

void ZoneWidget::revealRange(const core::Range &range, bool isLastLine) // 对位 :554
{
    if (editor_ == nullptr)
    {
        return;
    }
    // 载体差异（头注 8）：基准 revealRange/revealLineNearTop 的视口算法 → Scintilla
    // SCI_ENSUREVISIBLEENFORCEPOLICY + isLastLine 时锚行贴视口顶。
    editor_->ensureVisibleEnforcePolicy(range.startLineNumber - 1);
    if (isLastLine)
    {
        editor_->setFirstVisibleLine(range.endLineNumber);
    }
    else
    {
        editor_->ensureVisible(range.endLineNumber - 1);
    }
}

void ZoneWidget::setCssClass(const QString &className, const QString &classToReplace) // 对位 :567
{
    if (container == nullptr)
    {
        return;
    }
    if (!classToReplace.isEmpty())
    {
        if (container->objectName() == classToReplace)
        {
            container->setObjectName(QString());
        }
        container->setProperty("extraClass", QString());
    }
    container->setProperty("extraClass", className); // classList.add → 动态属性 + styleSheet 选择器
}

void ZoneWidget::relayout(int newHeightInLines, bool useMax) // 对位 :588 _relayout
{
    const std::optional<int> maxHeightInLines = maximumHeightInLines();
    const int target =
        (useMax && maxHeightInLines.has_value()) ? std::min(*maxHeightInLines, newHeightInLines) : newHeightInLines;
    if (_viewZone != nullptr && _viewZone->heightInLines != target)
    {
        _viewZone->heightInLines = target;
        // 对位 :593-598 accessor.layoutZone → annotation 行数重落 + 几何重算。
        applyZoneAnnotation(core::Range(_viewZone->afterLineNumber, _viewZone->afterColumn, _viewZone->afterLineNumber,
                                        _viewZone->afterColumn));
        updateGeometryFromViewZone();
        updateSashEnablement();
    }
}

void ZoneWidget::initSash() // 对位 :641 _initSash
{
    if (_resizeSash != nullptr)
    {
        return;
    }
    // 对位 :643 new Sash(domNode, this, HORIZONTAL) → 底部拖动条子控件。
    auto *sash = new QWidget(this);
    sash->setFixedHeight(4);
    sash->setCursor(Qt::SizeVerCursor);
    sash->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    _resizeSash = sash;

    if (!options_.isResizeable)
    {
        sash->setEnabled(false); // 对位 :646-449 state = Disabled
    }

    // 对位 :651-664 onDidStart/onDidEnd/onDidChange → 鼠标事件直连（头注 4）。
    sash->installEventFilter(this);
}

bool ZoneWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == _resizeSash)
    {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (event->type() == QEvent::MouseButtonPress)
        {
            // 对位 :654-664 onDidStart：快照 startY/heightInLines/min/max。
            const auto bounds = resizeBounds();
            _sashData = SashDragState{mouse->globalPosition().toPoint().y(), _viewZone ? _viewZone->heightInLines : 0,
                                      bounds.first, bounds.second, true};
            return true;
        }
        if (event->type() == QEvent::MouseButtonRelease)
        {
            // 对位 :666-668 onDidEnd
            _sashData.active = false;
            return true;
        }
        if (event->type() == QEvent::MouseMove && _sashData.active)
        {
            // 对位 :670-684 onDidChange：lineDelta 取整方向（<0 向上取整否则向下取整），
            // 新行数在 (min, max) 开区间内才 relayout（_isSashResizeHeight = true）。
            const double lineDelta =
                (mouse->globalPosition().toPoint().y() - _sashData.startY) / static_cast<double>(lineHeight());
            const int rounded =
                lineDelta < 0 ? static_cast<int>(std::ceil(lineDelta)) : static_cast<int>(std::floor(lineDelta));
            const int newHeightInLines = _sashData.heightInLines + rounded;
            if (newHeightInLines > _sashData.minLines && newHeightInLines < _sashData.maxLines)
            {
                _isSashResizeHeight = true;
                relayout(newHeightInLines);
            }
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ZoneWidget::updateSashEnablement() // 对位 :686
{
    if (_resizeSash != nullptr)
    {
        const auto bounds = resizeBounds();
        _resizeSash->setEnabled(bounds.first != bounds.second); // 对位 minLines === maxLines ? Disabled : Enabled
    }
}

int ZoneWidget::horizontalSashLeft() const // 对位 :606
{
    return 0;
}

int ZoneWidget::horizontalSashTop() const // 对位 :609
{
    return height() - static_cast<int>(decoratingElementsHeight() / 2.0);
}

int ZoneWidget::horizontalSashWidth() const // 对位 :612
{
    return editor_ ? static_cast<int>(editor_->getLayoutInfo().width) : 0;
}

// ===== 让位/定位承载（Scintilla 侧）=====

int ZoneWidget::lineHeight() const
{
    // 对位 EditorOption.lineHeight → 载体助手 lineHeightPx（行 0 的高度即全局行高）。
    return editor_ ? editor_->lineHeightPx() : 0;
}

void ZoneWidget::applyZoneAnnotation(const core::Range &anchor)
{
    if (editor_ == nullptr || _viewZone == nullptr)
    {
        return;
    }
    // 对位基准 changeViewZones(addZone)：构造中性 IViewZone，承载层据 heightInLines 生成
    // 换行 filler 并翻译成 annotation 让位行（style 255 口径见承载层 viewZoneStyleOf）。
    // contrib 只认契约，不碰承载。
    editor::IViewZone zone;
    zone.afterLineNumber = _viewZone->afterLineNumber; // 基准 afterLineNumber 1 基
    zone.heightInLines = _viewZone->heightInLines;
    zone.ordinal = _viewZone->ordinal;
    QString newId;
    editor_->changeViewZones(
        [&newId, &zone](editor::IViewZoneChangeAccessor &accessor) { newId = accessor.addZone(zone); });
    _viewZone->id = newId;
}

void ZoneWidget::removeZoneAnnotation()
{
    if (editor_ == nullptr || _viewZone == nullptr || _viewZone->id.isEmpty())
    {
        return;
    }
    // 对位基准 changeViewZones(removeZone)：按 zone id 清让位，承载层负责 annotation 行清理。
    const QString id = _viewZone->id;
    editor_->changeViewZones([&id](editor::IViewZoneChangeAccessor &accessor) { accessor.removeZone(id); });
    _viewZone->id.clear();
}

bool ZoneWidget::anchorLineVisible() const
{
    if (editor_ == nullptr || _viewZone == nullptr)
    {
        return false;
    }
    // 对位基准 showInHiddenAreas（不承载，头注 9）：锚行折叠隐藏时不渲染。
    return editor_->isLineVisible(_viewZone->afterLineNumber - 1);
}

QPoint ZoneWidget::zoneAnchorPoint() const
{
    // 让位区首行（afterLineNumber+1）行首的视口坐标 → 编辑器控件坐标。
    if (editor_ == nullptr || _viewZone == nullptr || !editor_->hasModel())
    {
        return QPoint(-10000, -10000); // 对位 :441 domNode.style.top = '-1000px' 的藏匿语义
    }
    // 行首字节位走契约 getOffsetAt，像素定位复用 positionPoint 助手
    // （清零 SCI_POSITIONFROMLINE / POINTX/POINTYFROMPOSITION）。
    const QPoint pt =
        editor_->positionPoint(editor_->getModel()->getOffsetAt(core::Position(_viewZone->afterLineNumber + 1, 1)));
    const QPoint viewportOrigin = editor_->viewportOrigin();
    return QPoint(pt.x() + viewportOrigin.x(), pt.y() + viewportOrigin.y());
}

void ZoneWidget::updateGeometryFromViewZone()
{
    if (_viewZone == nullptr || editor_ == nullptr)
    {
        return;
    }
    if (!anchorLineVisible())
    {
        QWidget::hide(); // 折叠隐藏 → 同步隐藏（头注 9）
        return;
    }
    QWidget::show();
    const QPoint anchor = zoneAnchorPoint();
    // 对位 :311-324 _onViewZoneTop/_onViewZoneHeight：top=让位区顶；height=heightInLines*lineHeight。
    const int width = getWidth();
    const int total = _viewZone->heightInLines * lineHeight();
    setGeometry(anchor.x() + getLeft(), anchor.y(), width, total);
    const int containerHeight = total - decoratingElementsHeight();
    if (container != nullptr)
    {
        container->setGeometry(0, 0, width, containerHeight);
        doLayout(containerHeight, width);
    }
    // 对位 :437-440 viewZoneDomNode overflow hidden → QWidget 默认按 geometry 裁剪子内容。
}

void ZoneWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    // 对位 zoneWidget.css：.zone-widget 定位层无绘制；边框由 container QFrame 承载。
}

} // namespace nextpilot::plotscope::editor

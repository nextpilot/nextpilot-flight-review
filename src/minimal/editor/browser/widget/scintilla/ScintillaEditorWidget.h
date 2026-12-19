#pragma once

#include "platform/editor/common/editor.h"
#include "editor/browser/editorBrowser.h"
#include "base/common/lifecycle.h"

#include "editor/common/model/bracketPairsTextModelPart/bracketPairsImpl.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "editor/contrib/codelens/browser/codelens.h"
#include "editor/browser/viewParts/lineNumbers/lineNumbers.h"

#include <QColor>
#include <QWidget>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QMetaObject>
#include <QVector>
#include <QPoint>
#include <QPointer>
#include <QSet>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

class QFileSystemWatcher;

namespace nextpilot::plotscope::workbench {
class ILanguageService;
class IThemeService;
class IConfigurationService;
}
namespace nextpilot::plotscope::files {
class IFileService;
}
namespace nextpilot::plotscope::editor {
class FoldingController;
class CodeLensContribution;
class StickyScrollController;
class ColorizedBracketPairsDecorationProvider;
class CodeEditorContributions;
}

namespace nextpilot::plotscope::scintillaeditor {

class FindWidget;
class ScintillaMinimap;
class ScintillaTextModel;
class StickyScrollWidget;
class ScintillaViewModel;

// 基于 Scintilla 内核（承载子控件 pimpl 封装在实现文件，公开头不暴露实现头/类型）的文本编辑器控件：
// 行号、折叠、缩进、Lua/Python 语法高亮，颜色随工作台主题切换。契约形状对齐其它 customEditor
// （save / dirty / 脏回调 / resource，见 ProtocolEditorProvider / PlotEditorProvider）。
// 公开头不暴露 Scintilla 实现头/类型；消息经 send() 转入内部承载控件。
// 对位基准 IActiveCodeEditor extends ICodeEditor：只直接继承 IActiveCodeEditor（它已含 ICodeEditor 面），
// 避免菱形继承导致 ICodeEditor 成为歧义基类。Q_INTERFACES 同声明两个接口，供 qobject_cast 取用。
class ScintillaEditorWidget final : public QWidget, public editor::IActiveCodeEditor
{
    Q_OBJECT
    Q_INTERFACES(nextpilot::plotscope::editor::ICodeEditor)
    Q_INTERFACES(nextpilot::plotscope::editor::IActiveCodeEditor)
public:
    ScintillaEditorWidget(nextpilot::plotscope::workbench::IThemeService *theme,
                          const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent = nullptr,
                          nextpilot::plotscope::workbench::ILanguageService *languages = nullptr,
                          nextpilot::plotscope::workbench::IConfigurationService *configuration = nullptr);
    ~ScintillaEditorWidget() override;

    // 对位 CodeEditorWidget.dispose（codeEditorWidget.ts）：编辑器存活期显式释放。
    // 宿主（EditorPart / 测试 fixture）必须在 delete 前调用：贡献 dispose 会经
    // ICodeEditor 契约回调本对象，进入析构后契约子对象虚表已回退，会落到纯虚槽
    // （pure virtual method called）。幂等。
    void dispose();

    // 注入 platform IFileService：外部变更监听改走契约 IFileService.watch/onDidFilesChange
    // （对位 VSCode TextFileEditor）。无 service 时回退自管 QFileSystemWatcher（独立测试构造）。
    void setFileService(nextpilot::plotscope::files::IFileService *service) override;

    // 编辑区右键（对位 VSCode codeEditorWidget.onContextMenu / contextMenuId=EditorContext）：
    // 组合根注入 handler，把正文右键交给工作台 IContextMenuService 按 EditorContext 弹菜单。
    // 未注入时回退 Scintilla 原生右键（兜底，等同旧 AbstractTextEditor 的行为）。
    void setContextMenuHandler(std::function<void(const QPoint &screenPos)> handler) override
    {
        m_contextMenuHandler = std::move(handler);
    }
    // 弹正文右键菜单（对位 VSCode contextmenu.ts:145 的 public showContextMenu(anchor)）：
    // contextMenuEvent 与命令层共用；给注入 handler 时置焦点并按 EditorContext 弹菜单。
    void showEditorContextMenu(const QPoint &screenPos);

    bool save();
    bool saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref);
    bool dirty() const;
    void setDirtyCallback(std::function<void(bool)> callback) override { m_dirtyCallback = std::move(callback); }
    // 内容变更回调（对位 ITextModel.onDidChangeContent）：每次文档修改都通知，
    // 与「脏状态只有翻转才通知」区分开——多视图同步靠它按次更新模型并重启防抖。
    void setContentChangedCallback(std::function<void()> callback) override
    {
        m_contentChangedCallback = std::move(callback);
    }
    // 选择/光标变化回调（对位 ICodeEditor.onDidChangeCursorSelection）：updateUi 时通知。
    void setSelectionChangedCallback(std::function<void()> callback)
    {
        m_selectionChangedCallback = std::move(callback);
    }
    const nextpilot::plotscope::workbench::IResourceEditorInput &resource() const { return m_ref; }

    // 转发 Scintilla 消息到内部承载控件（公开头不暴露 Scintilla 头/类型）。
    std::intptr_t send(unsigned int message, std::uintptr_t wParam = 0, std::intptr_t lParam = 0) const;
    // 文本视口控件（zoneWidget 等浮层按视口坐标定位）。
    QWidget *viewport() const;

    // ---- ICodeEditor 语义操作面（对位 editorBrowser.h 同名契约，实现见 .cpp）----
    // 每条能力把中性语义映射到承载内核消息（SCI_* 封在 .cpp，公开面不感知承载）。
    // DOM 节点对位（editorBrowser.ts:1325/容器节点）：本控件自身即编辑器 DOM 节点，
    // 容器节点为外层父 widget（装配层挂载点）。
    QWidget *getDomNode() override;
    QWidget *getContainerDomNode() override;
    // 文本读写。rangeText/textLength/replaceRange/lineStartPos/lineEndPos/
    // selectionRange/lineTexts/replaceLines 已收敛到 ITextModel，契约面不再暴露字节原语。
    int positionBefore(int pos) const override;
    int positionAfter(int pos) const override;
    QByteArray wholeText() const override;
    bool canUndo() const override;
    void undoText() override;
    // 整块编辑命令（行编辑命令已收敛到 executeEdits）。
    int wordStartPos(int pos, bool whitespace) const override;
    int wordEndPos(int pos, bool whitespace) const override;
    void deleteWordLeft() override;
    void deleteWordRight() override;
    void moveWord(bool wordEnd, bool extend, bool left) override;
    int moveWordPart(bool extend, bool left) override;
    void paraUp() override;
    void paraDown() override;
    void wordRight() override;
    void wordLeft() override;
    // 查找收敛到 ITextModel.findMatchesLineByLine（承载层 ScintillaTextModel 翻译 SCI 搜索）。
    // 滚动/像素定位。
    int firstVisibleLine() const override;
    void setFirstVisibleLine(int line1) override;
    QPoint positionPoint(int pos) const override;
    QPoint viewportOrigin() const override;
    int positionFromPointClose(int x, int y) const override;
    int lineHeightPx() const override;
    bool isLineVisible(int line0) const override;
    void ensureVisible(int line0) override;
    void ensureVisibleEnforcePolicy(int line0) override;
    // 折叠模型（对位 FoldingController.getFoldingModel）：承载层把 Scintilla fold-level
    // 序列翻译成 FoldingRegion 区间树，contrib 只认中性契约。
    editor::FoldingModel *getFoldingModel() override;
    // 折叠承载内部面（非契约）：marker 定义（首次取模型时一次），SCI 封在承载层。
    void defineFoldMarkersAndFlags();
    // ---- 让位视图（对位 ICodeEditor.changeViewZones / onDidChangeViewZones）----
    // 承载层把中性的 IViewZone 翻译成 SCI annotation：afterLineNumber→0 基行、
    // domNode(文本)/heightInLines(换行填充)→ANNOTATIONSETTEXT。对 contrib 只暴露契约，SCI 不外泄。
    void changeViewZones(const std::function<void(editor::IViewZoneChangeAccessor &)> &callback) override;
    std::unique_ptr<base::IDisposable> onDidChangeViewZones(std::function<void()> listener) override;

    // 承载内部 helper（非契约面）：由 changeViewZones 的 accessor 调用，把 zone 落成 annotation。
    // contrib 不得直接调用；契约上的 annotation 换皮方法已删除。
    void setAnnotationText(int line0, const QByteArray &text, int style);
    void clearAnnotationText(int line0);
    void clearAllAnnotations();
    void setAnnotationsVisible(bool visible);

    // ---- 输入/焦点/hover 契约事件（承载 signal 转发，供 contrib 订阅）----
    std::unique_ptr<base::IDisposable> onDidType(std::function<void(const QString &)> listener) override;
    std::unique_ptr<base::IDisposable> onDidFocusEditorText(std::function<void()> listener) override;
    std::unique_ptr<base::IDisposable> onDidBlurEditorText(std::function<void()> listener) override;
    std::unique_ptr<base::IDisposable> onDidHover(std::function<void(int x, int y)> listener) override;
    std::unique_ptr<base::IDisposable> onDidHoverEnd(std::function<void()> listener) override;
    std::unique_ptr<base::IDisposable>
    onMouseDown(std::function<void(const editor::IEditorMouseEvent &)> listener) override;

    // 模型/视图分离（对位 TextFileEditor 的 applyModelText / markSaved）：
    // 共享 EditorInput 承载文本，视图从模型载入、编辑回写模型。
    QByteArray content() override;                        // SCI_GETTEXT，含内嵌 \0
    void applyModelText(const QByteArray &text) override; // SCI_SETTEXT + 置保存点
    // 跨视图同步：以局部替换写文本，保留 undo 栈（对位 QTextCursor 局部替换）；
    // 返回替换前的 (anchor, position) 供调用方恢复选区。
    // 字节选区走中性 QPair<int,int>（anchor/position），对位多视图字节偏移同步。
    QPair<int, int> byteSelection() const override;
    void setByteSelection(QPair<int, int> sel) override;
    // Scintilla 字节位置 → 行列（1 基），对位基准 Position 换算。
    editor::core::Position lineColumnFromPosition(int position) const;
    // 行列（1 基）→ Scintilla 字节位置；列越界夹到该行行尾。
    int positionFromLineColumn(int lineNumber, int column) const override;
    void replaceContentPreservingUndo(const QByteArray &text) override;
    void markSaved() override;   // SCI_SETSAVEPOINT + 清脏
    void markUnsaved() override; // 崩溃恢复回填后呈现未保存态（对位基准 workingCopy.resolve 标脏）

    // 折行（对位 VSCode editor.action.toggleWordWrap）：切换自动折行并返回新状态。
    bool toggleWordWrap() override;
    bool isWordWrap() const;
    // 从焦点控件向上找所属的 Scintilla 编辑器（命令层用；focus 可能在内部控件）。
    static ScintillaEditorWidget *fromFocus(QWidget *focus);

    // minimap（对位 VSCode editor.minimap.enabled）：默认开。切换时同步右侧留白与重绘。
    void setMinimapEnabled(bool enabled);
    bool isMinimapEnabled() const;

    // 行号显示模式（对位 VSCode editor.lineNumbers：off/on/relative/interval）。
    // 配置服务缺失时保持 On；配置驱动与测试都经此入口，切模式后同步 margin 类型与文本。
    // 承载层内部接口（基准由 LineNumbersOverlay 的 _renderLineNumbers 直接持有，无公开 setter）：
    // 生效档位用 InternalEditorRenderLineNumbersOptions 承载（RenderLineNumbersType + renderFn）。
    void setRenderLineNumbers(editor::config::InternalEditorRenderLineNumbersOptions renderLineNumbers);
    const editor::config::InternalEditorRenderLineNumbersOptions &renderLineNumbers() const
    {
        return m_renderLineNumbers;
    }
    // 光标/行数变化后重绘行号文本（relative/interval 模式需要逐行刷新）。
    void refreshLineNumbers();

    // 括号对彩色化（对位 VSCode editor.bracketPairColorization.*）：
    // 配置驱动与测试共用入口，切开关后清理/重算 indicator 着色。
    void setBracketColorization(bool enabled, bool independentPool);
    bool isBracketColorizationEnabled() const;
    bool isBracketIndependentPool() const;
    // 内容变化后重算括号嵌套着色。
    void refreshBracketColorization();

    // sticky scroll（对位 VSCode editor.stickyScroll.*）：配置驱动与测试共用入口。
    void setStickyScroll(bool enabled, int maxLineCount);
    bool isStickyScrollEnabled() const;
    int stickyScrollMaxLineCount() const;
    // sticky 作用域模型（对位 editor.stickyScroll.defaultModel，默认 outlineModel）。
    void setStickyModel(const QString &model);
    QString stickyModel() const;
    // 视口滚动/内容变化后重算 sticky 作用域行。
    void refreshStickyScroll();

    // Code Lens（对位 VSCode editor.codeLens，默认开）：配置驱动与测试共用入口。
    // lens 数据来自真实 provider（本仓内置文档符号 provider），用 Scintilla annotation 渲染。
    void setCodeLens(bool enabled);
    bool isCodeLensEnabled() const;
    // 内容/语言变化后重算 lens annotation。
    void refreshCodeLens();

    // ---- ICodeEditor（对位 VSCode editorBrowser.ts ICodeEditor 的调试所需子集）----
    bool hasModel() const override;
    QString modelUri() const override;
    QByteArray modelValue() const override;
    int currentLine() const override;
    int currentColumn() const override;
    QList<int> selectedLines() const override;

    // ---- 状态栏数据面（对位 VSCode editorStatus.ts 的 6 项状态）----
    // 编辑器只发事件（statusChanged / statusMessage）并开放 ICodeEditor 读取面，
    // 取数与呈现归 workbench 侧编辑器状态贡献（对位 EditorStatusContribution）。

    // ICodeEditor 状态栏数据源与可写入面（对位 VSCode editorStatus.ts 6 项）。
    QString encoding() const override { return m_encoding; }
    QString eol() const override { return m_eol; }
    QString languageId() const override { return m_languageId; }
    int tabSize() const override { return m_tabSize; }
    bool insertSpaces() const override { return m_insertSpaces; }
    void setEncoding(const QString &encoding) override;
    void setEol(const QString &eol) override;
    void setLanguageId(const QString &languageId) override;
    void setIndentation(int tabSize, bool insertSpaces) override;
    void revealLine(int lineNumber, editor::ScrollType scrollType = editor::ScrollType::Immediate) override;
    void revealPosition(int lineNumber, int column) override;
    // IEditor.revealRangeInCenter(range, scrollType)：区间居中到视口。
    void revealRangeInCenter(const editor::core::Range &range, editor::ScrollType scrollType) override;
    // IEditor.focus()：焦点移入编辑区。
    void focus() override;
    // IEditor.saveViewState() / restoreViewState(state)：视口快照（选区 + 首可见行）。
    std::optional<editor::ICodeEditorViewState> saveViewState() override;
    void restoreViewState(const editor::ICodeEditorViewState &state) override;
    // ---- 编辑区标准命令的契约面（对位 IEditor / ICodeEditor / IViewModel）----
    // IEditor.getEditorType()：返回 EditorType::ICodeEditor，供 isCodeEditor/getCodeEditor 判别。
    QString getEditorType() const override;
    // ICodeEditor.getModel(): ITextModel | null。
    editor::ITextModel *getModel() const override;
    // IEditor.hasTextFocus()：文本区是否持键盘焦点（基准 clipboard 命令的前置守卫）。
    bool hasTextFocus() const override;
    // ICodeEditor.getSelection() / IEditor.setSelection(selection, source?)。
    editor::core::Selection getSelection() const override;
    void setSelection(const editor::core::Selection &selection, const QString &source = QString()) override;
    // ICodeEditor._getViewModel()：命令侧视图模型入口（SelectAll 等对位 CursorMoveCommands）。
    editor::IViewModel *_getViewModel() override;
    // ICodeEditor.trigger(source, handlerId, payload)：handlerId 取基准 Handler 值
    // （'cut' / 'paste' / 'type' …），payload 承载 Paste 的 {text}。
    void trigger(const QString &source, const QString &handlerId, const QVariant &payload = QVariant()) override;
    // 状态变化通知：刷新 cursor/状态栏（对位 editorStatus 监听 model 状态变更）。
    void notifyStatusChanged() override;
    // 对位 ICodeEditor.onDidChangeCursorPosition：光标位置变化的事件面，负载为事件时刻快照。
    std::unique_ptr<base::IDisposable>
    onDidChangeCursorPosition(std::function<void(const editor::ICursorPositionChangedEvent &)> listener) override;

    // ---- 模型与内容（对位 editorBrowser.ts:945 getValue / :951 setValue / :627 onDidChangeModelContent）----
    QString getValue() const override;
    void setValue(const QString &value) override;
    std::unique_ptr<base::IDisposable>
    onDidChangeModelContent(std::function<void(const editor::IModelContentChangedEvent &)> listener) override;

    // ---- 位置与选区（editorBrowser.ts:1290 getPosition / :1300 getSelections / :657 onDidChangeCursorSelection；
    //      editorCommon.ts:321 setPosition / :406 setSelections，ICodeEditor 继承面）----
    editor::core::Position getPosition() const override;
    void setPosition(const editor::core::Position &position, const QString &source = QString()) override;
    QList<editor::core::Selection> getSelections() const override;
    void setSelections(const QList<editor::core::Selection> &selections, const QString &source = QString()) override;
    std::unique_ptr<base::IDisposable>
    onDidChangeCursorSelection(std::function<void(const editor::ICursorSelectionChangedEvent &)> listener) override;

    // ---- 可见区与滚动（对位 editorBrowser.ts:961/965/975/979 四个像素读数、:1108 getVisibleRanges、:829 onDidScrollChange）----
    int getScrollWidth() const override;
    int getScrollLeft() const override;
    int getScrollHeight() const override;
    int getScrollTop() const override;
    QList<editor::core::Range> getVisibleRanges() const override;
    std::unique_ptr<base::IDisposable>
    onDidScrollChange(std::function<void(const editor::IScrollEvent &)> listener) override;

    // ---- 编辑与撤销（对位 editorBrowser.ts:1030 executeEdits / :1016 pushUndoStop / :1021 popUndoStop）----
    bool executeEdits(const QString &source, const QList<editor::core::ISingleEditOperation> &edits,
                      const std::optional<QList<editor::core::Selection>> &endCursorState = std::nullopt) override;
    bool pushUndoStop() override;
    bool popUndoStop() override;

    // ---- 装饰（对位 ICodeEditor 装饰面：editorBrowser.ts:672/1059/1064/1077/1343）----
    std::unique_ptr<base::IDisposable>
    onDidChangeModelDecorations(std::function<void(const editor::IModelDecorationsChangedEvent &)> listener) override;
    QList<editor::IModelDecoration> getLineDecorations(int lineNumber) const override;
    QList<editor::IModelDecoration> getDecorationsInRange(const editor::core::Range &range) const override;
    // ITextModel 装饰查询（IL43YG）的只读数据入口：返回当前装饰表全量快照，不改表、不重绘。
    // 装饰表本仓挂在编辑器承载层（基准挂在 ITextModel），故由 ScintillaTextModel 经此桥读取。
    QList<editor::IModelDecoration> getAllDecorationsForModel() const;
    QStringList deltaDecorations(const QStringList &oldDecorations,
                                 const QList<editor::IModelDeltaDecoration> &newDecorations) override;
    void changeDecorations(const std::function<void(editor::IModelDecorationsChangeAccessor &)> &callback) override;
    // 对位 codeEditorWidget.ts:1330 createDecorationsCollection(decorations?)：返回一批装饰的句柄。
    // 返回类型对位基准具体类 EditorDecorationsCollection（声明在本头，实现见 .cpp）。
    // 基准该方法只声明在具体类 CodeEditorWidget 上（ICodeEditor 无此成员），故此处不加 override。
    std::unique_ptr<editor::IEditorDecorationsCollection>
    createDecorationsCollection(const QList<editor::IModelDeltaDecoration> &decorations = {});

    // ---- 选项面（对位 editorBrowser.ts:647/905/910/915，updateOptions 承 editorCommon.ts:250）----
    std::unique_ptr<base::IDisposable>
    onDidChangeConfiguration(std::function<void(const editor::config::ConfigurationChangedEvent &)> listener) override;
    const editor::config::IComputedEditorOptions &getOptions() const override;
    std::any getOption(editor::config::EditorOption id) const override;
    editor::config::IEditorOptions getRawOptions() const override;
    void updateOptions(const editor::config::IEditorOptions &newOptions) override;

    // ---- 滚动/布局面（对位 editorBrowser.ts:819/992/1102）----
    std::unique_ptr<base::IDisposable>
    onDidLayoutChange(std::function<void(const editor::config::EditorLayoutInfo &)> listener) override;
    void setScrollLeft(int newScrollLeft, editor::ScrollType scrollType) override;
    void setScrollTop(int newScrollTop, editor::ScrollType scrollType) override;
    void setScrollPosition(const editor::INewScrollPosition &position, editor::ScrollType scrollType) override;
    editor::config::EditorLayoutInfo getLayoutInfo() const override;

    // ---- 调试视图（对位 VSCode BreakpointEditorContribution / current-line decoration）----
    // 断点状态归 DebugModel，装饰的增删归 workbench 侧 BreakpointEditorContribution（经
    // createDecorationsCollection 投放 glyphMarginClassName / className 装饰）。
    // 编辑器只声明 glyph margin 栏位编号、对外发 margin 点击信号（marginClickedAt）；
    // class → 内核 marker 编号的映射是承载层细节，不对外暴露。
    static constexpr int kGlyphMargin = 2; // 对位 GlyphMarginLane：行号(0) / 折叠(1) 之后

    // 查找/替换（对位 VSCode FindController）：flags 为 SCFIND_* 组合（大小写/全词/正则）。
    // find 命中后选中并返回 true；循环查找（到底从头续查）。
    // scopeStart/scopeEnd 对位基准 FindState.searchScope（"在选中内容中查找"）：
    // 有效时把搜索限定在 [scopeStart, scopeEnd) 字节区间，回绕也只在该区间内；
    // 默认 -1/-1 表示全文搜索。
    bool find(const QString &query, bool previous, int flags, int scopeStart = -1, int scopeEnd = -1);
    bool replaceSelection(const QString &replacement);
    int replaceAll(const QString &query, const QString &replacement, int flags, int scopeStart = -1, int scopeEnd = -1);
    int matchesCount(const QString &query, int flags, int scopeStart = -1, int scopeEnd = -1) const;
    // ICodeEditor 查找契约面（对位 FindController 的 model.findMatches / replace）：
    // 收中性 FindOptions，内部换算承载 flags 后复用上面的承载实现。
    bool findText(const QString &query, bool previous, bool matchCase, bool wholeWord, bool isRegex,
                  int scopeStart = -1, int scopeEnd = -1) override;
    bool replaceSelectionText(const QString &replacement) override;
    int replaceAllText(const QString &query, const QString &replacement, bool matchCase, bool wholeWord, bool isRegex,
                       int scopeStart = -1, int scopeEnd = -1) override;
    int matchesCountText(const QString &query, bool matchCase, bool wholeWord, bool isRegex, int scopeStart = -1,
                         int scopeEnd = -1) const override;
    QString selectedText() const;
    // 显示查找浮层（初始查询取当前选区），withReplace 展开替换行（对位 ICodeEditor.revealFind）。
    void revealFind(bool withReplace) override;

    // 对位 ICodeEditor.getContribution（codeEditorWidget.ts:1086）：按 id 取编辑器贡献。
    // 延迟实例化策略的贡献在此强制创建（对位基准 _instantiateById 语义）。
    editor::IEditorContribution *getContribution(const QString &id) override;

    // outline 符号模型服务（对位 IOutlineModelService 注入）：stickyScroll 贡献的工厂
    // 经此取用（语言差异：基准服务经 DI 装饰器注入，本仓由编辑器暴露访问器承载）。
    editor::OutlineModelService *outlineModelService() override { return &m_outlineService; }

signals:
    // 断点栏（kBreakpointMargin）点击：line0 为 0 基行号。对位基准 glyph margin 的 onMouseDown，
    // 订阅者（BreakpointEditorContribution）据此增删断点。
    void marginClickedAt(int margin, int line0);
    // 状态数据变化（对位 editorStatus.ts 监听 model 状态变更后刷新状态栏）。
    void statusChanged();
    // 编辑器消息面（对位 IStatusbarService.flash 的数据来源）：文件外部变更一类提示。
    void statusMessage(const QString &text);
    // ---- 输入/焦点/悬停宿主通知面（由内部承载转发，公开面不暴露实现基类）----
    void charAdded(int ch);
    void updateUi();
    void focusChanged(bool focused);
    void dwellStart(int x, int y);
    void dwellEnd(int x, int y);

    // 光标/选区变化（对位 ICodeEditor.onDidChangeCursorSelection 的宿主通知面）。
    // 载体差异：Scintilla 的 SCN_UPDATEUI 由 idle 定时器派发，且可编程改选区（SCI_SETSEL）
    // 并不 arm idler——只靠 updateUi 通知会漏发/迟发；故 setSelection 与 updateUi 两路
    // 都发本信号，订阅方按「当前态与上次记录态是否相等」幂等处理重复通知。
    void selectionChanged();

    // 文档内容变化（对位 ICodeEditor.onDidChangeModelContent 的宿主通知面）：
    // 每次 SCN_MODIFIED 之后发一次，不区分脏状态是否翻转。
    void contentChanged();
    // 可视区首行变化（对位 ICodeEditor.onDidScrollChange 的宿主通知面）：
    // 只在首可见行真的变化时发，避免 SCN_UPDATEUI 的高频重复。
    void scrolled();
    // 让位区变化（对位 ICodeEditor.onDidChangeViewZones 的宿主通知面）：
    // changeViewZones 增删落地后发一次。
    void viewZonesChanged();
    // 装饰集合变化（对位 ICodeEditor.onDidChangeModelDecorations 的宿主通知面）：
    // deltaDecorations / changeDecorations 落地后发一次。
    void decorationsChanged();
    // 选项变化（对位 ICodeEditor.onDidChangeConfiguration 的宿主通知面）：
    // updateOptions 落地后发一次。
    void configurationChanged();
    // 布局变化（对位 ICodeEditor.onDidLayoutChange 的宿主通知面）：
    // 尺寸/行高随 resizeEvent 变化后发一次。
    void layoutChanged();

    // ---- 契约事件负载面（对位基准 Event<T> 的 fire(e)）----
    // 下列 signal 与上面的无参宿主通知面并列，专门用于 ICodeEditor.onDid* 契约订阅转发
    // 「事件时刻快照」。emit 点就地构造 payload，订阅 lambda 只做转发，不在回调里回读
    // getter（对位 IL42CQ ⑦第7条）。宿主无参 signal 保留给 cursorUndo / editorPart 等
    // 既有直连订阅，二者负载口径分离、互不干扰。
    void cursorPositionEvent(const editor::ICursorPositionChangedEvent &event);
    void modelContentEvent(const editor::IModelContentChangedEvent &event);
    void cursorSelectionEvent(const editor::ICursorSelectionChangedEvent &event);
    void scrollEvent(const editor::IScrollEvent &event);
    void layoutEvent(const editor::config::EditorLayoutInfo &info);
    void decorationsEvent(const editor::IModelDecorationsChangedEvent &event);
    void configurationEvent(const editor::config::ConfigurationChangedEvent &event);

protected:
    // 焦点进入时把本编辑器的 readOnly 刷进 editorReadonly 上下文键（对位基准每编辑器一份 scoped 键服务）。
    void focusInEvent(QFocusEvent *event) override;
    // 跟随控件尺寸重排 minimap 几何与 Scintilla 右侧留白。
    void resizeEvent(QResizeEvent *event) override;
    // 对位 VSCode editor.onContextMenu：正文右键交给注入的 handler 弹 EditorContext 菜单。
    void contextMenuEvent(QContextMenuEvent *event) override;
    // 对位 VSCode editor.autoClosingBrackets 的 surround 分支：选区非空时输入开括号，
    // 用括号把选区包起来（内核先收到的按键会吃掉选区，故在按键层拦截）。
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    // 内部承载控件（pimpl 子控件，事件钩子回指宿主）；定义见实现文件。
    class ScintillaEditFace;
    ScintillaEditFace *m_scintilla = nullptr;

    // 把本编辑器的 readOnly 写进 editorReadonly 上下文键（对位 codeEditorWidget.ts:2266
    // `this._editorReadonly.set(options.get(EditorOption.readOnly))`）。
    void syncEditorReadonlyKey();
    // 输入事件先走宿主钩子（TabFocus / surround 括号 / 工作台右键菜单），未消费再交内部承载。
    bool handleEditorKeyPress(QKeyEvent *event);
    bool handleEditorContextMenu(QContextMenuEvent *event);

    // 首可见行（0 基）：onDidScrollChange 的自上次记录，用于只在真正滚动时发 scrolled。
    int m_lastFirstVisibleLine = -1;

    // ---- 选项承载（对位 ICodeEditor 选项面委托 IEditorConfiguration.options）----
    // 载体差异：基准由 IEditorConfiguration 统一计算并缓存 IComputedEditorOptions；
    // 本仓 Scintilla 以轻量快照承载，get(id) 按 EditorOption 枚举键取生效值。
    class ComputedOptionsSnapshot final : public editor::config::IComputedEditorOptions
    {
    public:
        std::any get(std::any id) const override
        {
            if (id.type() == typeid(editor::config::EditorOption))
            {
                const int key = static_cast<int>(std::any_cast<editor::config::EditorOption>(id));
                const auto it = m_values.constFind(key);
                if (it != m_values.constEnd())
                    return it.value();
            }
            return {};
        }
        void set(editor::config::EditorOption id, std::any value)
        {
            m_values.insert(static_cast<int>(id), std::move(value));
        }

    private:
        QHash<int, std::any> m_values;
    };
    editor::config::IEditorOptions m_rawOptions;
    ComputedOptionsSnapshot m_computedOptions;

    // ---- 装饰承载（对位 ICodeEditor 装饰面）----
    // 载体差异：基准装饰挂在 ITextModel 并由各 contribution 下推多槽位 indicator；本仓
    // 以单张 id→装饰表承载增删查，可见高亮统一用独立 indicator 槽位（避开 contrib 占用
    // 的 0-12 槽），查询从表反查。装饰的业务语义仍归贡献侧。
    static constexpr int kDecorationIndicator = 13;
    struct HeldDecoration
    {
        editor::core::Range range;
        editor::IModelDecorationOptions options;
        QString ownerId;
    };
    QHash<QString, HeldDecoration> m_decorations;
    int m_nextDecorationId = 1;
    // 批次内累积「本次增删影响了哪些面」（对位 textModelEvents.IModelDecorationsChangedEvent）：
    // changeDecorations 整批只发一次，故逐条增删只累加标志、不各自发事件。
    editor::IModelDecorationsChangedEvent m_decorationEventAccum{false, false, false, false};
    void applyDecorationHighlight(const QString &id, const editor::core::Range &range, bool add);
    // 装饰增删的实际落表；emitSignal=false 供 changeDecorations 批量内复用，收敛为一次事件。
    QStringList applyDelta(const QStringList &oldDecorations,
                           const QList<editor::IModelDeltaDecoration> &newDecorations, bool emitSignal);
    // 构造并发出 cursorSelectionEvent 负载（对位基准 fire(e)，e.oldSelections 为变化前快照）。
    // selectionChanged 的两路 emit（updateUi / setSelection）都走这里，保证 old 快照口径一致。
    void emitCursorSelectionEvent();
    FindWidget *findWidget(bool create);
    // minimap 懒创建 + 几何同步；enabled=false 时隐藏并收回右侧留白。
    void syncMinimap();
    // 读 editor.minimap.* 配置并应用（对位 VSCode IEditorMinimapOptions）。
    void applyMinimapConfig();
    // 读 editor.lineNumbers 配置并应用（对位 VSCode EditorRenderLineNumbersOption）。
    void applyLineNumbersConfig();
    // 读 editor.bracketPairColorization.* 配置并应用（对位 VSCode IEditorBracketPairColorizationOptions）。
    void applyBracketColorizationConfig();
    // 初始化括号着色 indicator 样式与 6 色池（对位 editorBracketHighlightingForeground1..6，
    // 对位基准 registerThemingParticipant 的主题参与侧）。
    void setupBracketIndicators();

    void applyTheme();
    // firstLine 参与语言判定的第四级（content sniffing）：由调用方从已装载内容取首行，
    // 语言服务按 files.associations → 路径关联 → firstLine → plaintext 裁决。
    void configureLexer(const QString &firstLine);
    void onMarginClicked(int position, int modifiers, int margin);
    void onCharAdded(int ch);
    // 对位 VSCode autoClosingBrackets：返回 true 表示已消费该按键（包裹选区）。
    bool handleSurroundKeystroke(QKeyEvent *event);
    void onUpdateUi();
    void updateCursorStatus();
    void onFileChanged(const QString &path);
    // 安装外部变更监听：有 IFileService 走契约 watch + onDidFilesChange，否则自管 QFileSystemWatcher。
    void installFileWatch();
    // 重挂文件监听：oldPath 非空时先移除旧路径（另存为换目标），再加新路径。
    void rewatchFile(const QString &path, const QString &oldPath = QString());
    void markDirty(bool dirty);
    bool writeTo(const QString &path);

    nextpilot::plotscope::workbench::IResourceEditorInput m_ref;
    // 文档模型 / 视图模型（对位 ICodeEditor.getModel / _getViewModel 的承载）：
    // 文本、撤销栈、光标真值都在 Scintilla 内核，这两个对象只做契约转发。
    std::unique_ptr<ScintillaTextModel> m_textModel;
    std::unique_ptr<ScintillaViewModel> m_viewModel;
    nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    // 当前 languageId（由 ILanguageService 判定，对位 VSCode editor 的 languageId）。
    QString m_languageId;
    // 状态栏编辑器项状态（对位 ITextModel.getEncoding/getEOL/getOptions）：真实承载并可切换。
    QString m_encoding = QStringLiteral("UTF-8");
    QString m_eol = QStringLiteral("\n");
    int m_tabSize = 4;
    bool m_insertSpaces = true;
    // 语言判定面；空时按纯文本显示（不装 lexer，也不自猜后缀）。
    nextpilot::plotscope::workbench::ILanguageService *m_languages = nullptr;
    QMetaObject::Connection m_themeConnection;
    bool m_dirty = false;
    std::function<void(bool)> m_dirtyCallback;
    std::function<void()> m_contentChangedCallback;
    std::function<void()> m_selectionChangedCallback;
    // 选区事件负载的「上一次发出的选区快照」（对位基准 ICursorSelectionChangedEvent.oldSelections）：
    // 每次构造 cursorSelectionEvent 前取本快照作 old，再把当前选区写入，保证负载是事件时刻快照。
    QVector<editor::core::Selection> m_lastEmittedSelections;
    // 装载/同步写入期间置位：抑制内容变更回调（模型 → 视图单向镜像）。
    bool m_internalUpdate = false;
    QPointer<FindWidget> m_findWidget;

    // ---- 让位视图承载（对位 IViewZoneChangeAccessor）----
    // zone id → 记录：afterLineNumber(1 基) 与注入的 annotation 文本/样式，供 removeZone/layoutZone 复现。
    // 承载差异：VSCode view zone 为独立 DOM 区；Scintilla 以 annotation 行承载，单行单值口径与原
    // codelens/zoneWidget 完全一致，行为不回退。
    struct ViewZoneRecord
    {
        int afterLineNumber = 0;
        QByteArray text;
        int style = 0;
    };
    QHash<QString, ViewZoneRecord> m_viewZones;
    int m_nextViewZoneId = 1;
    bool m_viewZonesVisible = false;
    class ViewZoneAccessor; // 定义见实现文件：转发 add/remove/layout 到宿主 helper

    // 折叠模型（对位 FoldingController 内部 FoldingModel；实现定义在 .cpp）。
    std::unique_ptr<editor::FoldingModel> m_foldingModel;
    QString addViewZone(const editor::IViewZone &zone);
    void removeViewZone(const QString &id);
    void layoutViewZone(const QString &id);
    void fireViewZonesChanged();
    // minimap（右侧缩略图）：默认启用，懒创建。QPointer 随父子析构自动失效。
    QPointer<ScintillaMinimap> m_minimap;
    bool m_minimapEnabled = true;
    // editor.minimap.* 配置镜像（对位 IEditorMinimapOptions）：懒创建时推给 minimap。
    bool m_minimapRenderCharacters = true;
    bool m_minimapSliderMouseOver = true;
    int m_minimapMaxColumn = 120;
    // 行号显示模式（对位 VSCode editor.lineNumbers，默认 on）。relative/interval 用 margin text 自绘。
    editor::config::InternalEditorRenderLineNumbersOptions m_renderLineNumbers;
    // glyph margin 渲染（对位 viewParts/glyphMargin）：装饰的 glyphMarginClassName → 内核 marker 编号。
    // 基准用 CSS 类 + codicon 字体画图元；本仓无字体，承载层按类名分配 marker 并定图元（载体差异）。
    // 首个可用 marker 编号；0/1 保留给承载层自身（断点圆点 / 暂停行箭头）。
    static constexpr int kFirstDecorationMarker = 2;
    QHash<QString, int> m_glyphMarginMarkers;
    int m_nextGlyphMarginMarker = kFirstDecorationMarker;
    // 整行背景渲染：装饰 className → SC_MARK_BACKGROUND marker 编号（同 marker 用 sets back 定底色）。
    QHash<QString, int> m_wholeLineMarkers;
    // 按 glyphMarginClassName 增删 glyph margin 图元（class 为空则什么都不做）。
    void applyGlyphMarginDecoration(const editor::IModelDecorationOptions &options, const editor::core::Range &range,
                                    bool add);
    // 按 className 增删整行背景（对位 view-overlays 里 `.debug-top-stack-frame-line` 之类类名底色）。
    // 载体差异：基准类名→CSS 变量→主题色，本仓无样式层，按「类名→主题 token」映射表取色。
    void applyWholeLineDecoration(const editor::IModelDecorationOptions &options, const editor::core::Range &range,
                                  bool add);
    // className 对应的整行背景主题 token；未登记类名回空（不画底色）。
    static QString wholeLineColorToken(const QString &className);
    // 括号对彩色化配置（对位 VSCode editor.bracketPairColorization.*）：状态归
    // ColorizedBracketPairsDecorationProvider（模型层），此处只留主题取到的有效色池
    // （对位基准 colorizedBracketPairsDecorationProvider.ts:118-125）：从主题的
    // foreground1..6 取色后过滤透明色，按 level % size 取色；错误色走独立 indicator。
    QVector<QColor> m_bracketColors;
    // 符号模型服务（对位 IOutlineModelService）：@ 与面包屑共用的符号源，缓存键为 uri。
    ::nextpilot::plotscope::editor::OutlineModelService m_outlineService;
    // 配置服务（对位 VSCode IConfigurationService）：读 editor.minimap.* 设置。
    nextpilot::plotscope::workbench::IConfigurationService *m_configuration = nullptr;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_configSubscription;
    nextpilot::plotscope::files::IFileService *m_fileService = nullptr;
    // 编辑区右键落点（组合根注入：按 EditorContext 弹菜单；空则回退原生右键）。
    std::function<void(const QPoint &screenPos)> m_contextMenuHandler;
    // 契约 watch 句柄：watch(path) 的撤销句柄 + onDidFilesChange 的订阅句柄。
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_fileWatchHandle;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_fileChangeSubscription;
    // 无 IFileService 时回退的自管 watcher（独立测试构造）。
    QPointer<QFileSystemWatcher> m_fileWatcher;
    // 自保存写盘也会触发 fileChanged（异步）。Windows 上多次写盘常被 QFileSystemWatcher
    // 合并成一次通知，纯时间窗会把随后的真实外部变更一并吞掉（CI 实测 flaky）。
    // 改为内容比对：记录上次已知内容，通知到达时内容未变视为自写/重复通知，
    // 内容已变才提示外部变更；既不受通知延迟影响，也能自愈 watcher 重挂。
    QByteArray m_knownContent;
    bool m_hasKnownContent = false;

    // 编辑器贡献装配（对位基准 CodeEditorContributions，codeEditorContributions.ts:14；
    // 各控制器路径/类名逐字对位基准，逐字对位编辑器对位表）：
    std::unique_ptr<nextpilot::plotscope::editor::CodeEditorContributions> m_contributions;
    // 显式释放已执行（幂等判据，对位 CodeEditorWidget.dispose 的 _isDisposed 语义）。
    bool m_disposed = false;
    nextpilot::plotscope::editor::FoldingController *m_foldingController = nullptr;
    nextpilot::plotscope::editor::CodeLensContribution *m_codeLensContribution = nullptr;
    nextpilot::plotscope::editor::StickyScrollController *m_stickyController = nullptr;
    nextpilot::plotscope::editor::ColorizedBracketPairsDecorationProvider *m_bracketColorizationProvider = nullptr;
};

} // namespace nextpilot::plotscope::scintillaeditor

#pragma once

#include "platform/editor/common/editor.h"
#include "editor/browser/editorBrowser.h"
#include "base/common/lifecycle.h"

#include "ScintillaEditBase.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsImpl.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "editor/contrib/codelens/browser/codelens.h"
#include "lineNumberFormat.h"

#include <QColor>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QMetaObject>
#include <QVector>
#include <QPoint>
#include <QPointer>
#include <QSet>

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

// 基于 ScintillaEditBase（本身即 QAbstractScrollArea）的文本编辑器控件：行号、折叠、
// 缩进、Lua/Python 语法高亮，颜色随工作台主题切换。契约形状对齐其它 customEditor
// （save / dirty / 脏回调 / resource，见 ProtocolEditorProvider / PlotEditorProvider）。
// 直接继承 ScintillaEditBase，不多包一层 QWidget。
// 对位基准 IActiveCodeEditor extends ICodeEditor：只直接继承 IActiveCodeEditor（它已含 ICodeEditor 面），
// 避免菱形继承导致 ICodeEditor 成为歧义基类。Q_INTERFACES 同声明两个接口，供 qobject_cast 取用。
class ScintillaEditorWidget final : public ScintillaEditBase, public editor::IActiveCodeEditor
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

    // 注入 platform IFileService：外部变更监听改走契约 IFileService.watch/onDidFilesChange
    // （对位 VSCode TextFileEditor）。无 service 时回退自管 QFileSystemWatcher（独立测试构造）。
    void setFileService(nextpilot::plotscope::files::IFileService *service);

    // 编辑区右键（对位 VSCode codeEditorWidget.onContextMenu / contextMenuId=EditorContext）：
    // 组合根注入 handler，把正文右键交给工作台 IContextMenuService 按 EditorContext 弹菜单。
    // 未注入时回退 Scintilla 原生右键（兜底，等同旧 AbstractTextEditor 的行为）。
    void setContextMenuHandler(std::function<void(const QPoint &screenPos)> handler)
    {
        m_contextMenuHandler = std::move(handler);
    }
    // 弹正文右键菜单（对位 VSCode contextmenu.ts:145 的 public showContextMenu(anchor)）：
    // contextMenuEvent 与命令层共用；给注入 handler 时置焦点并按 EditorContext 弹菜单。
    void showEditorContextMenu(const QPoint &screenPos);

    bool save();
    bool saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref);
    bool dirty() const;
    void setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }
    // 内容变更回调（对位 ITextModel.onDidChangeContent）：每次文档修改都通知，
    // 与「脏状态只有翻转才通知」区分开——多视图同步靠它按次更新模型并重启防抖。
    void setContentChangedCallback(std::function<void()> callback) { m_contentChangedCallback = std::move(callback); }
    // 选择/光标变化回调（对位 ICodeEditor.onDidChangeCursorSelection）：updateUi 时通知。
    void setSelectionChangedCallback(std::function<void()> callback)
    {
        m_selectionChangedCallback = std::move(callback);
    }
    const nextpilot::plotscope::workbench::IResourceEditorInput &resource() const { return m_ref; }

    // 模型/视图分离（对位 TextFileEditor 的 applyModelText / markSaved）：
    // 共享 EditorInput 承载文本，视图从模型载入、编辑回写模型。
    QByteArray content();                        // SCI_GETTEXT，含内嵌 \0
    void applyModelText(const QByteArray &text); // SCI_SETTEXT + 置保存点
    // 跨视图同步：以局部替换写文本，保留 undo 栈（对位 QTextCursor 局部替换）；
    // 返回替换前的 (anchor, position) 供调用方恢复选区。
    // 命名 ByteSelection：本结构是 Scintilla 的字节位置对，不是基准 core/selection.ts 的
    // Selection（行列四元）。基准名 getSelection()/setSelection() 专供 ICodeEditor 契约，
    // 两者不共用名字，避免把字节偏移误当行列。
    struct ByteSelection
    {
        Scintilla::Position anchor = 0;
        Scintilla::Position position = 0;
    };
    ByteSelection byteSelection() const;
    void setByteSelection(ByteSelection sel);
    // Scintilla 字节位置 → 行列（1 基），对位基准 Position 换算。
    editor::core::Position lineColumnFromPosition(Scintilla::Position position) const;
    // 行列（1 基）→ Scintilla 字节位置；列越界夹到该行行尾。
    Scintilla::Position positionFromLineColumn(int lineNumber, int column) const;
    void replaceContentPreservingUndo(const QByteArray &text);
    void markSaved();   // SCI_SETSAVEPOINT + 清脏
    void markUnsaved(); // 崩溃恢复回填后呈现未保存态（对位基准 workingCopy.resolve 标脏）

    // 折行（对位 VSCode editor.action.toggleWordWrap）：切换自动折行并返回新状态。
    bool toggleWordWrap();
    bool isWordWrap() const;
    // 从焦点控件向上找所属的 Scintilla 编辑器（命令层用；focus 可能在内部控件）。
    static ScintillaEditorWidget *fromFocus(QWidget *focus);

    // minimap（对位 VSCode editor.minimap.enabled）：默认开。切换时同步右侧留白与重绘。
    void setMinimapEnabled(bool enabled);
    bool isMinimapEnabled() const;

    // 行号显示模式（对位 VSCode editor.lineNumbers：off/on/relative/interval）。
    // 配置服务缺失时保持 On；配置驱动与测试都经此入口，切模式后同步 margin 类型与文本。
    void setLineNumberMode(LineNumberMode mode);
    LineNumberMode lineNumberMode() const { return m_lineNumberMode; }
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
    void notifyStatusChanged();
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

    // ---- 可见区与滚动（对位 editorBrowser.ts:979 getScrollTop / :1108 getVisibleRanges / :829 onDidScrollChange）----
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
    void setScrollPosition(const editor::INewScrollPosition &position, editor::ScrollType scrollType) override;
    editor::config::EditorLayoutInfo getLayoutInfo() const override;

    // ---- 调试视图（对位 VSCode BreakpointEditorContribution / current-line decoration）----
    // 断点状态归 DebugModel，装饰的绘制/增删归 workbench 侧 BreakpointEditorContribution：
    // 编辑器只声明断点栏与 marker 编号、对外发 margin 点击信号（marginClickedAt）。
    static constexpr int kBreakpointMargin = 2; // 行号(0) / 折叠(1) 之后
    static constexpr int kBreakpointMarker = 0; // SC_MARK_CIRCLE
    static constexpr int kDebugLineMarker = 1;  // SC_MARK_ARROW

    // 查找/替换（对位 VSCode FindController）：flags 为 SCFIND_* 组合（大小写/全词/正则）。
    // find 命中后选中并返回 true；循环查找（到底从头续查）。
    // scopeStart/scopeEnd 对位基准 FindState.searchScope（"在选中内容中查找"）：
    // 有效时把搜索限定在 [scopeStart, scopeEnd) 字节区间，回绕也只在该区间内；
    // 默认 -1/-1 表示全文搜索。
    bool find(const QString &query, bool previous, int flags, int scopeStart = -1, int scopeEnd = -1);
    bool replaceSelection(const QString &replacement);
    int replaceAll(const QString &query, const QString &replacement, int flags, int scopeStart = -1, int scopeEnd = -1);
    int matchesCount(const QString &query, int flags, int scopeStart = -1, int scopeEnd = -1) const;
    QString selectedText() const;
    // 显示查找浮层（初始查询取当前选区），withReplace 展开替换行。
    void revealFind(bool withReplace);

    // 对位 ICodeEditor.getContribution（codeEditorWidget.ts:1086）：按 id 取编辑器贡献。
    // 延迟实例化策略的贡献在此强制创建（对位基准 _instantiateById 语义）。
    editor::IEditorContribution *getContribution(const QString &id);

    // outline 符号模型服务（对位 IOutlineModelService 注入）：stickyScroll 贡献的工厂
    // 经此取用（语言差异：基准服务经 DI 装饰器注入，本仓由编辑器暴露访问器承载）。
    editor::OutlineModelService *outlineModelService() { return &m_outlineService; }

signals:
    // 断点栏（kBreakpointMargin）点击：line0 为 0 基行号。对位基准 glyph margin 的 onMouseDown，
    // 订阅者（BreakpointEditorContribution）据此增删断点。
    void marginClickedAt(int margin, int line0);
    // 状态数据变化（对位 editorStatus.ts 监听 model 状态变更后刷新状态栏）。
    void statusChanged();
    // 编辑器消息面（对位 IStatusbarService.flash 的数据来源）：文件外部变更一类提示。
    void statusMessage(const QString &text);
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
    // 跟随控件尺寸重排 minimap 几何与 Scintilla 右侧留白。
    void resizeEvent(QResizeEvent *event) override;
    // 对位 CodeEditorContributions.onAfterFirstRender（codeEditorContributions.ts:58-61）：
    // 首次渲染后实例化 AfterFirstRender 档贡献。
    void paintEvent(QPaintEvent *event) override;
    // 对位 VSCode editor.onContextMenu：正文右键交给注入的 handler 弹 EditorContext 菜单。
    void contextMenuEvent(QContextMenuEvent *event) override;
    // 对位 VSCode editor.autoClosingBrackets 的 surround 分支：选区非空时输入开括号，
    // 用括号把选区包起来（内核先收到的按键会吃掉选区，故在按键层拦截）。
    void keyPressEvent(QKeyEvent *event) override;

private:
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
    void onMarginClicked(Scintilla::Position position, Scintilla::KeyMod modifiers, int margin);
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
    // minimap（右侧缩略图）：默认启用，懒创建。QPointer 随父子析构自动失效。
    QPointer<ScintillaMinimap> m_minimap;
    bool m_minimapEnabled = true;
    // editor.minimap.* 配置镜像（对位 IEditorMinimapOptions）：懒创建时推给 minimap。
    bool m_minimapRenderCharacters = true;
    bool m_minimapSliderMouseOver = true;
    int m_minimapMaxColumn = 120;
    // 行号显示模式（对位 VSCode editor.lineNumbers，默认 on）。relative/interval 用 margin text 自绘。
    LineNumberMode m_lineNumberMode = LineNumberMode::On;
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
    nextpilot::plotscope::editor::FoldingController *m_foldingController = nullptr;
    nextpilot::plotscope::editor::CodeLensContribution *m_codeLensContribution = nullptr;
    nextpilot::plotscope::editor::StickyScrollController *m_stickyController = nullptr;
    nextpilot::plotscope::editor::ColorizedBracketPairsDecorationProvider *m_bracketColorizationProvider = nullptr;
};

} // namespace nextpilot::plotscope::scintillaeditor

#pragma once

#include "workbench/common/editor/editorInput.h"
#include "workbench/services/editor/common/codeEditor.h"
#include "base/common/lifecycle.h"

#include "ScintillaEditBase.h"
#include "workbench/browser/parts/editor/breadcrumbsModel.h"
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

class QFileSystemWatcher;

namespace nextpilot::plotscope::workbench {
class ILanguageService;
class IThemeService;
class IStatusbarService;
class IDebugService;
class DebugModel;
class IConfigurationService;
class BreakpointEditorContribution;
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

class BreadcrumbsWidget;
class FindWidget;
class ScintillaMinimap;
class ScintillaTextModel;
class StickyScrollWidget;
class ScintillaViewModel;

// 基于 ScintillaEditBase（本身即 QAbstractScrollArea）的文本编辑器控件：行号、折叠、
// 缩进、Lua/Python 语法高亮，颜色随工作台主题切换。契约形状对齐其它 customEditor
// （save / dirty / 脏回调 / resource，见 ProtocolEditorProvider / PlotEditorProvider）。
// 直接继承 ScintillaEditBase，不多包一层 QWidget。
class ScintillaEditorWidget final : public ScintillaEditBase, public workbench::ICodeEditor
{
    Q_OBJECT
    Q_INTERFACES(nextpilot::plotscope::workbench::ICodeEditor)
public:
    ScintillaEditorWidget(nextpilot::plotscope::workbench::IThemeService *theme,
                          const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent = nullptr,
                          nextpilot::plotscope::workbench::IStatusbarService *statusbar = nullptr,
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
    // 面包屑 useQuickPick=true 时走 quickAccess：由装配层注入，handler 收到符号名列表与选中回调。
    // 未注入时回退树形 picker。
    void setBreadcrumbQuickPickHandler(std::function<void(const QStringList &, std::function<void(int)>)> handler)
    {
        m_breadcrumbQuickPickHandler = std::move(handler);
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

    // 面包屑（对位 VSCode breadcrumbs.enabled / breadcrumbs.symbolSortOrder）：配置驱动与测试共用入口。
    // symbolSortOrder 只影响 picker 弹层内的符号排序；顶部路径链恒为位置序。
    void setBreadcrumbs(bool enabled, const QString &symbolSortOrder);
    bool isBreadcrumbsEnabled() const { return m_breadcrumbsEnabled; }
    QString breadcrumbSortOrder() const { return m_breadcrumbSortOrder; }
    // 面包屑扩展配置读写（对位 VSCode breadcrumbs.*）：测试共用入口。
    void setBreadcrumbIcons(bool on) { m_breadcrumbIcons = on; }
    bool breadcrumbIcons() const { return m_breadcrumbIcons; }
    void setBreadcrumbUseQuickPick(bool on) { m_breadcrumbUseQuickPick = on; }
    bool breadcrumbUseQuickPick() const { return m_breadcrumbUseQuickPick; }
    void setBreadcrumbKindVisible(const QString &configName, bool visible)
    {
        m_breadcrumbKindConfig.insert(configName, visible);
    }
    bool breadcrumbKindVisible(const QString &configName) const
    {
        return m_breadcrumbKindConfig.value(configName, true);
    }
    QString breadcrumbSymbolPathSeparator() const { return m_breadcrumbSymbolPathSeparator; }
    // 对位 VSCode breadcrumbs.copyPath：用 symbolPathSeparator 拼接当前路径写入剪贴板。
    void copyBreadcrumbPath();
    // 光标/内容变化后重算符号路径。
    void refreshBreadcrumbs();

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
    void revealLine(int lineNumber) override;
    void revealPosition(int lineNumber, int column) override;
    // ---- 编辑区标准命令的契约面（对位 IEditor / ICodeEditor / IViewModel）----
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

    // ---- 调试视图（对位 VSCode BreakpointEditorContribution / current-line decoration）----
    // 断点状态归 DebugModel；本 widget 仅监听 didChangeBreakpoints 画/清 decoration。
    // 经 provider 注入 IDebugService（contrib 只依赖 ps_minimal 公开面接口）。
    void setDebugService(nextpilot::plotscope::workbench::IDebugService *debug);
    void refreshBreakpoints();
    void refreshDebugLine();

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
    FindWidget *findWidget(bool create);
    // minimap 懒创建 + 几何同步；enabled=false 时隐藏并收回右侧留白。
    void syncMinimap();
    // 读 editor.minimap.* 配置并应用（对位 VSCode IEditorMinimapOptions）。
    void applyMinimapConfig();
    // 读 editor.lineNumbers 配置并应用（对位 VSCode EditorRenderLineNumbersOption）。
    void applyLineNumbersConfig();
    // 读 editor.bracketPairColorization.* 配置并应用（对位 VSCode IEditorBracketPairColorizationOptions）。
    void applyBracketColorizationConfig();
    // 读 breadcrumbs.* 配置并应用（对位 VSCode IBreadcrumbsConfig）。
    void applyBreadcrumbsConfig();
    // 初始化括号着色 indicator 样式与 6 色池（对位 editorBracketHighlightingForeground1..6，
    // 对位基准 registerThemingParticipant 的主题参与侧）。
    void setupBracketIndicators();
    // 面包屑段点击 → useQuickPick 走 quickAccess，否则弹树形 picker（对位 breadcrumbsControl._showPicker）。
    void onBreadcrumbPicked(int kindIndex, bool file, const QPoint &pos);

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
    // 面包屑（对位 VSCode breadcrumbs.*）：默认开、按位置排序。
    bool m_breadcrumbsEnabled = true;
    QString m_breadcrumbSortOrder = QStringLiteral("position");
    QString m_breadcrumbFilePath = QStringLiteral("on");
    QString m_breadcrumbSymbolPath = QStringLiteral("on");
    bool m_breadcrumbIcons = true;
    bool m_breadcrumbUseQuickPick = false;
    QString m_breadcrumbSymbolPathSeparator = QStringLiteral("/");
    QHash<QString, bool> m_breadcrumbKindConfig;
    QPointer<BreadcrumbsWidget> m_breadcrumbs;
    QPointer<class BreadcrumbsPickerWidget> m_breadcrumbPicker;
    // 符号模型服务（对位 IOutlineModelService）：@ 与面包屑共用的符号源，缓存键为 uri。
    ::nextpilot::plotscope::editor::OutlineModelService m_outlineService;
    // 配置服务（对位 VSCode IConfigurationService）：读 editor.minimap.* 设置。
    nextpilot::plotscope::workbench::IConfigurationService *m_configuration = nullptr;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_configSubscription;
    nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
    nextpilot::plotscope::files::IFileService *m_fileService = nullptr;
    // 编辑区右键落点（组合根注入：按 EditorContext 弹菜单；空则回退原生右键）。
    std::function<void(const QPoint &screenPos)> m_contextMenuHandler;
    // 面包屑 useQuickPick 的 quickAccess 注入点（空则回退树形 picker）。
    std::function<void(const QStringList &, std::function<void(int)>)> m_breadcrumbQuickPickHandler;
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
    // 各控制器路径/类名逐字对位基准，见 docs/design/editor-qt-parity.md §拆分映射）：
    std::unique_ptr<nextpilot::plotscope::editor::CodeEditorContributions> m_contributions;
    nextpilot::plotscope::editor::FoldingController *m_foldingController = nullptr;
    nextpilot::plotscope::editor::CodeLensContribution *m_codeLensContribution = nullptr;
    nextpilot::plotscope::editor::StickyScrollController *m_stickyController = nullptr;
    nextpilot::plotscope::editor::ColorizedBracketPairsDecorationProvider *m_bracketColorizationProvider = nullptr;
    nextpilot::plotscope::workbench::BreakpointEditorContribution *m_breakpointContribution = nullptr;
};

} // namespace nextpilot::plotscope::scintillaeditor

#pragma once

// 对位 VSCode src/vs/editor/browser/editorBrowser.ts 的 ICodeEditor，以及
// src/vs/editor/browser/services/codeEditorService.ts 的 ICodeEditorService。
// 契约在基准属 editor 层：文件落在 editor/browser，namespace 亦为 nextpilot::plotscope::editor，
// 与基准 IActiveCodeEditor extends ICodeEditor、IDiffEditor extends IEditor 的继承链一比一。
//
// 实现范围声明（同 debugService.h 骨架范式）：契约名/方法名逐字对齐基准；本仓无
// URI / ITextModel / Position / Selection 全套，以字符串 uri + int 行号承载；只实现
// 调试接入需要的方法子集，其余基准方法不注册空实现。
//   ICodeEditor.hasModel()                 → editorBrowser.ts:1272
//   ICodeEditor.getModel().uri             → editorBrowser.ts:890（本仓 modelUri()）
//   ICodeEditor.getModel().getValue()      → 本仓 modelValue()（QByteArray）
//   ICodeEditor.getPosition().lineNumber   → editorBrowser.ts:1290（本仓 currentLine()）
//   ICodeEditor.getSelections()            → editorBrowser.ts:1300（本仓 selectedLines()）
//   ICodeEditorService.getFocusedCodeEditor / getActiveCodeEditor → codeEditorService.ts:44/59

#include "editor/common/core/2d/dimension.h"
#include "editor/common/core/editOperation.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/cursorEvents.h"
#include "editor/common/textModelEvents.h"
#include "editor/common/model.h"
#include "editor/common/viewModel.h"
#include "editor/common/config/editorOptions.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <any>
#include <optional>
#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QPoint>
#include <QWidget> // getDomNode()/getContainerDomNode() 返回 QWidget*，调用方需完整类型以转 QObject*

#include <functional>
#include <memory>
#include <optional>
#include <tuple>
#include <variant>

class QObject;
class QWidget;

namespace nextpilot::plotscope::editor {

// 前置声明：ICodeEditor 补齐面引用的鼠标/view-zone 类型定义在本文件下方，
// 此处先声明以便契约签名引用（C++ 类内成员函数按值/引用需完整或已声明类型）。
struct IEditorMouseEvent;
struct IPartialEditorMouseEvent;
class IViewZoneChangeAccessor;
struct FoldingRegion;
class FoldingModel;
class OutlineModelService; // stickyScroll 注入的符号模型服务（定义见 contrib/documentSymbols）
}

namespace nextpilot::plotscope::files {
class IFileService; // 外部变更监听服务（前置声明，避免 editor→workbench 头依赖）
}

namespace nextpilot::plotscope::editor {

// 内容变更事件负载：基准 textModelEvents.IModelContentChangedEvent 落在本仓
// editor::textModelEvents 子命名空间。此处引入 editor 层别名，便于 ICodeEditor 契约签名
// 以 editor::IModelContentChangedEvent 表达（与 issue IL42CQ 负载类型口径一致）。
using IModelContentChangedEvent = textModelEvents::IModelContentChangedEvent;
// 装饰变更事件负载：基准 textModelEvents.IModelDecorationsChangedEvent（同批事件一律带 payload）。
using IModelDecorationsChangedEvent = textModelEvents::IModelDecorationsChangedEvent;

// 折叠/查找/选区语义一律用基准字段名/契约表达，不引入 VSCode 之外的顶层概念：
//   - 折叠：FoldingModel/FoldingRegion（对位 FoldingModel/FoldingRegion，见本文件下方定义）
//   - 查找：matchCase/wholeWord/isRegex 三个 bool（对位 FindReplaceState 字段）
//   - 选区：QPair<int,int>（anchor/position 字节偏移对），多视图同步用
// 对位 ICodeEditor：编辑器视图契约（qobject_cast 取实现，实现方为 QObject）。
class ICodeEditor
{
public:
    virtual ~ICodeEditor() = default;
    // 对位 ICodeEditor.getDomNode(): HTMLElement | null（editorBrowser.ts:1172）：
    // 编辑器自身的 DOM 节点；浮层 widget 以它为挂载父对象、事件过滤器以它为观测目标。
    // 本仓以 QWidget 承载 DOM 节点角色，空实现返回 nullptr（无文档/替身编辑器）。
    virtual QWidget *getDomNode() { return nullptr; }
    // 对位 ICodeEditor.getContainerDomNode(): HTMLElement（editorBrowser.ts）：
    // 编辑器的外层容器 DOM 节点；装配层据此把编辑器挂入工作台布局。
    virtual QWidget *getContainerDomNode() { return nullptr; }

    // 对位 ICodeEditor.hasModel()：编辑器是否已绑定文档模型。
    virtual bool hasModel() const = 0;
    // 对位 ICodeEditor.getModel().uri：文档资源标识（本仓为文件路径）。
    virtual QString modelUri() const = 0;
    // 对位 ICodeEditor.getModel().getValue()：文档当前源码。
    virtual QByteArray modelValue() const = 0;
    // 对位 ICodeEditor.getPosition().lineNumber：光标所在行（1 基）。
    virtual int currentLine() const = 0;
    // 对位 ICodeEditor.getPosition().column：光标所在列（1 基）。默认 1，
    // 不支持列的编辑器（如测试替身）退化为首列；Scintilla 覆写以承载真实状态栏列号。
    virtual int currentColumn() const { return 1; }
    // 对位 ICodeEditor.getSelections() 各 selection 的 position.lineNumber（1 基）。
    virtual QList<int> selectedLines() const = 0;

    // ---- 状态栏编辑器项的数据源与可写入面（对位 VSCode editorStatus.ts 的 6 项）----
    // 这些是带默认实现的虚函数：FakeCodeEditorService 的测试实现与无元数据编辑器走默认，
    // 真实 ScintillaEditorWidget 覆写以承载/切换状态。默认文案与 ITextModel 兜底一致。
    // selection → workbench.action.gotoLine
    virtual QString encoding() const { return QStringLiteral("UTF-8"); }
    virtual QString eol() const { return QStringLiteral("\n"); }
    virtual QString languageId() const { return {}; }
    virtual int tabSize() const { return 4; }
    virtual bool insertSpaces() const { return true; }

    // 变更入口（对位基准 textModel.setEncoding / pushEOL / setLanguageId / updateOptions）：
    // 默认实现只更新可写状态允许的字段（无编辑器时静默），真实实现落到文档/视图。
    virtual void setEncoding(const QString &) {}
    virtual void setEol(const QString &) {}
    virtual void setLanguageId(const QString &) {}
    virtual void setIndentation(int, bool) {}
    // gotoLine：把光标移到 1 基行号（对位 IEditor.revealLine(lineNumber, scrollType?)，editorCommon.ts:326）。
    // 默认无操作；scrollType 带默认值，兼容既有单参调用方（对位基准 Smooth≈0 / Immediate≈1 两档）。
    virtual void revealLine(int, ScrollType = ScrollType::Immediate) {}
    // 对位 ICodeEditor.revealPosition(position)：行列定位（1 基）。
    // 默认退化为只跳行——不支持列的编辑器不会因此失效（对位基准的 revealPosition 允许列忽略）。
    virtual void revealPosition(int lineNumber, int column)
    {
        (void)column;
        revealLine(lineNumber);
    }

    // 对位 ICodeEditor.trigger(source, handlerId, payload)（editorCommon.ts:467）：
    // 按基准 Handler 值（'cut' / 'paste' / …，editorCommon.ts:750）派发编辑器内建动作；
    // payload 对位基准第三参（Paste 用 {text} 承载剪贴板文本）。未识别 handlerId 静默无操作，
    // 与基准 handler 注册表查不到即返回一致。
    virtual void trigger(const QString &source, const QString &handlerId, const QVariant &payload = QVariant())
    {
        (void)source;
        (void)handlerId;
        (void)payload;
    }

    // ---- 编辑区标准命令的契约面（对位 editorCommon.ts IEditor / editorBrowser.ts ICodeEditor）----
    // IEditor.getId(): string（editorCommon.ts:239）：编辑器实例标识。本仓 ICodeEditor 按既有
    // 承载惯例内联 IEditor 方法面（不继承 IEditor，与下方 focus/getModel 等一致），对位基准
    // ICodeEditor extends editorCommon.IEditor 所继承的 getId；供 ICodeEditorService 注册表
    // 以 id 为键（基准 addCodeEditor/removeCodeEditor 的 editor.getId()）。
    virtual QString getId() const { return {}; }
    // IEditor.getEditorType(): string（editorCommon.ts:245）：类型判别键，供 isCodeEditor 使用。
    // 本仓内联承载惯例（不继承 IEditor），默认空串表示非代码编辑器。
    virtual QString getEditorType() const { return {}; }
    // ICodeEditor.getModel(): ITextModel | null（editorBrowser.ts:890）。
    virtual editor::ITextModel *getModel() const { return nullptr; }
    // IEditor.hasTextFocus(): boolean（editorCommon.ts:283）：文本区是否持键盘焦点
    // （基准 clipboard 命令的前置守卫，区别于控件本身有无焦点）。
    virtual bool hasTextFocus() const { return false; }
    // ICodeEditor.getSelection(): Selection（editorBrowser.ts:1295）。
    virtual editor::core::Selection getSelection() const { return {}; }
    // IEditor.setSelection(selection, source?): void（editorCommon.ts:389）。
    virtual void setSelection(const editor::core::Selection &, const QString &source = QString()) { (void)source; }
    // ICodeEditor._getViewModel(): IViewModel（editorBrowser.ts，@internal）：命令侧视图模型入口。
    virtual editor::IViewModel *_getViewModel() { return nullptr; }
    // IEditor.revealRangeInCenter(range, scrollType)（editorCommon.ts:377）：区间居中显示。
    // 默认退化为 revealPosition(起始位置)——不支持居中的编辑器不因此失效。
    virtual void revealRangeInCenter(const editor::core::Range &range, editor::ScrollType scrollType)
    {
        (void)scrollType;
        revealPosition(range.startLineNumber, range.startColumn);
    }
    // IEditor.focus()（editorCommon.ts:271）：把键盘焦点移入编辑区（picker accept 后回焦）。
    virtual void focus() {}
    // IEditor.saveViewState()（editorCommon.ts:401）：当前视口快照；无快照时为空。
    virtual std::optional<editor::ICodeEditorViewState> saveViewState() { return std::nullopt; }
    // IEditor.restoreViewState(state)（editorCommon.ts:407）：按快照恢复视口。
    virtual void restoreViewState(const editor::ICodeEditorViewState &) {}

    // 对位 ICodeEditor.onDidChangeCursorPosition: Event<ICursorPositionChangedEvent>（editorBrowser.ts:652）。
    // C++ 承载：回调 + IDisposable 句柄（语言差异，同 IConfigurationService.onDidChangeConfiguration）；
    // 负载 ICursorPositionChangedEvent 为事件时刻快照，对位基准 fire(e)，不用回调里 getter 回读顶替。
    // 无事件源的替身实现返回空句柄，调用方按"不订阅"处理。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeCursorPosition(std::function<void(const editor::ICursorPositionChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 贡献查询 ====================
    // 对位 ICodeEditor.getContribution<T>(id)（editorBrowser.ts:879）：按 id 取贡献实例，
    // 各 contrib 的 static get() 经此包装为类型化访问（不依赖具体编辑器）。
    virtual editor::IEditorContribution *getContribution(const QString & /*id*/) { return nullptr; }
    // 通知状态栏/编辑器状态刷新（对位基准光标/模型变更事件驱动的状态更新）。
    virtual void notifyStatusChanged() {}
    // 符号大纲模型服务（stickyScroll 贡献的折叠模型数据源，对位基准 IOutlineModelService 注入）。
    virtual editor::OutlineModelService *outlineModelService() { return nullptr; }

    // ---- 编辑器宿主配置面（装配层注入，对位 VSCode TextFileEditor 对编辑器的装配）----
    // 全部为中性语义；承载层覆写以落到具体内核，外部只见 ICodeEditor。
    virtual void setContextMenuHandler(std::function<void(const QPoint &)> /*handler*/) {}
    virtual void setDirtyCallback(std::function<void(bool)> /*callback*/) {}
    virtual void setContentChangedCallback(std::function<void()> /*callback*/) {}
    virtual void setFileService(files::IFileService * /*service*/) {}
    virtual void applyModelText(const QByteArray &text) { setValue(QString::fromUtf8(text)); }
    virtual void markSaved() {}
    // ---- 多视图同步面（同文档多视图的字节级状态搬运，中性语义）----
    virtual QPair<int, int> byteSelection() const { return {}; }
    virtual void setByteSelection(QPair<int, int> /*sel*/) {}
    virtual void replaceContentPreservingUndo(const QByteArray & /*text*/) {}
    virtual void markUnsaved() {}

    // ==================== 模型与内容 ====================
    // 对位 ICodeEditor.getValue(): string（editorBrowser.ts:945）。默认空串：无文档的替身编辑器。
    virtual QString getValue() const { return {}; }
    // 对位 ICodeEditor.setValue(value): void（editorBrowser.ts:951）：整篇替换，撤销栈随之重置。
    virtual void setValue(const QString &) {}
    // 对位 ICodeEditor.onDidChangeModelContent: Event<IModelContentChangedEvent>（editorBrowser.ts:627）。
    // C++ 承载：回调 + IDisposable 句柄（同 onDidChangeCursorPosition）；负载为事件时刻快照。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeModelContent(std::function<void(const editor::IModelContentChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 位置与选区 ====================
    // 对位 ICodeEditor.getPosition(): Position | null（editorBrowser.ts:1290）。本仓无位置时返回 {1,1}。
    virtual editor::core::Position getPosition() const { return {}; }
    // 对位 IEditor.setPosition(position, source?): void（editorCommon.ts:321，ICodeEditor 继承面）。
    virtual void setPosition(const editor::core::Position &, const QString &source = QString()) { (void)source; }
    // 对位 ICodeEditor.getSelections(): Selection[]（editorBrowser.ts:1300）。
    virtual QList<editor::core::Selection> getSelections() const { return {}; }
    // 对位 IEditor.setSelections(selections, source?): void（editorCommon.ts:406，ICodeEditor 继承面）。
    virtual void setSelections(const QList<editor::core::Selection> &, const QString &source = QString())
    {
        (void)source;
    }
    // 对位 ICodeEditor.onDidChangeCursorSelection: Event<ICursorSelectionChangedEvent>（editorBrowser.ts:657）。
    // 负载 ICursorSelectionChangedEvent 含 oldSelections（事件前选区快照），对位基准每次通知携带。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeCursorSelection(std::function<void(const editor::ICursorSelectionChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 可见区与滚动（基准全部以像素记账） ====================
    // 对位 ICodeEditor.getScrollWidth(): number（editorBrowser.ts:961）。内容宽度（像素）。
    virtual int getScrollWidth() const { return 0; }
    // 对位 ICodeEditor.getScrollLeft(): number（editorBrowser.ts:965）。水平滚动量（像素）。
    virtual int getScrollLeft() const { return 0; }
    // 对位 ICodeEditor.getScrollHeight(): number（editorBrowser.ts:975）。内容高度（像素）。
    virtual int getScrollHeight() const { return 0; }
    // 对位 ICodeEditor.getScrollTop(): number（editorBrowser.ts:979）。垂直滚动量（像素，非行号）。
    virtual int getScrollTop() const { return 0; }
    // 对位 ICodeEditor.setScrollLeft(newScrollLeft, scrollType?): void（editorBrowser.ts:984）。
    virtual void setScrollLeft(int /*newScrollLeft*/, ScrollType /*scrollType*/ = ScrollType::Immediate) {}
    // 对位 ICodeEditor.setScrollTop(newScrollTop, scrollType?): void（editorBrowser.ts:988）。
    virtual void setScrollTop(int /*newScrollTop*/, ScrollType /*scrollType*/ = ScrollType::Immediate) {}
    // 对位 ICodeEditor.getVisibleRanges(): Range[]（editorBrowser.ts:1108）：当前可见的模型区间。
    virtual QList<editor::core::Range> getVisibleRanges() const { return {}; }
    // 对位 ICodeEditor.onDidScrollChange: Event<IScrollEvent>（editorBrowser.ts:829）。
    // 负载 IScrollEvent 为事件时刻快照（scrollTop/Left 及变化位），对位基准 fire(e)。
    virtual std::unique_ptr<base::IDisposable>
    onDidScrollChange(std::function<void(const editor::IScrollEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }

    // ==================== 编辑与撤销 ====================
    // 对位 ICodeEditor.executeEdits(source, edits, endCursorState?): boolean（editorBrowser.ts:1030）。
    // 第三参承载基准的 Selection[] 分支（多光标终态）；基准的 ICursorStateComputer 回调分支
    // 本仓暂无消费者，随命令层接入时补第二重载。返回是否落地。
    virtual bool executeEdits(const QString &source, const QList<editor::core::ISingleEditOperation> &edits,
                              const std::optional<QList<editor::core::Selection>> &endCursorState = std::nullopt)
    {
        (void)source;
        (void)edits;
        (void)endCursorState;
        return false;
    }
    // 对位 ICodeEditor.pushUndoStop(): boolean（editorBrowser.ts:1016）。
    virtual bool pushUndoStop() { return false; }
    // 对位 ICodeEditor.popUndoStop(): boolean（editorBrowser.ts:1021）。
    virtual bool popUndoStop() { return false; }

    // ==================== 装饰 ====================
    // 对位 ICodeEditor.onDidChangeModelDecorations: Event<IModelDecorationsChangedEvent>（editorBrowser.ts:672）。
    // 负载为事件时刻快照（affected 四类影响面），同批事件一律带 payload，不在回调里回读状态。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeModelDecorations(std::function<void(const editor::IModelDecorationsChangedEvent &)> listener)
    {
        (void)listener;
        return nullptr;
    }
    // 对位 ICodeEditor.getLineDecorations(lineNumber): IModelDecoration[] | null（editorBrowser.ts:1059）。
    // C++ 承载：无装饰时返回空列表（替代基准的 null）。
    virtual QList<IModelDecoration> getLineDecorations(int /*lineNumber*/) const { return {}; }
    // 对位 ICodeEditor.getDecorationsInRange(range): IModelDecoration[] | null（editorBrowser.ts:1064）。
    virtual QList<IModelDecoration> getDecorationsInRange(const editor::core::Range & /*range*/) const { return {}; }
    // 对位 ICodeEditor.deltaDecorations(oldDecorations, newDecorations): string[]（editorBrowser.ts:1077）。
    // 旧 id 回收、新装饰入表，返回新 id 列表；id 语义照 IModel。
    virtual QStringList deltaDecorations(const QStringList & /*oldDecorations*/,
                                         const QList<IModelDeltaDecoration> & /*newDecorations*/)
    {
        return {};
    }
    // changeDecorations 属 IActiveCodeEditor 面（editorBrowser.ts:1343），见下方 IActiveCodeEditor。

    // ---- 选项面（对位 editorBrowser.ts:647 onDidChangeConfiguration / :905 getOptions /
    //      :910 getOption / :915 getRawOptions；updateOptions 承 IEditor，editorCommon.ts:250）----
    // 基准 ICodeEditor 的选项面全部委托给内部 IEditorConfiguration.options；
    // 本仓 Scintilla 承载以选项快照实现该委托（载体差异，见承载头注）。
    // 对位 ICodeEditor.onDidChangeConfiguration: Event<ConfigurationChangedEvent>（editorBrowser.ts:647）。
    // 负载按 EditorOption 逐项给「是否变化」标志（config::ConfigurationChangedEvent::hasChanged）。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeConfiguration(std::function<void(const config::ConfigurationChangedEvent &)> /*listener*/)
    {
        return nullptr;
    }
    virtual const config::IComputedEditorOptions &getOptions() const
    {
        static const config::IComputedEditorOptions empty;
        return empty;
    }
    // C++ 无 TS 的条件返回类型，按 EditorOption id 返回 std::any 生效值（语言差异）。
    virtual std::any getOption(config::EditorOption /*id*/) const { return {}; }
    virtual config::IEditorOptions getRawOptions() const { return {}; }
    virtual void updateOptions(const config::IEditorOptions & /*newOptions*/) {}
    // editor.action.toggleWordWrap 的编辑器侧语义入口（VSCode 由 action 读 wrappingInfo 后
    // updateOptions 实现；本仓折行态只在承载内可判，收敛为该中性方法，返回切换后是否折行）。
    virtual bool toggleWordWrap() { return false; }

    // ---- 滚动/布局面（对位 editorBrowser.ts:819 onDidLayoutChange / :992 setScrollPosition /
    //      :1102 getLayoutInfo）----
    // 说明：基准 ScrollType（editorCommon.ts:216 / standaloneEnums.ts:851）仅 Smooth/Immediate 两值，
    // 与本仓一致；issue 所列 Relative/Top/Center/Bottom/PageUp/PageDown 非 ScrollType 成员，
    // 按不自造名原则不追加（滚动落点在基准由 reveal/setScrollTop 等 API 表达，已另有承载）。
    // 负载 EditorLayoutInfo 为事件时刻快照（fire(layoutInfo)）：期间再发生布局，前一次回调仍拿旧快照。
    virtual std::unique_ptr<base::IDisposable>
    onDidLayoutChange(std::function<void(const config::EditorLayoutInfo &)> /*listener*/)
    {
        return nullptr;
    }
    // 第二参对位基准 scrollType?（editorBrowser.ts:992）：可省略，默认 Immediate。
    virtual void setScrollPosition(const INewScrollPosition & /*position*/,
                                   ScrollType /*scrollType*/ = ScrollType::Immediate)
    {
    }
    virtual config::EditorLayoutInfo getLayoutInfo() const { return {}; }

    // ==================== 以下为对位 VSCode 1.148 ICodeEditor 的补齐面 ====================
    // 这些方法与上面已实现面并列、逐字对位基准方法名；承载层尚未具备的以空实现占位
    // （签名对位、返回空值），后续按 VSCode 语义补实。contrib 一律通过这些契约方法访问
    // 编辑器，不感知 Scintilla 承载。

    // ---- 焦点/输入事件（editorBrowser.ts:652-720）----
    virtual std::unique_ptr<base::IDisposable> onDidFocusEditorText(std::function<void()> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable> onDidBlurEditorText(std::function<void()> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable> onDidFocusEditorWidget(std::function<void()> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable> onDidBlurEditorWidget(std::function<void()> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable> onWillType(std::function<void(const QString &)> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable> onDidType(std::function<void(const QString &)> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable> onDidPaste(std::function<void()> /*listener*/) { return nullptr; }
    // hover 触发面（对位 VSCode hover 由鼠标停驻计算）：承载以 dwell 表达，
    // 契约只暴露中性坐标/结束事件，不含承载消息。无该能力的编辑器返回空句柄。
    virtual std::unique_ptr<base::IDisposable> onDidHover(std::function<void(int /*x*/, int /*y*/)> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable> onDidHoverEnd(std::function<void()> /*listener*/) { return nullptr; }

    // ---- 鼠标事件（editorBrowser.ts:731-790）----
    virtual std::unique_ptr<base::IDisposable>
    onMouseDown(std::function<void(const editor::IEditorMouseEvent &)> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable>
    onMouseUp(std::function<void(const editor::IEditorMouseEvent &)> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable>
    onMouseMove(std::function<void(const editor::IEditorMouseEvent &)> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable>
    onContextMenu(std::function<void(const editor::IEditorMouseEvent &)> /*listener*/)
    {
        return nullptr;
    }
    virtual std::unique_ptr<base::IDisposable>
    onMouseLeave(std::function<void(const editor::IPartialEditorMouseEvent &)> /*listener*/)
    {
        return nullptr;
    }

    // ---- 让位（view zone，editorBrowser.ts:1140）----
    // 基准 changeViewZones(callback(accessor))：批量增删 view zone；承载层把 IViewZone
    // 翻译成 annotation 行（domNode 文本 / heightInLines 填充），contrib 只认此契约。
    virtual void changeViewZones(const std::function<void(editor::IViewZoneChangeAccessor &)> & /*callback*/) {}
    virtual std::unique_ptr<base::IDisposable> onDidChangeViewZones(std::function<void()> /*listener*/)
    {
        return nullptr;
    }

    // ---- 装饰批量移除（editorBrowser.ts:1085）----
    virtual void removeDecorations(const QStringList & /*decorationIds*/) {}

    // ---- 像素定位（editorBrowser.ts:1160-1190）----
    virtual std::optional<std::tuple<int, int, int>>
    getScrolledVisiblePosition(const core::Position & /*position*/) const
    {
        return std::nullopt;
    }
    // 对位 IMouseTarget（本仓为 variant，契约面无法前置声明）：以 QVariant 承载占位。
    virtual QVariant getTargetAtClientPoint(int /*clientX*/, int /*clientY*/) const { return QVariant(); }
    virtual int getOffsetForColumn(int /*lineNumber*/, int /*column*/) const { return 0; }
    virtual int getContentWidth() const { return 0; }
    virtual int getLineHeightForPosition(const core::Position & /*position*/) const { return 0; }
    virtual bool hasWidgetFocus() const { return hasTextFocus(); }

    // ---- 编辑器动作面（editorCommon.ts IEditor）----
    virtual QVariant getAction(const QString & /*id*/) const { return QVariant(); }
    virtual void executeCommand(const QString & /*source*/, const QVariant & /*command*/) {}
    virtual void executeCommands(const QString & /*source*/, const QList<QVariant> & /*commands*/) {}
    virtual void revealAllCursors(bool /*revealHorizontal*/, bool /*minimalReveal*/ = false) {}
    virtual void render(bool /*forceRedraw*/ = false) {}
    virtual void setHiddenAreas(const QList<core::Range> & /*ranges*/) {}

    // ==================== 编辑器语义操作面（承载差异，Scintilla 实现封在承载层）====================
    // 贡献通过 ICodeEditor 访问这些能力；契约面只有中性 C++ 类型，无 SCI_*/Scintilla 头/类型/宏。
    // 承载层把每条语义实现为 SCI 消息，字节偏移口径与模型 getValue 编码一致。

    // ---- 文本读写（字节偏移 [start,end)）----
    // replaceRange/lineStartPos/lineEndPos/selectionRange/lineTexts/replaceLines 已收敛到 ITextModel：
    // contrib 走 getModel()->getOffsetAt/getLineContent + executeEdits，契约面不再暴露字节编辑原语。
    virtual int positionBefore(int /*pos*/) const { return 0; }
    virtual int positionAfter(int /*pos*/) const { return 0; }
    virtual QByteArray wholeText() const { return getValue().toUtf8(); }
    // 对位 model.getValue() 的字节视图：整篇内容（含内嵌 NUL）；默认与 wholeText 同义，
    // 承载层可覆写以保真。positionFromLineColumn 为行列→字节偏移（对位 model.getOffsetAt）。
    virtual QByteArray content() { return wholeText(); }
    virtual int positionFromLineColumn(int /*lineNumber*/, int /*column*/) const { return 0; }
    virtual bool canUndo() const { return false; }
    virtual void undoText() {}

    // ---- 整块编辑命令（linesOperations / wordOperations / wordPartOperations）----
    // 整块编辑命令（duplicateSelection/deleteAll*/indent*/outdent*/joinLines/moveSelectedLines）
    // 已全部收敛到 executeEdits + ITextModel，contrib 只认中性契约。
    virtual int wordStartPos(int /*pos*/, bool /*whitespace*/) const { return 0; }
    virtual int wordEndPos(int /*pos*/, bool /*whitespace*/) const { return 0; }
    virtual void deleteWordLeft() {}
    virtual void deleteWordRight() {}
    virtual void moveWord(bool /*wordEnd*/, bool /*extend*/, bool /*left*/) {}
    virtual int moveWordPart(bool /*extend*/, bool /*left*/) { return 0; }
    virtual void paraUp() {}
    virtual void paraDown() {}
    virtual void wordRight() {}
    virtual void wordLeft() {}

    // 查找收敛到 ITextModel.findMatchesLineByLine（对位 VSCode model 面）：
    // contrib 构造 Range + SearchData 走 getModel()，契约面不再暴露字节查找到 ICodeEditor。
    // 查找浮层的查找/替换能力（对位 VSCode FindController 的 model.findMatches / replace）：
    // matchCase/wholeWord/isRegex 对位 FindReplaceState 字段；scopeStart/scopeEnd 为搜索区间（-1 全文）。
    virtual bool findText(const QString & /*query*/, bool /*previous*/, bool /*matchCase*/, bool /*wholeWord*/,
                          bool /*isRegex*/, int /*scopeStart*/ = -1, int /*scopeEnd*/ = -1)
    {
        return false;
    }
    virtual bool replaceSelectionText(const QString & /*replacement*/) { return false; }
    virtual int replaceAllText(const QString & /*query*/, const QString & /*replacement*/, bool /*matchCase*/,
                               bool /*wholeWord*/, bool /*isRegex*/, int /*scopeStart*/ = -1, int /*scopeEnd*/ = -1)
    {
        return 0;
    }
    virtual int matchesCountText(const QString & /*query*/, bool /*matchCase*/, bool /*wholeWord*/, bool /*isRegex*/,
                                 int /*scopeStart*/ = -1, int /*scopeEnd*/ = -1) const
    {
        return 0;
    }

    // ---- 滚动/像素定位 ----
    virtual int firstVisibleLine() const { return 1; }
    virtual void setFirstVisibleLine(int /*line1*/) {}
    virtual QPoint positionPoint(int /*pos*/) const { return {}; }
    virtual int positionFromPointClose(int /*x*/, int /*y*/) const { return -1; }
    // 正文视口左上相对编辑器控件的像素偏移（浮层由视口坐标换算到控件坐标时用）。
    virtual QPoint viewportOrigin() const { return {}; }
    virtual int lineHeightPx() const { return 0; }
    virtual bool isLineVisible(int /*line0*/) const { return true; }
    virtual void ensureVisible(int /*line0*/) {}
    virtual void ensureVisibleEnforcePolicy(int /*line0*/) {}

    // ---- 折叠（对位 FoldingController.getFoldingModel()）----
    // VSCode 折叠区间树 FoldingModel 是 contribution 内部模型，命令经它操作；承载层实现此
    // 中性访问器（把 Scintilla 的 fold-level 序列翻译成 FoldingRegion 列表），contrib 只认契约。
    virtual FoldingModel *getFoldingModel() { return nullptr; }

    // ---- 查找浮层入口（contrib FindController 经契约触发，不感知承载 widget）----
    // withReplace 展开替换行。默认空实现：无查找浮层的编辑器静默。
    virtual void revealFind(bool /*withReplace*/) {}
};

// ICodeEditorService 载体已归位基准 browser/services/codeEditorService.ts，
// 见同批 services/codeEditorService.h（含 createDecorator 服务标识）。

// ==================== editorBrowser.ts 视图契约（editor 层） ====================
// 对位 editorBrowser.ts:126 ContentWidgetPositionPreference。
enum class ContentWidgetPositionPreference
{
    EXACT,
    ABOVE,
    BELOW
};

// 对位 editorBrowser.ts:238 OverlayWidgetPositionPreference。
enum class OverlayWidgetPositionPreference
{
    TOP_RIGHT_CORNER,
    BOTTOM_RIGHT_CORNER,
    TOP_CENTER
};

// 对位 editorBrowser.ts:358 MouseTargetType。
enum class MouseTargetType
{
    UNKNOWN,
    TEXTAREA,
    GUTTER_GLYPH_MARGIN,
    GUTTER_LINE_NUMBERS,
    GUTTER_LINE_DECORATIONS,
    GUTTER_VIEW_ZONE,
    CONTENT_TEXT,
    CONTENT_EMPTY,
    CONTENT_VIEW_ZONE,
    CONTENT_WIDGET,
    OVERVIEW_RULER,
    SCROLLBAR,
    OVERLAY_WIDGET,
    OUTSIDE_EDITOR,
};

// 对位 editorBrowser.ts:1349 DiffEditorState。
enum class DiffEditorState
{
    Idle,
    ComputingDiff,
    DiffComputed
};

// 对位 editorBrowser.ts:36 IViewZone。
struct IViewZone
{
    int afterLineNumber = 0;
    std::optional<int> afterColumn;
    int afterColumnAffinity = 0;
    bool showInHiddenAreas = false;
    std::optional<int> ordinal;
    bool suppressMouseDown = false;
    std::optional<int> heightInLines;
    std::optional<int> heightInPx;
    std::optional<int> minWidthInPx;
    QVariant domNode;
    QVariant marginDomNode;
    std::function<void(int)> onDomNodeTop;
    std::function<void(int)> onComputedHeight;
};

// 对位 editorBrowser.ts:104 IViewZoneChangeAccessor。
class IViewZoneChangeAccessor
{
public:
    virtual ~IViewZoneChangeAccessor() = default;
    virtual QString addZone(const IViewZone &zone) = 0;
    virtual void removeZone(const QString &id) = 0;
    virtual void layoutZone(const QString &id) = 0;
};

// ===== 折叠模型契约（对位 foldingRanges.ts FoldingRegion / foldingModel.ts FoldingModel）=====
// VSCode 折叠区间树由 contribution 内部持有，命令经 FoldingModel 的查询/切换自由函数操作。
// 本仓承载层把 Scintilla fold-level 序列翻译成区间列表，contrib 只认这套中性契约。
// 行号一律 1 基（对位 TS）。

// 对位 foldingRanges.ts:395 FoldingRegion + foldingModel.ts FoldingRegion（带 level 供层级过滤）。
struct FoldingRegion
{
    int startLineNumber = 0;  // :401
    int endLineNumber = 0;    // :405
    int regionIndex = 0;      // :409
    int parentIndex = -1;     // :413（-1 表示根）
    int level = 1;            // getAllRegionsAtLine/getRegionsInside 的层级（自根 1 起）
    bool isCollapsed = false; // :416

    // 对位 :420 containedBy(range)。
    bool containedBy(const FoldingRegion &range) const
    {
        return range.startLineNumber <= startLineNumber && range.endLineNumber >= endLineNumber;
    }
    // 对位 :423 containsLine(lineNumber)。
    bool containsLine(int lineNumber) const { return startLineNumber <= lineNumber && lineNumber <= endLineNumber; }
    // 对位 :427 hidesLine(lineNumber)。
    bool hidesLine(int lineNumber) const { return startLineNumber < lineNumber && lineNumber <= endLineNumber; }
};

// filter 对位 foldingModel.ts RegionFilter=(region)=>boolean / RegionFilterWithLevel=(region,level)=>boolean。
using FoldingRegionFilter = std::function<bool(const FoldingRegion &, int)>;

// 对位 foldingModel.ts:33 FoldingModel（查询面 + 切换面；区间树由实现承载）。
class FoldingModel
{
public:
    virtual ~FoldingModel() = default;

    // 对位 :252 getAllRegionsAtLine：某行所在区间及其所有祖先，自内向外，level 自 1 起。
    virtual QList<FoldingRegion> getAllRegionsAtLine(int lineNumber, const FoldingRegionFilter &filter = {}) const = 0;
    // 对位 :269 getRegionAtLine：某行所在的最内层区间，无则 isNull。
    virtual std::optional<FoldingRegion> getRegionAtLine(int lineNumber) const = 0;
    // 对位 :279 getRegionsInside：region 内的所有区间（region 为空则全文），按区间序。
    virtual QList<FoldingRegion> getRegionsInside(const FoldingRegion *region,
                                                  const FoldingRegionFilter &filter = {}) const = 0;
    // 对位 :243 regions 全量（供 setCollapseStateAtLevel / ForMatchingLines 等遍历）。
    virtual QList<FoldingRegion> getAllRegions() const = 0;
    // 对位 FoldingModel 重建（folding.ts:_onModelChanged 后区间树重算）：承载层触发 lexer
    // 着色并从 fold-level 序列重建 FoldingRegion 快照。
    virtual void rebuild() = 0;
    // 对位 :51 toggleCollapseState：翻转给定区间的折叠态（承载层翻译成 SCI_FOLDLINE）。
    virtual void toggleCollapseState(const QList<FoldingRegion> &regions) = 0;
    // 对位 :61 onDidChange：折叠态变化事件。
    virtual std::unique_ptr<base::IDisposable> onDidChange(std::function<void()> listener) = 0;
};

// 对位 editorBrowser.ts:143 IContentWidgetPosition。
struct IContentWidgetPosition
{
    std::optional<core::Position> position;
    std::optional<core::Position> secondaryPosition;
    QList<ContentWidgetPositionPreference> preference;
    std::optional<int> positionAffinity;
};

// 对位 editorBrowser.ts:223 IContentWidgetRenderedCoordinate。
struct IContentWidgetRenderedCoordinate
{
    int top = 0;
    int left = 0;
};

// 对位 editorBrowser.ts:177 IContentWidget。
class IContentWidget
{
public:
    virtual ~IContentWidget() = default;
    virtual bool allowEditorOverflow() const { return false; }
    virtual bool useDisplayNone() const { return false; }
    virtual bool suppressMouseDown() const { return false; }
    virtual QString getId() const = 0;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual std::optional<IContentWidgetPosition> getPosition() const = 0;
    virtual std::optional<base::IDimension> beforeRender() { return std::nullopt; }
    virtual void afterRender(std::optional<ContentWidgetPositionPreference>,
                             std::optional<IContentWidgetRenderedCoordinate>)
    {
    }
};

// 对位 editorBrowser.ts:259 IOverlayWidgetPositionCoordinates。
struct IOverlayWidgetPositionCoordinates
{
    int top = 0;
    int left = 0;
};

// 对位 editorBrowser.ts:275 IOverlayWidgetPosition。
struct IOverlayWidgetPosition
{
    std::variant<int, IOverlayWidgetPositionCoordinates> preference;
    std::optional<int> stackOrdinal;
};

// 对位 editorBrowser.ts:290 IOverlayWidget。
class IOverlayWidget
{
public:
    virtual ~IOverlayWidget() = default;
    virtual foundation::Event<void> onDidLayout() const { return foundation::eventNoneVoid(); }
    virtual bool allowEditorOverflow() const { return false; }
    virtual QString getId() const = 0;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual std::optional<IOverlayWidgetPosition> getPosition() const = 0;
    virtual std::optional<int> getMinContentWidthInPx() const { return std::nullopt; }
};

// 对位 editorBrowser.ts:339 IGlyphMarginWidgetPosition。
struct IGlyphMarginWidgetPosition
{
    int lane = 0;
    int zIndex = 0;
    core::Range range;
};

// 对位 editorBrowser.ts:321 IGlyphMarginWidget。
class IGlyphMarginWidget
{
public:
    virtual ~IGlyphMarginWidget() = default;
    virtual QString getId() const = 0;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual IGlyphMarginWidgetPosition getPosition() const = 0;
};

// 对位 editorBrowser.ts:570 IOverviewRuler。
class IOverviewRuler
{
public:
    virtual ~IOverviewRuler() = default;
    virtual QVariant getDomNode() const { return QVariant(); }
    virtual void dispose() {}
    virtual void setZones(const QVariantList &zones) { Q_UNUSED(zones); }
    virtual void setLayout(const QVariant &position) { Q_UNUSED(position); }
};

// 对位 editorBrowser.ts:581 IEditorAriaOptions。
struct IEditorAriaOptions
{
    std::optional<QString> activeDescendant;
    std::optional<QString> role;
};

// 对位 editorBrowser.ts:548 IPasteEvent。
struct IPasteEvent
{
    core::Range range;
    std::optional<QString> languageId;
    QVariant clipboardEvent;
};

// 对位 editorBrowser.ts:557 PastePayload。
struct PastePayload
{
    QString text;
    bool pasteOnNewLine = false;
    QVariant multicursorText;
    std::optional<QString> mode;
    std::optional<bool> isBlock;
    QVariant clipboardEvent;
};

// ==================== MouseTarget 体系（对位 editorBrowser.ts:416-543） ====================

// 对位 editorBrowser.ts:416 IBaseMouseTarget。
struct IBaseMouseTarget
{
    QVariant element;
    std::optional<core::Position> position;
    int mouseColumn = 0;
    std::optional<core::Range> range;
    MouseTargetType type = MouseTargetType::UNKNOWN;
};

// 各具体 target 共享 IBaseMouseTarget 字段，按基准以 detail 类型与 type 区分。
// 对位 IMouseTargetUnknown / IMouseTargetTextarea / IMouseTargetMargin / IMouseTargetViewZone /
// IMouseTargetContentText / IMouseTargetContentEmpty / IMouseTargetContentWidget /
// IMouseTargetOverlayWidget / IMouseTargetScrollbar / IMouseTargetOverviewRuler /
// IMouseTargetOutsideEditor。
struct IMouseTargetUnknown : IBaseMouseTarget
{
};
struct IMouseTargetTextarea : IBaseMouseTarget
{
};

// 对位 editorBrowser.ts:442 IMouseTargetMarginData。
struct IMouseTargetMarginData
{
    bool isAfterLines = false;
    int glyphMarginLeft = 0;
    int glyphMarginWidth = 0;
    int glyphMarginLane = 0;
    int lineNumbersWidth = 0;
    int offsetX = 0;
};
struct IMouseTargetMargin : IBaseMouseTarget
{
    IMouseTargetMarginData detail;
};

// 对位 editorBrowser.ts:456 IMouseTargetViewZoneData。
struct IMouseTargetViewZoneData
{
    QString viewZoneId;
    std::optional<core::Position> positionBefore;
    std::optional<core::Position> positionAfter;
    core::Position position;
    int afterLineNumber = 0;
};
struct IMouseTargetViewZone : IBaseMouseTarget
{
    IMouseTargetViewZoneData detail;
};

// 对位 editorBrowser.ts:469 IMouseTargetContentTextData。
struct IMouseTargetContentTextData
{
    bool mightBeForeignElement = false;
    QVariant injectedText;
};
struct IMouseTargetContentText : IBaseMouseTarget
{
    IMouseTargetContentTextData detail;
};

// 对位 editorBrowser.ts:482 IMouseTargetContentEmptyData。
struct IMouseTargetContentEmptyData
{
    bool isAfterLines = false;
    std::optional<int> horizontalDistanceToText;
};
struct IMouseTargetContentEmpty : IBaseMouseTarget
{
    IMouseTargetContentEmptyData detail;
};

struct IMouseTargetContentWidget : IBaseMouseTarget
{
    QString detail;
};
struct IMouseTargetOverlayWidget : IBaseMouseTarget
{
    QString detail;
};
struct IMouseTargetScrollbar : IBaseMouseTarget
{
};
struct IMouseTargetOverviewRuler : IBaseMouseTarget
{
};

// 对位 editorBrowser.ts:512 IMouseTargetOutsideEditor。
struct IMouseTargetOutsideEditor : IBaseMouseTarget
{
    QString outsidePosition;
    int outsideDistance = 0;
};

// 对位 editorBrowser.ts:520 IMouseTarget（联合，用 variant 忠实承载）。
using IMouseTarget = std::variant<IMouseTargetUnknown, IMouseTargetTextarea, IMouseTargetMargin, IMouseTargetViewZone,
                                  IMouseTargetContentText, IMouseTargetContentEmpty, IMouseTargetContentWidget,
                                  IMouseTargetOverlayWidget, IMouseTargetScrollbar, IMouseTargetOverviewRuler,
                                  IMouseTargetOutsideEditor>;

// 对位 editorBrowser.ts:536 IEditorMouseEvent / :540 IPartialEditorMouseEvent。
struct IEditorMouseEvent
{
    QVariant event;
    IMouseTarget target;
};
struct IPartialEditorMouseEvent
{
    QVariant event;
    std::optional<IMouseTarget> target;
};

// 对位 editorBrowser.ts:586 IDiffEditorConstructionOptions。
struct IDiffEditorConstructionOptions
{
    QVariant overflowWidgetsDomNode;
    std::optional<QString> originalAriaLabel;
    std::optional<QString> modifiedAriaLabel;
};

// 对位 editorBrowser.ts:1286 IActiveCodeEditor extends ICodeEditor：
// 激活态特化，覆写 getModel() 为非空 ITextModel、getSelection()/saveViewState() 为非空，
// 并补齐 getPosition()/getSelections()/getDomNode()/getLineDecorations() 等。
class IActiveCodeEditor : public ICodeEditor
{
public:
    ~IActiveCodeEditor() override = default;
    // 对位 getPosition(): Position（editorBrowser.ts:1290）。
    virtual core::Position getPosition() const = 0;
    // 对位 getSelection(): Selection（:1295），收窄 ICodeEditor::getSelection() 为非空。
    virtual core::Selection getSelection() const = 0;
    // 对位 getSelections(): Selection[]（:1300）。
    virtual QList<core::Selection> getSelections() const = 0;
    // 对位 getModel(): ITextModel（:1310），收窄 ICodeEditor::getModel() 为非空。
    virtual editor::ITextModel *getModel() const = 0;
    // 对位 getDomNode(): HTMLElement（:1325）：激活态收窄为非空 DOM 节点，
    // 与 ICodeEditor::getDomNode() 同签名（QWidget*），由承载层保证返回非空。
    virtual QWidget *getDomNode() = 0;
    // 对位 IActiveCodeEditor.changeDecorations<T>(callback): T（editorBrowser.ts:1343）。
    // 基准归 IActiveCodeEditor（非 ICodeEditor）：仅激活态编辑器可批量改装饰。
    // C++ 承载：回调经 IModelDecorationsChangeAccessor 批量增删；泛型返回值由捕获带回。
    virtual void changeDecorations(const std::function<void(IModelDecorationsChangeAccessor &)> & /*callback*/) {}
};

// 对位 editorBrowser.ts:1358 IDiffEditor。
class IDiffEditor
{
public:
    virtual ~IDiffEditor() = default;
    // 对位基准 IDiffEditor extends editorCommon.IEditor 所继承的 IEditor.getId()
    //（editorCommon.ts:239）：同 ICodeEditor，按本仓内联承载惯例补 id 面，供
    // AbstractCodeEditorService 的 diff 编辑器注册表以 id 为键。
    virtual QString getId() const { return {}; }
    // IEditor.getEditorType(): string（editorCommon.ts:245）：diff 编辑器类型判别键。
    virtual QString getEditorType() const { return {}; }
    virtual bool ignoreTrimWhitespace() const { return false; }
    virtual bool renderSideBySide() const { return true; }
    virtual QVariant getOriginalEditor() const = 0;
    virtual QVariant getModifiedEditor() const = 0;
};

// ---- 编辑器类型判别辅助（对位 editorBrowser.ts:1478 isCodeEditor / :1510 getCodeEditor）----
// 基准用 getEditorType() 字符串判别以避免 instanceof；本仓 QString 承载 EditorType 值，逐字对位。
inline bool isCodeEditor(const ICodeEditor *editor)
{
    return editor != nullptr && editor->getEditorType() == EditorType::ICodeEditor;
}

inline bool isDiffEditor(const IDiffEditor *editor)
{
    return editor != nullptr && editor->getEditorType() == EditorType::IDiffEditor;
}

// 对位 getCodeEditor(thing)：code editor 直接返回；diff editor 取 modified 侧。
// 本仓无 composite editor（基准 isCompositeEditor 分支），按基准顺序保留前两支。
inline ICodeEditor *getCodeEditor(ICodeEditor *editor) { return isCodeEditor(editor) ? editor : nullptr; }

// 对位 getCodeEditor 的 diff 分支（editorBrowser.ts:1515）：取 getModifiedEditor()。
// IDiffEditor::getModifiedEditor() 在本仓以 QVariant 承载，故按 QObject* 取出后收窄。
inline ICodeEditor *getCodeEditor(IDiffEditor *editor)
{
    if (!isDiffEditor(editor))
        return nullptr;
    auto *modified = editor->getModifiedEditor().value<QObject *>();
    return dynamic_cast<ICodeEditor *>(modified);
}

} // namespace nextpilot::plotscope::editor

#include <QObject>
Q_DECLARE_INTERFACE(nextpilot::plotscope::editor::ICodeEditor, "nextpilot.ps.ICodeEditor/1.0")
Q_DECLARE_INTERFACE(nextpilot::plotscope::editor::IActiveCodeEditor, "nextpilot.ps.IActiveCodeEditor/1.0")

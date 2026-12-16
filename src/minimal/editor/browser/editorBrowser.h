#pragma once

// 对位 VSCode src/vs/editor/browser/editorBrowser.ts 的 ICodeEditor，以及
// src/vs/editor/browser/services/codeEditorService.ts 的 ICodeEditorService。
// 契约在基准属 editor 层，故文件落在 editor/browser：放在 workbench/services/editor/common
// 会让 editor / platform 侧为拿它反向 include workbench。
// namespace 沿用 nextpilot::plotscope::workbench（C++ namespace 与 TS module 的语言差异，全仓既有承载方式）。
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

#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"
#include "editor/common/viewModel.h"
#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"

#include <QByteArray>
#include <QList>
#include <QString>
#include <QVariant>

#include <functional>
#include <memory>
#include <optional>

namespace nextpilot::plotscope::workbench {

// 对位 ICodeEditor：编辑器视图契约（qobject_cast 取实现，实现方为 QObject）。
class ICodeEditor
{
public:
    virtual ~ICodeEditor() = default;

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
    // gotoLine：把光标移到 1 基行号（对位 revealLine）。默认无操作。
    virtual void revealLine(int) {}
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

    // 对位 ICodeEditor.onDidChangeCursorPosition: Event<ICursorPositionChangedEvent>。
    // C++ 承载：回调 + IDisposable 句柄（语言差异，同 IConfigurationService.onDidChangeConfiguration）。
    // 无事件源的替身实现返回空句柄，调用方按"不订阅"处理。
    virtual std::unique_ptr<base::IDisposable> onDidChangeCursorPosition(std::function<void()> listener)
    {
        (void)listener;
        return nullptr;
    }
};

// 对位 ICodeEditorService：取聚焦/激活的代码编辑器（视图层，区别于文件级 IEditorService）。
class ICodeEditorService
{
public:
    virtual ~ICodeEditorService() = default;

    // 对位 getFocusedCodeEditor()：当前键盘聚焦的代码编辑器。
    virtual ICodeEditor *getFocusedCodeEditor() const = 0;
    // 对位 getActiveCodeEditor()：当前激活组的代码编辑器（无聚焦时回退）。
    virtual ICodeEditor *getActiveCodeEditor() const = 0;

    // 对位 onDidActiveCodeEditorChange: Event<ICodeEditor | null>（codeEditorService.ts:44）。
    // 激活编辑器（含激活组切换、页签切换、组内清空）变化即通知；回调参数为新的活动编辑器。
    virtual std::unique_ptr<base::IDisposable> onDidActiveCodeEditorChange(std::function<void(ICodeEditor *)> listener)
    {
        (void)listener;
        return nullptr;
    }
};

} // namespace nextpilot::plotscope::workbench

#include <QObject>
Q_DECLARE_INTERFACE(nextpilot::plotscope::workbench::ICodeEditor, "nextpilot.ps.ICodeEditor/1.0")

namespace nextpilot::plotscope::workbench {
namespace Extensions {
// 对位 VSCode codeEditorService.ts 中 ICodeEditorService 的服务标识。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<ICodeEditorService> CodeEditorService{
    "codeEditorService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench

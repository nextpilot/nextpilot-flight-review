#pragma once

#include <QHash>
#include <QObject>

#include "editor/common/editorCommon.h"

#include "editor/contrib/codelens/browser/codelens.h"

namespace nextpilot::plotscope::workbench {
class IConfigurationService;
}
namespace nextpilot::plotscope::scintillaeditor {
}

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// Code Lens 控制器：对位 VSCode `editor/contrib/codelens/browser/codelensController.ts`
// 的 CodeLensContribution（1.148.0 export class :30，ID :31 `css.editor.codeLens`——
// 基准原文如此，逐字保留；`registerEditorContribution(..., AfterFirstRender)` :463）。
//
// 数据源是真实 provider（本仓内置文档符号 provider，getCodeLensModel 逐字对位基准排序），
// 渲染用 Scintilla annotation 承载（基准 CodeLensWidget 为独立装饰层，载体差异）。
// 点击经 textAreaClicked → reveal（对位基准 lens command 的 reveal 分支）。
//
// 语言差异（登记）：基准方法以 `_` 前缀标 private（_onModelChange :131 等）；C++ 承载
// 为无前缀方法名。配置读取基准发生在 _onModelChange 内经 editor options；本仓由 Qt
// 配置服务回调显式驱动，故保留 applyConfiguration/setEnabled 两个载体胶水入口。
class CodeLensContribution final : public QObject, public IEditorContribution
{
    Q_OBJECT

public:
    // 对位 `static readonly ID: string = 'css.editor.codeLens'`（codelensController.ts:31，逐字）。
    // constexpr 字面量承载（理由同 folding.h）。
    static constexpr const char *ID = "css.editor.codeLens";

    explicit CodeLensContribution(editor::ICodeEditor *editor, QObject *parent = nullptr);
    ~CodeLensContribution() override;
    // 对位 dispose（基准继承 Disposable；_localDispose :121）：清 annotation 与缓存。
    void dispose() override;

    // 读 editor.codeLens 配置并应用（对位基准 EditorOption.codeLens 的读取语义）。
    void applyConfiguration(workbench::IConfigurationService *configuration);

    // 关闭时清掉所有 lens 装饰（Scintilla 用 annotation 承载）。
    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    // 对位 _onModelChange（codelensController.ts:131）：内容/语言变化后重取 lens 并渲染。
    void onModelChange();

    // Scintilla annotation 在代码行下方渲染；点击落在 lens 行本身或其上一行，两行都查。
    // 载体差异：基准点击链为 CodeLensWidget viewZone 点击 → commandService；本仓为
    // textAreaClicked 原子事件，命名随事件（登记差异）。
    void onTextAreaClick(int line0);

private:
    editor::ICodeEditor *m_editor = nullptr;
    bool m_enabled = true;
    // 当前渲染的 lens 按行（0 基）索引，供点击 reveal。
    QHash<int, QList<CodeLens>> m_codeLensesByLine;
    // 本次投递的 view zone id（对位基准 _decorations / view zones 句柄）：changeViewZones 增删用。
    QStringList m_zoneIds;
    // 清掉本贡献投递的全部 view zone（对位基准 dispose 的 zone 清理）。
    void clearZones();
};

} // namespace nextpilot::plotscope::editor

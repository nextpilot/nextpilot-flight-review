#pragma once

#include <QHash>
#include <QObject>

#include "editor/common/codeLensModel.h"

namespace nextpilot::plotscope::workbench {
class IConfigurationService;
}
namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// Code Lens 控制器：对位 VSCode `editor/contrib/codelens/browser/codelensController.ts`
// 的 CodeLensContribution（1.148.0 :30，`registerEditorContribution(...AfterFirstRender)` :464）。
//
// 数据源是真实 provider（本仓内置文档符号 provider，getCodeLensModel 逐字对位基准排序），
// 渲染用 Scintilla annotation 承载（基准 CodeLensWidget 为独立装饰层，载体差异）。
// 点击经 textAreaClicked → reveal（对位基准 lens command 的 reveal 分支）。
class CodeLensContribution final : public QObject
{
    Q_OBJECT

public:
    explicit CodeLensContribution(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    // 读 editor.codeLens 配置并应用（对位基准 EditorOption.codeLens）。
    void applyConfiguration(workbench::IConfigurationService *configuration);

    // 对位基准 setEnabled：关闭时清掉所有 lens 装饰（Scintilla 用 annotation 承载）。
    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    // 内容/语言变化后重算 lens annotation。
    void refresh();

    // Scintilla annotation 在代码行下方渲染；点击落在 lens 行本身或其上一行，两行都查。
    void onTextAreaClick(int line0);

private:
    scintillaeditor::ScintillaEditorWidget *m_editor;
    bool m_enabled = true;
    // 当前渲染的 lens 按行（0 基）索引，供点击 reveal。
    QHash<int, QList<CodeLens>> m_codeLensesByLine;
};

} // namespace nextpilot::plotscope::editor

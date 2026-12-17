#pragma once

// unusualLineTerminators.h —— 对位 VSCode `editor/contrib/unusualLineTerminators/browser/unusualLineTerminators.ts`
// （1.148.0，141 行）：异常行终止符（LS/PS）探测与移除贡献。
//
// 基准出处：UnusualLineTerminatorsDetector（:26 ID 'editor.contrib.unusualLineTerminatorsDetector'，
// 默认实例化）：配置分档 auto/off/prompt（EditorOption.unusualLineTerminators，:30）；
// 触发源 onDidChangeConfiguration（:37）/onDidChangeModel（:45）/onDidChangeModelContent
// 非 undo（:50）；auto 档直接 removeUnusualLineTerminators（:70），prompt 档弹对话框
// （:88-104），拒绝后按模型写 ignore 状态（:110）。
//
// 载体差异（登记）：
//   1. EditorOption.unusualLineTerminators 配置 → setUnusualLineTerminatorsConfig 静态
//      配置承载（配置装配随 EditorOption 单元登记 gap）。
//   2. IDialogService.confirm 对话框（:88-104）→ CLI 宿主无对话框通道：prompt 档退化
//      与 auto 同承载（自动移除），对话框交互面登记 gap。
//   3. model.mightContainUnusualLineTerminators 快速标记（:64）→ 直接全文扫描承载
//      （Scintilla 无该标记位；探测代价 O(n) 文本包含判定）。
//   4. removeUnusualLineTerminators(selections)（ITextModel 契约）→ undo 组内按字节
//      定位逐个删除（选区保持语义由 SETSEL 回放承载）。
//   5. ignore 状态（ICodeEditorService per-model 存储，:110）不承载（随差异 2 一并退化）。
//   6. onDidChangeModelContent 的 isUndoing 判据（:51）→ 不承载（Scintilla modified
//      信号无 undoing 标记；undo 造成的异常终止符会被再次移除，语义差异登记）。

#include <QObject>

#include "editor/browser/editorExtensions.h"
#include "editor/browser/services/codeEditorService.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {

// 对位 UnusualLineTerminatorsDetector（unusualLineTerminators.ts:26）。
class UnusualLineTerminatorsDetector final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.unusualLineTerminatorsDetector"; // 对位 :28
    static UnusualLineTerminatorsDetector *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 载体差异 1：基准 EditorOption 分档 → 枚举 + 静态配置。
    enum class Mode
    {
        Auto,
        Off,
        Prompt
    };

    explicit UnusualLineTerminatorsDetector(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    void dispose() override;

    // 对位 :72 _checkForUnusualLineTerminators（public：测试/宿主观察入口）。
    void checkForUnusualLineTerminators();

    static void setConfig(Mode mode) { s_config = mode; } // 载体差异 1
    static Mode config() { return s_config; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    QTimer m_checkTimer; // modified → 0ms 延迟检查（通知内不可改文档，见 cpp 构造注记）
    inline static Mode s_config = Mode::Auto;
};

} // namespace nextpilot::plotscope::editor

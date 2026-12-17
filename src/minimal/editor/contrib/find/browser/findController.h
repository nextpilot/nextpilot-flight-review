#pragma once

// findController.h —— 对位 VSCode `editor/contrib/find/browser/findController.ts`（1.148.0）。
//
// 基准出处：FindStartFocusAction(:68) / IFindStartOptions(:74) / IFindStartArguments(:85)、
//   CommonFindController(:95, ID 'editor.contrib.findController')、FindController(:462,
//   extends CommonFindController implements IFindController)、StartFindWithArgsAction(:618)、
//   StartFindWithSelectionAction(:667)、MatchFindAction(:703, abstract)、
//   MoveToMatchFindAction(:818)、SelectionMatchFindAction(:935, abstract)、
//   NextSelectionMatchFindAction(:964) / PreviousSelectionMatchFindAction(:984)。
//
// 载体差异（登记）：
//   1. Promise<void> run → 同步 QVariant run（编辑器命令同步分派，同各 contrib Action）。
//   2. 多服务注入（IStorageService/IClipboardService/...）→ 本仓编辑器直取面；控制器仅承载
//      查找启动/匹配分派契约，服务字段以最小面登记。
//   3. ICodeEditor 单聚焦编辑器 → ScintillaEditorWidget*（同全仓编辑器载体）。
//   4. 多选区 → 单区间（同 linesOperations）。

#include "base/common/lifecycle.h"
#include "editor/browser/editorExtensions.h"
#include "editor/contrib/find/browser/findWidget.h"

#include <memory>
#include <optional>

namespace nextpilot::plotscope::editor {

// 对位 findController.ts:68 FindStartFocusAction（查找启动焦点去向）。
enum class FindStartFocusAction
{
    NoFocusChange,
    FocusFindInput,
    FocusReplaceInput,
};

// 对位 findController.ts:74 IFindStartOptions：查找启动的完整选项面。
struct IFindStartOptions
{
    bool forceRevealReplace = false;
    QString seedSearchStringFromSelection; // 'none' | 'single' | 'multiple'
    bool seedSearchStringFromNonEmptySelection = false;
    bool seedSearchStringFromGlobalClipboard = false;
    FindStartFocusAction shouldFocus = FindStartFocusAction::NoFocusChange;
    bool shouldAnimate = true;
    bool updateSearchScope = false;
    bool loop = false;
};

// 对位 findController.ts:85 IFindStartArguments：actions.find 命令的可选参数。
struct IFindStartArguments
{
    std::optional<QString> searchString;
    std::optional<QString> replaceString;
    std::optional<bool> isRegex;
    std::optional<bool> matchWholeWord;
    std::optional<bool> isCaseSensitive;
    std::optional<bool> preserveCase;
    std::optional<bool> findInSelection;
};

// 对位 findController.ts:95 CommonFindController extends Disposable implements IEditorContribution：
// 查找控制器的公共基类（find widget 可见性 + 查找状态）。C++ 承载为 EditorAction 可消费的
// 控制器契约面；构造取聚焦编辑器。
class CommonFindController : public base::Disposable
{
public:
    static constexpr const char *ID = "editor.contrib.findController";
    static CommonFindController *get(scintillaeditor::ScintillaEditorWidget *editor);

    explicit CommonFindController(scintillaeditor::ScintillaEditorWidget *editor);
    ~CommonFindController() override;

    // 对位 :start 启动查找（选项由 IFindStartOptions 承载）。
    virtual void start(const IFindStartOptions &opts);

protected:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    bool m_findWidgetVisible = false;
};

// 对位 findController.ts:462 FindController extends CommonFindController implements IFindController：
// 完整查找控制器（含 replace/replaceAll/global buffer term）。真继承 CommonFindController +
// IFindController（对位基准双继承面）。
class FindController : public CommonFindController, public IFindController
{
public:
    explicit FindController(scintillaeditor::ScintillaEditorWidget *editor);

    // IFindController 面（findWidget.ts:59-61）。
    void replace() override;
    void replaceAll() override;
    QString getGlobalBufferTerm() override;

protected:
    // 对位 :_start：带动效/参数的查找启动。
    void start(const IFindStartOptions &opts) override;
};

// 对位 findController.ts:618 StartFindWithArgsAction extends EditorAction：带参数启动查找。
class StartFindWithArgsAction final : public EditorAction
{
public:
    StartFindWithArgsAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 findController.ts:667 StartFindWithSelectionAction extends EditorAction：用选区启动查找。
class StartFindWithSelectionAction final : public EditorAction
{
public:
    StartFindWithSelectionAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 findController.ts:703 abstract MatchFindAction extends EditorAction：
// 匹配查找命令基类，_run(controller) 由子类实现（基准 :721 抽象）。
class MatchFindAction : public EditorAction
{
public:
    explicit MatchFindAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    virtual bool _run(CommonFindController *controller) = 0;
};

// 对位 findController.ts:818 MoveToMatchFindAction extends EditorAction：移动到匹配查找命令。
class MoveToMatchFindAction final : public EditorAction
{
public:
    MoveToMatchFindAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 findController.ts:935 abstract SelectionMatchFindAction extends EditorAction：
// 选区匹配查找命令基类，_run(controller) 由子类实现（基准 :963 抽象）。
class SelectionMatchFindAction : public EditorAction
{
public:
    explicit SelectionMatchFindAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    virtual bool _run(CommonFindController *controller) = 0;
};

// 对位 findController.ts:964 NextSelectionMatchFindAction extends SelectionMatchFindAction。
class NextSelectionMatchFindAction final : public SelectionMatchFindAction
{
public:
    NextSelectionMatchFindAction();

protected:
    bool _run(CommonFindController *controller) override;
};

// 对位 findController.ts:984 PreviousSelectionMatchFindAction extends SelectionMatchFindAction。
class PreviousSelectionMatchFindAction final : public SelectionMatchFindAction
{
public:
    PreviousSelectionMatchFindAction();

protected:
    bool _run(CommonFindController *controller) override;
};

// 对位 findController.ts 命令注册段：actions.find（Ctrl+F）与
// editor.action.startFindReplaceAction（Ctrl+H）。无模型时早退；返回登记句柄（对位 IDisposable）。
std::unique_ptr<base::IDisposable> registerFindActions();

} // namespace nextpilot::plotscope::editor

#pragma once

// parameterHints.h —— 对位 VSCode `editor/contrib/parameterHints/browser/`
// parameterHints.ts + parameterHintsModel.ts + provideSignatureHelp.ts（1.148.0）。
//
// 基准出处：parameterHintsModel.ts :50 ParameterHintsModel（:104 cancel、:120 trigger、
// triggerChars/retriggerChars 记账 :65-66）、provideSignatureHelp.ts :25 provideSignatureHelp
// （registry 序逐 provider，首个非空返回）、:66 _executeSignatureHelpProvider 命令；
// parameterHints.ts :19 ParameterHintsController（ID 'editor.controller.parameterHints'，
// :59 cancel/:64 previous/:69 next/:74 trigger）、TriggerParameterHintsAction（:88
// 'editor.action.triggerParameterHints'）、closeParameterHints/showPrevParameterHint/
// showNextParameterHint 三 EditorCommand（:104-140），注册 :143-144。
//
// 载体差异（登记）：
//   1. ParameterHintsWidget（悬浮签名面板 + Context.Visible/MultipleSignatures context key）
//      parameterHintsWidget 覆层承载（E1-C2 gap 清理补录，载体差异见
//      parameterHintsWidget.h）；模型 onHintsChanged 语义以结果缓存 +
//      hints() 读取面承载。
//   2. 事件订阅面（onDidBlurEditorWidget/onDidChangeModel/... onDidType 触发字符重触发）
//      不承载（同 linkedEditing 差异 2：单回调挂点），trigger 收敛为命令/action 显式调用。
//   3. previous/next 多签名切换以模型 activeSignature 记账承载（对位 widget.previous/next
//      的游标移动语义）。

#include <QList>
#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/parameterHints/browser/parameterHintsWidget.h"
#include "editor/common/editorCommon.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 parameterHintsModel.ts :50 ParameterHintsModel。
class ParameterHintsModel
{
public:
    explicit ParameterHintsModel(scintillaeditor::ScintillaEditorWidget *editor);

    // 宿主编辑器访问面（charAdded 触发字符钩子消费，E1-C2 gap 清理补录）。
    scintillaeditor::ScintillaEditorWidget *editor() const { return m_editor; }

    // 对位 :104 cancel(silent)：清结果；silent=false 额外 fire undefined（载体：hints 置空）。
    void cancel(bool silent = false);
    // 对位 :120 trigger(context, delay)：provider 求值 → 结果缓存。
    bool trigger(const SignatureHelpContext &context);
    // 对位 onChangedHints 读取面（载体差异 1：结果缓存）。
    bool hasHints() const { return m_hasHints; }
    const SignatureHelp &hints() const { return m_hints; }
    // 对位 widget.previous/next：多签名游标移动（载体差异 3）。
    bool previous();
    bool next();

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    bool m_hasHints = false;
    SignatureHelp m_hints;
};

// 对位 parameterHints.ts :19 ParameterHintsController。
class ParameterHintsController final : public QObject, public IEditorContribution
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.controller.parameterHints"; // 对位 :21

    explicit ParameterHintsController(scintillaeditor::ScintillaEditorWidget *editor);

    void dispose() override;
    static ParameterHintsController *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :59-79 面：cancel/previous/next/trigger（previous/next 载体差异 3：模型记账）。
    void cancel();
    bool previous();
    bool next();
    bool trigger(const SignatureHelpContext &context);

    // 载体差异 1：hints 读取面（widget 呈现数据源）。
    const ParameterHintsModel &model() const { return m_model; }

private:
    void renderHints(); // 对位 model.onChangedHints → widget.render 事件链

    ParameterHintsModel m_model;
    ParameterHintsWidget *m_widget = nullptr;
};

// 对位 provideSignatureHelp.ts :25 provideSignatureHelp：registry 序逐 provider，
// 首个非空返回（错误静默 = onUnexpectedExternalError 同构）。
bool provideSignatureHelp(const QString &languageId, const OutlineTarget &target, int line1, int column1,
                          const SignatureHelpContext &context, SignatureHelp &out);

} // namespace nextpilot::plotscope::editor

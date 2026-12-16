#include "editor/contrib/parameterHints/browser/parameterHints.h"

#include "editor/contrib/parameterHints/browser/parameterHintsWidget.h"

#include "editor/browser/editorExtensions.h"
#include "platform/commands/common/commands.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

OutlineTarget targetOf(ScintillaEditorWidget *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
    return target;
}

} // namespace

bool provideSignatureHelp(const QString &languageId, const OutlineTarget &target, int line1, int column1,
                          const SignatureHelpContext &context, SignatureHelp &out)
{
    // 对位 provideSignatureHelp.ts :25-55：ordered 逐 provider，result 非空即返回。
    const QList<SignatureHelpProvider *> providers = signatureHelpProviderRegistry().orderedFor(languageId);
    for (SignatureHelpProvider *provider : providers)
    {
        SignatureHelp result;
        if (provider->provideSignatureHelp(target, line1, column1, context, result))
        {
            out = result;
            return true;
        }
    }
    return false;
}

ParameterHintsModel::ParameterHintsModel(ScintillaEditorWidget *editor) : m_editor(editor) {}

void ParameterHintsModel::cancel(bool silent)
{
    // 对位 :104-118 cancel：清结果；!silent 时 fire undefined（载体：hints 面复位即等价）。
    m_hasHints = false;
    m_hints = SignatureHelp();
    Q_UNUSED(silent);
}

bool ParameterHintsModel::trigger(const SignatureHelpContext &context)
{
    // 对位 :120-170 trigger：provideSignatureHelp → onChangedHints（结果命中即缓存）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    SignatureHelp result;
    if (!provideSignatureHelp(m_editor->languageId(), targetOf(m_editor), m_editor->currentLine(),
                              m_editor->currentColumn(), context, result))
    {
        cancel(true);
        return false;
    }
    m_hints = result;
    m_hasHints = true;
    return true;
}

bool ParameterHintsModel::previous()
{
    // 对位 widget.previous（多签名游标 -1，wrap）。
    if (!m_hasHints || m_hints.signatures.isEmpty())
        return false;
    m_hints.activeSignature = (m_hints.activeSignature - 1 + static_cast<int>(m_hints.signatures.size())) %
                              static_cast<int>(m_hints.signatures.size());
    return true;
}

bool ParameterHintsModel::next()
{
    // 对位 widget.next（游标 +1，wrap）。
    if (!m_hasHints || m_hints.signatures.isEmpty())
        return false;
    m_hints.activeSignature = (m_hints.activeSignature + 1) % static_cast<int>(m_hints.signatures.size());
    return true;
}

ParameterHintsController::ParameterHintsController(ScintillaEditorWidget *editor)
    : m_model(editor), m_widget(new ParameterHintsWidget(editor, this))
{
    // 对位 parameterHintsModel onDidType 面（E1-C2 gap 清理补录）：打字字符命中
    // SignatureHelpProvider 触发字符 → trigger（含 retrigger 字符面）。
    connect(editor, &ScintillaEditBase::charAdded, this,
            [this](int ch) {
                if (!m_model.editor() || !m_model.editor()->hasModel())
                    return;
                const QString s = QString(QChar(ch));
                bool matched = false;
                for (SignatureHelpProvider *provider :
                     signatureHelpProviderRegistry().allFor(m_model.editor()->languageId()))
                {
                    if (provider->triggerCharacters().contains(s)
                        || provider->retriggerCharacters().contains(s))
                    {
                        matched = true;
                        break;
                    }
                }
                if (matched)
                {
                    SignatureHelpContext ctx;
                    ctx.triggerKind = SignatureHelpTriggerKind::TriggerCharacter;
                    ctx.triggerCharacter = s;
                    if (m_model.trigger(ctx))
                        renderHints();
                }
            });
}

void ParameterHintsController::renderHints()
{
    // 对位 model.onChangedHints → widget.render 事件链（E1-C2 gap 清理补录）。
    if (m_model.hasHints())
        m_widget->render(m_model.hints(), m_model.editor()->currentLine() + 1,
                         m_model.editor()->currentColumn() + 1);
    else
        m_widget->hide();
}

void ParameterHintsController::dispose()
{
    // 对位 :82 dispose：模型清结果 + widget 隐藏。
    m_model.cancel(true);
    m_widget->hide();
}

ParameterHintsController *ParameterHintsController::get(ScintillaEditorWidget *editor)
{
    return static_cast<ParameterHintsController *>(editor->getContribution(QString::fromUtf8(ID)));
}

void ParameterHintsController::cancel() { m_model.cancel(false); }

bool ParameterHintsController::previous() { return m_model.previous(); }

bool ParameterHintsController::next() { return m_model.next(); }

bool ParameterHintsController::trigger(const SignatureHelpContext &context) { return m_model.trigger(context); }

namespace {

// 对位 parameterHints.ts :88-101 TriggerParameterHintsAction
// （'editor.action.triggerParameterHints'，"Trigger Parameter Hints"）。
class TriggerParameterHintsAction final : public EditorAction
{
public:
    TriggerParameterHintsAction()
        : EditorAction(
              {QStringLiteral("editor.action.triggerParameterHints"), QStringLiteral("Trigger Parameter Hints")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        ParameterHintsController *controller = ParameterHintsController::get(editor);
        if (!controller)
            return QVariant();
        SignatureHelpContext context;
        context.triggerKind = SignatureHelpTriggerKind::Invoke;
        return controller->trigger(context);
    }
};

// 对位 :104-140 三 EditorCommand：closeParameterHints / showPrevParameterHint /
// showNextParameterHint（precondition Context.Visible → 载体差异 1：控制器记账自校验）。
class ParameterHintsCommandBase : public EditorCommand
{
public:
    using EditorCommand::EditorCommand;
    QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor,
                              scintillaeditor::ScintillaEditorWidget *editor, const QVariantMap &args) override = 0;

protected:
    // 基准 precondition Context.Visible（parameterHintsVisible）。
    static bool visible(ParameterHintsController *controller) { return controller && controller->model().hasHints(); }
};

class CloseParameterHintsCommand final : public ParameterHintsCommandBase
{
public:
    CloseParameterHintsCommand()
        : ParameterHintsCommandBase(ICommandOptions{QStringLiteral("closeParameterHints"), std::function<bool()>(),
                                                    QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        ParameterHintsController *controller = ParameterHintsController::get(editor);
        if (!visible(controller))
            return QVariant();
        controller->cancel();
        return QVariant();
    }
};

class ShowPrevParameterHintCommand final : public ParameterHintsCommandBase
{
public:
    ShowPrevParameterHintCommand()
        : ParameterHintsCommandBase(ICommandOptions{QStringLiteral("showPrevParameterHint"), std::function<bool()>(),
                                                    QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        ParameterHintsController *controller = ParameterHintsController::get(editor);
        if (!visible(controller))
            return QVariant();
        return controller->previous();
    }
};

class ShowNextParameterHintCommand final : public ParameterHintsCommandBase
{
public:
    ShowNextParameterHintCommand()
        : ParameterHintsCommandBase(ICommandOptions{QStringLiteral("showNextParameterHint"), std::function<bool()>(),
                                                    QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        ParameterHintsController *controller = ParameterHintsController::get(editor);
        if (!visible(controller))
            return QVariant();
        return controller->next();
    }
};

struct ParameterHintsRegistrar
{
    ParameterHintsRegistrar()
    {
        static TriggerParameterHintsAction action;
        registerEditorAction(&action);
        registerEditorCommand(new CloseParameterHintsCommand());
        registerEditorCommand(new ShowPrevParameterHintCommand());
        registerEditorCommand(new ShowNextParameterHintCommand());
        // 对位 :143 registerEditorContribution(ParameterHintsController.ID, ...,
        // BeforeFirstInteraction)。
        registerEditorContribution(
            QString::fromUtf8(ParameterHintsController::ID),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * { return new ParameterHintsController(editor); },
            EditorContributionInstantiation::BeforeFirstInteraction);
        // 对位 provideSignatureHelp.ts :66-95 _executeSignatureHelpProvider（载体：
        // QVariantMap {uri, lineNumber, column, triggerCharacter}，uri 不匹配当前编辑器返回空）。
        nextpilot::plotscope::commands::commandsRegistry().registerCommand(
            QStringLiteral("_executeSignatureHelpProvider"),
            [](const instantiation::ServicesAccessor &, const QVariantMap &args) -> QVariant {
                auto *editor = EditorCommand::resolveFocusedEditor();
                if (!editor || !editor->hasModel())
                    return QVariant();
                if (!args.value(QStringLiteral("uri")).toString().isEmpty() &&
                    args.value(QStringLiteral("uri")).toString() != editor->modelUri())
                    return QVariant();
                SignatureHelpContext context;
                context.triggerKind = SignatureHelpTriggerKind::Invoke;
                context.triggerCharacter = args.value(QStringLiteral("triggerCharacter")).toString();
                SignatureHelp result;
                if (!provideSignatureHelp(editor->languageId(), targetOf(editor),
                                          args.value(QStringLiteral("lineNumber"), 1).toInt(),
                                          args.value(QStringLiteral("column"), 1).toInt(), context, result))
                    return QVariant();
                return QVariant::fromValue(result.signatures.size()); // 命中计数（基准返回 value 面）
            });
    }
};

const ParameterHintsRegistrar s_parameterHintsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

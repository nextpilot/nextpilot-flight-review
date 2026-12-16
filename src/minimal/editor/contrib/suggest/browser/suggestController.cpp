#include "editor/contrib/suggest/browser/suggestController.h"

#include "editor/browser/editorExtensions.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;
} // namespace

SuggestController::SuggestController(ScintillaEditorWidget *editor)
    : m_editor(editor), m_model(editor)
{
    // 对位 SuggestModel 订阅 editor.onDidType 面（E1-C2 gap 清理补录）：charAdded →
    // 触发字符匹配 → auto trigger（quickSuggestions 语义）。
    connect(editor, &ScintillaEditBase::charAdded, this,
            [this](int ch) { m_model.onDidType(QString(QChar(ch))); });
}

void SuggestController::dispose()
{
    // 对位 :160 dispose：cancel + 清宿主（幂等）。
    cancelSuggestWidget();
    m_editor = nullptr;
}

SuggestController *SuggestController::get(ScintillaEditorWidget *editor)
{
    return static_cast<SuggestController *>(editor->getContribution(QString::fromUtf8(ID)));
}

bool SuggestController::triggerSuggest(bool auto_)
{
    // 对位 :180-200 triggerSuggest：模型触发。
    return m_model.trigger(auto_);
}

bool SuggestController::acceptSelectedSuggestion()
{
    // 对位 :210-260 acceptSelectedSuggestion：无选中 → 未接受（基准 :220 无 selected
    // 静默）；选中 → insertText 替换 word 区间（undo 单组）→ cancel（基准 :250 面板
    // 隐藏同构）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    const int index = m_model.selectedIndex();
    const QList<CompletionItem> &items = m_model.items().items;
    if (index < 0 || index >= items.size())
        return false;
    const CompletionItem &item = items.at(index);
    const Range &r = item.range;
    const int start = static_cast<int>(m_editor->positionFromLineColumn(r.startLineNumber, r.startColumn));
    const int end = static_cast<int>(m_editor->positionFromLineColumn(r.endLineNumber, r.endColumn));
    scintillaEdit::replaceRange(m_editor, start, end,
                                item.insertText.isEmpty() ? item.label.toUtf8() : item.insertText.toUtf8());
    cancelSuggestWidget();
    return true;
}

void SuggestController::cancelSuggestWidget()
{
    // 对位 :280-290 cancelSuggestWidget。
    m_model.cancel();
    m_detailsVisible = false;
}

namespace {

// 对位 :796-835 TriggerSuggestAction（'editor.action.triggerSuggest'，"Trigger Suggest"）。
class TriggerSuggestAction final : public EditorAction
{
public:
    TriggerSuggestAction()
        : EditorAction({QStringLiteral("editor.action.triggerSuggest"), QStringLiteral("Trigger Suggest")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                 const QVariantMap &args) override
    {
        SuggestController *controller = SuggestController::get(editor);
        if (!controller)
            return QVariant();
        // 对位 :815-830：args {auto: true} → auto 触发（基准 TriggerArgs 面）。
        const bool auto_ = args.value(QStringLiteral("auto"), false).toBool();
        return controller->triggerSuggest(auto_);
    }
};

// 对位 :842-1030 SuggestCommand 12 命令（载体差异 3/4 见头注）。
class SuggestCommandBase : public EditorCommand
{
public:
    using EditorCommand::EditorCommand;
};

#define PS_SUGGEST_COMMAND(id, method)                                                                                 \
    class id##Command final : public SuggestCommandBase                                                                \
    {                                                                                                                  \
    public:                                                                                                            \
        id##Command()                                                                                                  \
            : SuggestCommandBase(ICommandOptions{QStringLiteral(#id), std::function<bool()>(), QVariantMap(),          \
                                                 QList<ICommandMenuOptions>()})                                        \
        {                                                                                                              \
        }                                                                                                              \
        QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,              \
                                  const QVariantMap &) override                                                        \
        {                                                                                                              \
            SuggestController *controller = SuggestController::get(editor);                                            \
            if (!controller)                                                                                           \
                return QVariant();                                                                                     \
            controller->method();                                                                                      \
            return QVariant();                                                                                         \
        }                                                                                                              \
    };

// 命令 id 基准逐字（基准命令 id 驼峰原样承载，见头注 :842-1030）。
PS_SUGGEST_COMMAND(selectNextSuggestion, selectNextSuggestion)
PS_SUGGEST_COMMAND(selectNextPageSuggestion, selectNextPageSuggestion)
PS_SUGGEST_COMMAND(selectLastSuggestion, selectLastSuggestion)
PS_SUGGEST_COMMAND(selectPrevSuggestion, selectPrevSuggestion)
PS_SUGGEST_COMMAND(selectPrevPageSuggestion, selectPrevPageSuggestion)
PS_SUGGEST_COMMAND(selectFirstSuggestion, selectFirstSuggestion)
PS_SUGGEST_COMMAND(focusSuggestion, focusSuggestion)
PS_SUGGEST_COMMAND(toggleSuggestionDetails, toggleSuggestionDetails)

// 独立命令（非宏面：accept/cancel 有返回/清态语义）。
class AcceptSelectedSuggestionCommand final : public SuggestCommandBase
{
public:
    AcceptSelectedSuggestionCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("acceptSelectedSuggestion"), std::function<bool()>(),
                                             QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        SuggestController *controller = SuggestController::get(editor);
        return controller && controller->acceptSelectedSuggestion() ? QVariant(true) : QVariant();
    }
};

class AcceptAlternativeSelectedSuggestionCommand final : public SuggestCommandBase
{
public:
    AcceptAlternativeSelectedSuggestionCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("acceptAlternativeSelectedSuggestion"),
                                             std::function<bool()>(), QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &args) override
    {
        // 载体差异 4：overtype 变体同 accept 语义。
        Q_UNUSED(args);
        SuggestController *controller = SuggestController::get(editor);
        return controller && controller->acceptSelectedSuggestion() ? QVariant(true) : QVariant();
    }
};

class HideSuggestWidgetCommand final : public SuggestCommandBase
{
public:
    HideSuggestWidgetCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("hideSuggestWidget"), std::function<bool()>(),
                                             QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        SuggestController *controller = SuggestController::get(editor);
        if (controller)
            controller->cancelSuggestWidget();
        return QVariant();
    }
};

class FocusAndAcceptSuggestionCommand final : public SuggestCommandBase
{
public:
    FocusAndAcceptSuggestionCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("focusAndAcceptSuggestion"), std::function<bool()>(),
                                             QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        // 对位 :911-925 focusAndAcceptSuggestion：focus + accept。
        SuggestController *controller = SuggestController::get(editor);
        if (!controller)
            return QVariant();
        controller->focusSuggestion();
        return controller->acceptSelectedSuggestion();
    }
};

struct SuggestRegistrar
{
    SuggestRegistrar()
    {
        static TriggerSuggestAction triggerSuggest;
        registerEditorAction(&triggerSuggest);
        registerEditorCommand(new AcceptSelectedSuggestionCommand());
        registerEditorCommand(new AcceptAlternativeSelectedSuggestionCommand());
        registerEditorCommand(new HideSuggestWidgetCommand());
        registerEditorCommand(new FocusAndAcceptSuggestionCommand());
        registerEditorCommand(new selectNextSuggestionCommand());
        registerEditorCommand(new selectNextPageSuggestionCommand());
        registerEditorCommand(new selectLastSuggestionCommand());
        registerEditorCommand(new selectPrevSuggestionCommand());
        registerEditorCommand(new selectPrevPageSuggestionCommand());
        registerEditorCommand(new selectFirstSuggestionCommand());
        registerEditorCommand(new focusSuggestionCommand());
        registerEditorCommand(new toggleSuggestionDetailsCommand());
        // 对位 :835 registerEditorContribution(SuggestController.ID, ...,
        // BeforeFirstInteraction)。
        registerEditorContribution(
            QString::fromUtf8(SuggestController::ID),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * { return new SuggestController(editor); },
            EditorContributionInstantiation::BeforeFirstInteraction);
    }
};

const SuggestRegistrar s_suggestRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

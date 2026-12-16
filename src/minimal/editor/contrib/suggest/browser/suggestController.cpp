#include "editor/contrib/suggest/browser/suggestController.h"

#include "editor/browser/editorExtensions.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;
} // namespace

SuggestController::SuggestController(ScintillaEditorWidget *editor) : m_editor(editor), m_model(editor)
{
    // 对位 SuggestModel 订阅 editor.onDidType 面：charAdded →
    // 触发字符匹配 → auto trigger（quickSuggestions 语义）。
    connect(editor, &ScintillaEditBase::charAdded, this, [this](int ch) { m_model.onDidType(QString(QChar(ch))); });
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

bool SuggestController::acceptSelectedSuggestion(bool keepAlternatives)
{
    // 对位 :210-260 acceptSelectedSuggestion：无选中 → 未接受（基准 :220 无 selected
    // 静默）；选中 → insertText 替换 word 区间（undo 单组）→ :478-493 备选保留
    // （keepAlternatives，载体差异 7）→ :505 model.clear（cancel 记账面；widget
    // 呈现面不承载 → 面板隐藏不触发，载体差异 1）。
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
    if (keepAlternatives)
    {
        // 对位 :478-493 KeepAlternativeSuggestions：备选集记账 + 回调（undo-then-insert
        // 载体差异 7：SCI_UNDO 单组同构 → 重插下一条）。
        m_alternatives.set(m_model.items(), index, [this](int, const CompletionItem &next) {
            if (!m_editor || !m_editor->hasModel())
                return;
            m_editor->send(SCI_UNDO);
            const Range &nr = next.range;
            const int ns = static_cast<int>(m_editor->positionFromLineColumn(nr.startLineNumber, nr.startColumn));
            const int ne = static_cast<int>(m_editor->positionFromLineColumn(nr.endLineNumber, nr.endColumn));
            scintillaEdit::replaceRange(m_editor, ns, ne,
                                        next.insertText.isEmpty() ? next.label.toUtf8() : next.insertText.toUtf8());
        });
    }
    m_model.cancel();
    return true;
}

bool SuggestController::triggerSuggestAndAcceptBest()
{
    // 对位 :609-668 triggerSuggestAndAcceptBest（载体差异 5：同步承载）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    // 对位 :657-660 trigger({auto:false, shy:true})。
    if (!m_model.trigger(false))
        return false;
    // 对位 :648-650：无结果 → fallback（载体差异 5：不承载 → false）。
    const QList<CompletionItem> &items = m_model.items().items;
    if (items.isEmpty())
        return false;
    // 对位 :651-653 memory select（trigger 已定 selectedIndex，载体差异 5：NoMemory
    // 默认 topScore 首项 → 0）。
    const int index = m_model.selectedIndex() >= 0 ? m_model.selectedIndex() : 0;
    if (index >= items.size())
        return false;
    const CompletionItem &item = items.at(index);
    // 对位 :620-641 makesTextEdit 判定：同步契约无 snippet/additionalTextEdits
    // 面（载体差异 2）→ 比较区间文本与 insertText（不等长或不等内容 → makes edit）。
    const Range &r = item.range;
    const int start = static_cast<int>(m_editor->positionFromLineColumn(r.startLineNumber, r.startColumn));
    const int end = static_cast<int>(m_editor->positionFromLineColumn(r.endLineNumber, r.endColumn));
    const QByteArray insertBytes = item.insertText.isEmpty() ? item.label.toUtf8() : item.insertText.toUtf8();
    const long textNowLen = end - start;
    QByteArray textNow;
    if (textNowLen > 0)
    {
        m_editor->send(SCI_SETTARGETRANGE, start, end);
        const sptr_t len = m_editor->send(SCI_GETTARGETTEXT);
        textNow.resize(static_cast<int>(len));
        m_editor->send(SCI_GETTARGETTEXT, 0, reinterpret_cast<sptr_t>(textNow.data()));
    }
    const bool makesTextEdit = textNowLen != static_cast<long>(insertBytes.size()) || textNow != insertBytes;
    if (!makesTextEdit)
        return false; // 对位 :655-657：不产生编辑 → fallback（载体差异 5）。
    // 对位 :658-659：pushUndoStop（载体差异 5 不承载）+ 插入 + 备选保留
    // （InsertFlags.KeepAlternativeSuggestions，载体差异 7）。
    scintillaEdit::replaceRange(m_editor, start, end, insertBytes);
    if (index < items.size() - 1)
    {
        m_alternatives.set(m_model.items(), index, [this](int, const CompletionItem &next) {
            if (!m_editor || !m_editor->hasModel())
                return;
            m_editor->send(SCI_UNDO);
            const Range &nr = next.range;
            const int ns = static_cast<int>(m_editor->positionFromLineColumn(nr.startLineNumber, nr.startColumn));
            const int ne = static_cast<int>(m_editor->positionFromLineColumn(nr.endLineNumber, nr.endColumn));
            scintillaEdit::replaceRange(m_editor, ns, ne,
                                        next.insertText.isEmpty() ? next.label.toUtf8() : next.insertText.toUtf8());
        });
    }
    m_model.cancel(); // 对位 :505 model.clear()。
    return true;
}

void SuggestController::cancelSuggestWidget()
{
    // 对位 :280-290 cancelSuggestWidget + :313 alternatives.reset。
    m_model.cancel();
    m_alternatives.reset();
    m_detailsVisible = false;
    m_detailsFocus = false;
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

// 对位 :842-1115 SuggestCommand 17 命令（载体差异 3/4/5/6 见头注）。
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
PS_SUGGEST_COMMAND(toggleExplainMode, toggleExplainMode)         // 对位 :1040-1048
PS_SUGGEST_COMMAND(toggleSuggestionFocus, toggleSuggestionFocus) // 对位 :1050-1062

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
        // 对位 :898-921 acceptAlternativeSelectedSuggestion（载体差异 4：
        // keepAlternativeSuggestions=false 同 accept 语义，overtype 面差异载体 gap）。
        Q_UNUSED(args);
        SuggestController *controller = SuggestController::get(editor);
        return controller && controller->acceptSelectedSuggestion(false) ? QVariant(true) : QVariant();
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

// 对位 :1065-1115 tab completions 三命令（前置 context key 不承载，载体差异 6）。
class InsertBestCompletionCommand final : public SuggestCommandBase
{
public:
    InsertBestCompletionCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("insertBestCompletion"), std::function<bool()>(),
                                             QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &args) override
    {
        // 对位 :1076-1078 triggerSuggestAndAcceptBest({fallback:'tab', ...arg})——
        // fallback 载体差异 5 不承载（宿主按键链 Tab 原生语义）。
        Q_UNUSED(args);
        SuggestController *controller = SuggestController::get(editor);
        return controller && controller->triggerSuggestAndAcceptBest() ? QVariant(true) : QVariant();
    }
};

class InsertNextSuggestionCommand final : public SuggestCommandBase
{
public:
    InsertNextSuggestionCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("insertNextSuggestion"), std::function<bool()>(),
                                             QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        // 对位 :1093 acceptNextSuggestion。
        SuggestController *controller = SuggestController::get(editor);
        if (controller)
            controller->acceptNextSuggestion();
        return QVariant();
    }
};

class InsertPrevSuggestionCommand final : public SuggestCommandBase
{
public:
    InsertPrevSuggestionCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("insertPrevSuggestion"), std::function<bool()>(),
                                             QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        // 对位 :1110 acceptPrevSuggestion。
        SuggestController *controller = SuggestController::get(editor);
        if (controller)
            controller->acceptPrevSuggestion();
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
        registerEditorCommand(new toggleExplainModeCommand());
        registerEditorCommand(new toggleSuggestionFocusCommand());
        // 对位 :1065-1115 tab completions 三命令（载体差异 6）。
        registerEditorCommand(new InsertBestCompletionCommand());
        registerEditorCommand(new InsertNextSuggestionCommand());
        registerEditorCommand(new InsertPrevSuggestionCommand());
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

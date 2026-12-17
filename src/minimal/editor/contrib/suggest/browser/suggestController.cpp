#include "editor/contrib/suggest/browser/suggestController.h"

#include "editor/browser/editorExtensions.h"
#include "platform/commands/common/commands.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

// ---- suggestController.ts:54 LineSuffix ----

LineSuffix::LineSuffix(scintillaeditor::ScintillaEditorWidget *model, const core::Position &position)
    : m_model(model), m_position(position)
{
    // 对位 :67-77：mid-of-line 时记录 marker（本仓以字节位置承载，Scintilla 装饰面由
    // suggest widget 装配；此处只记位置，登记载体差异同文件头注 1）。
    if (m_model && m_model->hasModel())
        m_marker = static_cast<int>(m_model->send(SCI_POSITIONFROMLINE, m_position.lineNumber)) + m_position.column - 1;
}

void LineSuffix::dispose() { m_marker = -1; }

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 替换区间文本读取（SCI_TARGET 面封装，备选快照比对用）。
QByteArray rangeText(ScintillaEditorWidget *editor, int start, int end)
{
    if (end <= start)
        return QByteArray();
    editor->send(SCI_SETTARGETRANGE, start, end);
    const sptr_t len = editor->send(SCI_GETTARGETTEXT);
    QByteArray text(static_cast<int>(len), '\0');
    editor->send(SCI_GETTARGETTEXT, 0, reinterpret_cast<sptr_t>(text.data()));
    return text;
}

// 备选插入（对位 _insertSuggestion 的 insertText 应用面：range 区间替换）。
void insertSuggestionText(ScintillaEditorWidget *editor, const CompletionItem &item)
{
    const core::IRange &r = item.range;
    const int s = static_cast<int>(editor->positionFromLineColumn(r.startLineNumber, r.startColumn));
    const int e = static_cast<int>(editor->positionFromLineColumn(r.endLineNumber, r.endColumn));
    scintillaEdit::replaceRange(editor, s, e,
                                item.insertText.isEmpty() ? item.label.toUtf8() : item.insertText.toUtf8());
}

// 整文档快照（对位 :481 modelVersionNow = model.getAlternativeVersionId() 的载体
// 承载，见头注差异 8：Scintilla 无 alternativeVersionId 面（undo 递增的单调计数
// 无法区分"用户已 undo"）→ 插入前整文档快照承载：回调时文档已恢复快照 = 用户
// 手动 undo 过 → 跳过 SCI_UNDO，避免二次回退）。
QByteArray snapshotDocument(ScintillaEditorWidget *editor)
{
    const sptr_t len = editor->send(SCI_GETTEXTLENGTH);
    QByteArray text(static_cast<int>(len) + 1, '\0');
    editor->send(SCI_GETTEXT, static_cast<sptr_t>(len) + 1, reinterpret_cast<sptr_t>(text.data()));
    text.truncate(static_cast<int>(len));
    return text;
}

// 备选回调（对位 :478-493 KeepAlternativeSuggestions 的 acceptNext 回调体）：
// while (model.canUndo()) { if (modelVersionNow !== getAlternativeVersionId())
// model.undo(); insert(next); break; }——载体差异 7/8：canUndo → SCI_CANUNDO；
// 版本比对 → 整文档快照比对（未被用户 undo 过才 SCI_UNDO，避免二次回退）；
// insert(next) → 重插下一条（NoBeforeUndoStop/NoAfterUndoStop 同构：replaceRange
// 不追加 undo stop）。
std::function<void(const ISelectedSuggestion &)> makeAlternativesCallback(ScintillaEditorWidget *editor,
                                                                          const QByteArray &beforeDoc)
{
    return [editor, beforeDoc](const ISelectedSuggestion &selected) {
        if (!editor || !editor->hasModel())
            return;
        if (editor->send(SCI_CANUNDO))
        {
            // 对位 :482-484：modelVersionNow !== 当前版本 → undo（快照判据，差异 8）。
            if (snapshotDocument(editor) != beforeDoc)
                editor->send(SCI_UNDO);
            // 对位 :485-491：insert(next, NoBeforeUndoStop | NoAfterUndoStop)。
            insertSuggestionText(editor, selected.item);
        }
    };
}

} // namespace

SuggestController::SuggestController(ScintillaEditorWidget *editor)
    : m_editor(editor), m_model(editor), m_alternatives(editor)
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

bool SuggestController::acceptSelectedSuggestion(bool keepAlternativeSuggestions, bool alternativeOverwriteConfig)
{
    // 对位 :210-260 acceptSelectedSuggestion：无选中 → 未接受（基准 :220 无 selected
    // 静默）；选中 → insertText 替换 word 区间（undo 单组）→ :478-493 备选保留
    // （keepAlternativeSuggestions，载体差异 7）→ :505 model.clear（cancel 记账面；
    // widget 呈现面不承载 → 面板隐藏不触发，载体差异 1）。alternativeOverwriteConfig
    // 对位 :679-681 flag 记账（overtype 呈现面差异，载体差异 4）。
    Q_UNUSED(alternativeOverwriteConfig);
    if (!m_editor || !m_editor->hasModel())
        return false;
    const int index = m_model.selectedIndex();
    const QList<CompletionItem> &items = m_model.items().items;
    if (index < 0 || index >= items.size())
        return false;
    const CompletionItem &item = items.at(index);
    if (keepAlternativeSuggestions)
    {
        // 对位 :478-493 KeepAlternativeSuggestions：备选集记账 + 回调（set 内部
        // 自判有无备选——基准 :667 恒传 flag，末项回环到 0 仍算有备选）。基准
        // 顺序：_insertSuggestion 先执行编辑后 set（event = 选中项），此处同构
        // ——快照在插入前取，set 挂在插入后（插入自身的光标变化不触发复位监听）。
        const QByteArray beforeDoc = snapshotDocument(m_editor);
        insertSuggestionText(m_editor, item);
        m_alternatives.set(m_model.completionModel(), index, makeAlternativesCallback(m_editor, beforeDoc));
    }
    else
        insertSuggestionText(m_editor, item);
    m_model.cancel();
    return true;
}

bool SuggestController::triggerSuggestAndAcceptBest(const QVariantMap &arg)
{
    // 对位 :609-668 triggerSuggestAndAcceptBest(arg: {fallback})（载体差异 5：
    // 同步承载）。fallback = arg.fallback 缺省 'tab'（对位 :1076 命令面展开）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    const QString fallback = arg.value(QStringLiteral("fallback"), QStringLiteral("tab")).toString();
    // 对位 :615-619 fallback 闭包：光标未动时 executeCommand(arg.fallback)。
    const long posNow = static_cast<long>(m_editor->send(SCI_GETCURRENTPOS));
    const auto runFallback = [this, posNow, fallback]() {
        if (m_editor && m_editor->hasModel() && static_cast<long>(m_editor->send(SCI_GETCURRENTPOS)) == posNow)
            commands::commandsRegistry().executeById(fallback, QVariantMap()); // 对位 :618。
    };
    // 对位 :657-660 trigger({auto:false, shy:true})。
    if (!m_model.trigger(false))
        return false;
    // 对位 :648-650：无结果 → fallback。
    const QList<CompletionItem> &items = m_model.items().items;
    if (items.isEmpty())
    {
        runFallback();
        return false;
    }
    // 对位 :651-653 memory select（trigger 已定 selectedIndex，载体差异 5：NoMemory
    // 默认 topScore 首项 → 0）。
    const int index = m_model.selectedIndex() >= 0 ? m_model.selectedIndex() : 0;
    if (index >= items.size())
        return false;
    const CompletionItem &item = items.at(index);
    // 对位 :620-641 makesTextEdit 判定：同步契约无 snippet/additionalTextEdits
    // 面（载体差异 2）→ 比较区间文本与 insertText（不等长或不等内容 → makes edit）。
    const core::IRange &r = item.range;
    const int start = static_cast<int>(m_editor->positionFromLineColumn(r.startLineNumber, r.startColumn));
    const int end = static_cast<int>(m_editor->positionFromLineColumn(r.endLineNumber, r.endColumn));
    const QByteArray insertBytes = item.insertText.isEmpty() ? item.label.toUtf8() : item.insertText.toUtf8();
    const long textNowLen = end - start;
    const QByteArray textNow = rangeText(m_editor, start, end);
    const bool makesTextEdit = textNowLen != static_cast<long>(insertBytes.size()) || textNow != insertBytes;
    if (!makesTextEdit)
    {
        runFallback(); // 对位 :655-657：不产生编辑 → fallback。
        return false;
    }
    // 对位 :658-660：pushUndoStop（载体差异 5 不承载）+ _insertSuggestion(
    // {index, item, model}, KeepAlternativeSuggestions | NoBeforeUndoStop |
    // NoAfterUndoStop)——KeepAlternativeSuggestions 恒传（基准 :667），有无备选
    // 由 suggestAlternatives.set 内部自判；快照在插入前取（差异 8）。
    const QByteArray beforeDoc = snapshotDocument(m_editor);
    insertSuggestionText(m_editor, item);
    m_alternatives.set(m_model.completionModel(), index, makeAlternativesCallback(m_editor, beforeDoc));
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
        // 对位 :846 x.acceptSelectedSuggestion(true, false)。
        SuggestController *controller = SuggestController::get(editor);
        return controller && controller->acceptSelectedSuggestion(true, false) ? QVariant(true) : QVariant();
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
        // 对位 :890 x.acceptSelectedSuggestion(false, true)（载体差异 4）。
        Q_UNUSED(args);
        SuggestController *controller = SuggestController::get(editor);
        return controller && controller->acceptSelectedSuggestion(false, true) ? QVariant(true) : QVariant();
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
        return controller->acceptSelectedSuggestion(true, false);
    }
};

// 对位 :1065-1115 tab completions 三命令（前置 context key 未实现，载体差异 6）。
class insertBestCompletionCommand final : public SuggestCommandBase
{
public:
    insertBestCompletionCommand()
        : SuggestCommandBase(ICommandOptions{QStringLiteral("insertBestCompletion"), std::function<bool()>(),
                                             QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &args) override
    {
        // 对位 :1076-1078 x.triggerSuggestAndAcceptBest(isObject(arg) ?
        // {fallback: 'tab', ...arg} : {fallback: 'tab'})——fallback 展开面在
        // triggerSuggestAndAcceptBest 内承载（缺省 'tab'，载体差异 5）。
        SuggestController *controller = SuggestController::get(editor);
        return controller && controller->triggerSuggestAndAcceptBest(args) ? QVariant(true) : QVariant();
    }
};

class insertNextSuggestionCommand final : public SuggestCommandBase
{
public:
    insertNextSuggestionCommand()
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

class insertPrevSuggestionCommand final : public SuggestCommandBase
{
public:
    insertPrevSuggestionCommand()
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
        registerEditorCommand(new insertBestCompletionCommand());
        registerEditorCommand(new insertNextSuggestionCommand());
        registerEditorCommand(new insertPrevSuggestionCommand());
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

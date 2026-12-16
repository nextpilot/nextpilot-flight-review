#include "editor/contrib/bracketMatching/browser/bracketMatching.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {

using scintillaeditor::ScintillaEditorWidget;

// 对位 RunOnceScheduler 防抖时长（bracketMatching.ts:125 new RunOnceScheduler(..., 50)）。
constexpr int kUpdateDelayMs = 50;
// 对位 :306 selections.length > 100 停用上限（单区间承载后不可达，保留对位）。
constexpr int kMaxSelectionCount = 100;
// indicator 槽位（头注差异 1：8 = 定义悬停、9 = 链接悬停、10 = 括号匹配）。
constexpr int kBracketMatchIndicator = 10;
// 对位 registerColor('editorBracketMatchForeground', '#A0A0A0', ...)（差异 8）。
constexpr unsigned int kBracketMatchForeground = 0xA0A0A0;

// 1 基行列 → 字节偏移（suggestInlineCompletions 同构助手，OutlineTarget.source 承载约定）。
int offsetOfLineColumn(const QByteArray &source, int line1, int column1)
{
    int line = 1;
    int col = 1;
    const int n = source.size();
    for (int i = 0; i < n; ++i)
    {
        if (line == line1 && col == column1)
            return i;
        if (source.at(i) == '\n')
        {
            ++line;
            col = 1;
        }
        else
        {
            ++col;
        }
    }
    return n;
}

// 字节偏移 → 1 基行列（同上）。
void lineColumnOfOffset(const QByteArray &source, int offset, int &line1, int &column1)
{
    line1 = 1;
    column1 = 1;
    const int n = qMin(offset, source.size());
    for (int i = 0; i < n; ++i)
    {
        if (source.at(i) == '\n')
        {
            ++line1;
            column1 = 1;
        }
        else
        {
            ++column1;
        }
    }
}

// 字节偏移 → 单字符 Range（括号恒为单字节字符，Brackets [Range,Range] 承载）。
// 端点 +1 同样按字节换算（行尾括号的 end 位置跨行，与列+1 推导不兼容）。
core::Range bracketRange(const QByteArray &source, int offset)
{
    int sl = 1;
    int sc = 1;
    int el = 1;
    int ec = 1;
    lineColumnOfOffset(source, offset, sl, sc);
    lineColumnOfOffset(source, offset + 1, el, ec);
    return {sl, sc, el, ec};
}

} // namespace

BracketMatchingController::BracketMatchingController(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 对位 :125 _updateBracketsSoon(new RunOnceScheduler(..., 50))（差异 5）。
    m_updateTimer.setSingleShot(true);
    m_updateTimer.setInterval(kUpdateDelayMs);
    connect(&m_updateTimer, &QTimer::timeout, this, &BracketMatchingController::updateBrackets);

    // 对位 :126 onDidChangeCursorPosition → scheduleUpdate。
    connect(editor, &ScintillaEditBase::updateUi, this, [this]() { scheduleUpdate(); });
    // 对位 :132 onDidChangeModelContent → scheduleUpdate（ScintillaEditBase::modified）。
    connect(editor, &ScintillaEditBase::modified, this, [this]() { scheduleUpdate(); });
    // 对位 :158/:161 onDidBlurEditorWidget / onDidFocusEditorWidget → scheduleUpdate。
    connect(editor, &ScintillaEditBase::focusChanged, this, [this](bool) { scheduleUpdate(); });

    // 对位 :142 构造即调度一轮（首帧光标括号面）。
    scheduleUpdate();
}

BracketMatchingController *BracketMatchingController::get(ScintillaEditorWidget *editor)
{
    // 对位 :110 editor.getContribution<ID> 的类型化包装。
    return static_cast<BracketMatchingController *>(editor->getContribution(ID));
}

void BracketMatchingController::dispose()
{
    // 对位 dispose：装饰清空 + 数据清空（贡献生命周期由编辑器父子树兜底）。
    if (!m_editor)
        return;
    m_editor->send(SCI_SETINDICATORCURRENT, kBracketMatchIndicator);
    m_editor->send(SCI_INDICATORCLEARRANGE, 0, m_editor->send(SCI_GETLENGTH));
    m_lastBracketsData.clear();
    m_decoratedRanges.clear();
    m_editor = nullptr;
}

void BracketMatchingController::scheduleUpdate()
{
    // 对位 :129/:136/:146/:153/:159/:162 schedule()（防抖合并全部触发源）。
    m_updateTimer.start();
}

void BracketMatchingController::updateBrackets()
{
    // 对位 :386 _updateBrackets：never 早退（:388-391）。
    if (m_matchBrackets == MatchBrackets::Never)
    {
        setDecorations();
        return;
    }
    recomputeBrackets(); // 对位 :393
    setDecorations();
}

void BracketMatchingController::recomputeBrackets()
{
    // 对位 :295 _recomputeBrackets：无模型或无焦点 → 无括号（:299-304）。
    if (!m_editor || !m_editor->hasModel() || !m_editor->hasFocus())
    {
        m_lastBracketsData.clear();
        return;
    }
    // 对位 :305-311：selections > 100 停用（差异 4：单区间承载后不可达，常量对位保留）。
    const core::Selection selection = m_editor->getSelection();
    Q_UNUSED(kMaxSelectionCount);
    if (!selection.isEmpty())
    {
        // 对位 :325-329：仅折叠光标参与括号匹配。
        m_lastBracketsData.clear();
        return;
    }

    const core::Position position = selection.getPosition(); // 对位 :327 getStartPosition()
    const QByteArray source = m_editor->modelValue();
    const int offset = offsetOfLineColumn(source, position.lineNumber, position.column);

    // 对位 :340-349：matchBracket 优先；'always' 且无直配 → findEnclosingBrackets
    // （enclosing 分档，差异 1）。'near' 无匹配 → brackets null。
    const std::optional<BracketMatch> matched = matchBracket(source, offset);
    BracketsData data;
    data.position = position;
    if (matched)
    {
        data.hasBrackets = true;
        data.open = bracketRange(source, matched->openPos);
        data.close = bracketRange(source, matched->closePos);
    }
    else if (m_matchBrackets == MatchBrackets::Always)
    {
        const std::optional<BracketMatch> enclosing = findEnclosingBrackets(source, offset);
        if (enclosing)
        {
            data.hasBrackets = true;
            data.enclosing = true;
            data.open = bracketRange(source, enclosing->openPos);
            data.close = bracketRange(source, enclosing->closePos);
        }
    }
    m_lastBracketsData = {data};
}

void BracketMatchingController::setDecorations()
{
    // 装饰承载（差异 1：indicator 槽 10，INDIC_ROUNDBOX 对位 bracket-match 框面色）。
    if (!m_editor)
        return;
    m_editor->send(SCI_SETINDICATORCURRENT, kBracketMatchIndicator);
    for (const auto &range : m_decoratedRanges)
        m_editor->send(SCI_INDICATORCLEARRANGE, static_cast<uptr_t>(range.first),
                       static_cast<uptr_t>(range.second - range.first));
    m_decoratedRanges.clear();
    m_editor->send(SCI_INDICSETSTYLE, kBracketMatchIndicator, INDIC_ROUNDBOX);
    m_editor->send(SCI_INDICSETFORE, kBracketMatchIndicator, kBracketMatchForeground);
    if (m_matchBrackets == MatchBrackets::Never)
        return;
    const QByteArray source = m_editor->hasModel() ? m_editor->modelValue() : QByteArray();
    for (const BracketsData &data : m_lastBracketsData)
    {
        if (!data.hasBrackets)
            continue;
        for (const core::Range &range : {data.open, data.close})
        {
            const int start = offsetOfLineColumn(source, range.startLineNumber, range.startColumn);
            const int end = offsetOfLineColumn(source, range.endLineNumber, range.endColumn);
            m_editor->send(SCI_INDICATORFILLRANGE, static_cast<uptr_t>(start), static_cast<uptr_t>(end - start));
            m_decoratedRanges.append({start, end});
        }
    }
}

void BracketMatchingController::jumpToBracket()
{
    // 对位 :162 jumpToBracket：光标在括号一端 → 跳另一端；无直配 → enclosing
    // 闭端；再无 → 下一个括号（:166-192）。单区间承载（差异 4）。
    if (!m_editor || !m_editor->hasModel())
        return;
    const core::Selection selection = m_editor->getSelection();
    const core::Position position = selection.getPosition();
    const QByteArray source = m_editor->modelValue();
    const int offset = offsetOfLineColumn(source, position.lineNumber, position.column);

    std::optional<int> target;
    const std::optional<BracketMatch> matched = matchBracket(source, offset);
    if (matched)
    {
        const core::Range open = bracketRange(source, matched->openPos);
        const core::Range close = bracketRange(source, matched->closePos);
        if (open.containsPosition(position) && !close.containsPosition(position))
            target = matched->closePos; // brackets[1].getStartPosition()
        else if (close.containsPosition(position))
            target = matched->openPos; // brackets[0].getStartPosition()
    }
    else
    {
        // 对位 :181-190：无直配 → enclosing 闭端 → 下一个括号起点。
        const std::optional<BracketMatch> enclosing = findEnclosingBrackets(source, offset);
        if (enclosing)
            target = enclosing->closePos;
        else
        {
            const int next = findNextBracket(source, offset);
            if (next >= 0)
                target = next;
        }
    }
    if (!target)
        return;
    int line1 = 1;
    int column1 = 1;
    lineColumnOfOffset(source, *target, line1, column1);
    const core::Selection newSelection = core::Selection::collapsed(line1, column1);
    m_editor->setSelection(newSelection);
    m_editor->send(SCI_GOTOPOS, static_cast<uptr_t>(*target)); // 对位 :198 revealRange
}

void BracketMatchingController::selectToBracket(bool selectBrackets)
{
    // 对位 :201 selectToBracket：match → enclosing → next+match 三段 fallback
    // （:210-217）；排序后按 selectBrackets 取内/外沿，光标在闭端反向（:219-245）。
    if (!m_editor || !m_editor->hasModel())
        return;
    const core::Selection selection = m_editor->getSelection();
    const core::Position position = selection.getPosition();
    const QByteArray source = m_editor->modelValue();
    const int offset = offsetOfLineColumn(source, position.lineNumber, position.column);

    std::optional<BracketMatch> brackets = matchBracket(source, offset);
    if (!brackets)
    {
        brackets = findEnclosingBrackets(source, offset);
        if (!brackets)
        {
            const int next = findNextBracket(source, offset);
            if (next >= 0)
                brackets = matchBracket(source, next); // 对位 :213-215 nextBracket 起点 matchBracket
        }
    }
    if (!brackets)
        return;
    core::Range open = bracketRange(source, brackets->openPos);
    core::Range close = bracketRange(source, brackets->closePos);
    // 对位 :226 brackets.sort(Range.compareRangesUsingStarts)：扫描结果天然 open 在前。
    const bool reversed = close.containsPosition(position); // 对位 :233-241 闭端反向
    // 对位 :230-232/:234-240：selectFrom/selectTo 为 Position（外沿 selectBrackets
    // 取 endPosition，内沿取 startPosition），光标在闭端反向。
    core::Position selectFrom = selectBrackets ? open.getStartPosition() : open.getEndPosition();
    core::Position selectTo = selectBrackets ? close.getEndPosition() : close.getStartPosition();
    if (reversed)
        std::swap(selectFrom, selectTo);
    const core::Selection newSelection =
        core::Selection(selectFrom.lineNumber, selectFrom.column, selectTo.lineNumber, selectTo.column);
    m_editor->setSelection(newSelection);
    m_editor->send(SCI_SCROLLCARET); // 对位 :250 revealRange（GOTOPOS 会清选区，不用）
}

void BracketMatchingController::removeBrackets()
{
    // 对位 :254 removeBrackets：match → enclosing；undo 组 + 两段删除（:266-272）。
    // 删除从后往前承载（Scintilla target 通道，字节偏移失效规避）。
    if (!m_editor || !m_editor->hasModel())
        return;
    const core::Selection selection = m_editor->getSelection();
    const core::Position position = selection.getPosition();
    const QByteArray source = m_editor->modelValue();
    const int offset = offsetOfLineColumn(source, position.lineNumber, position.column);

    std::optional<BracketMatch> brackets = matchBracket(source, offset);
    if (!brackets)
        brackets = findEnclosingBrackets(source, offset); // 对位 :262-265
    if (!brackets)
        return;
    m_editor->send(SCI_BEGINUNDOACTION); // 对位 :267 pushUndoStop
    const auto closePos = static_cast<uptr_t>(brackets->closePos);
    const auto openPos = static_cast<uptr_t>(brackets->openPos);
    m_editor->send(SCI_SETTARGETSTART, closePos);
    m_editor->send(SCI_SETTARGETEND, closePos + 1);
    m_editor->send(SCI_REPLACETARGET, 0, reinterpret_cast<sptr_t>(""));
    m_editor->send(SCI_SETTARGETSTART, openPos);
    m_editor->send(SCI_SETTARGETEND, openPos + 1);
    m_editor->send(SCI_REPLACETARGET, 0, reinterpret_cast<sptr_t>(""));
    m_editor->send(SCI_ENDUNDOACTION); // 对位 :271 pushUndoStop
}

namespace {

// 对位 JumpToBracketAction（:14 'editor.action.jumpToBracket'，Ctrl+Shift+\）。
class JumpToBracketAction final : public EditorAction
{
public:
    JumpToBracketAction()
        : EditorAction({QStringLiteral("editor.action.jumpToBracket"), QStringLiteral("Go to Bracket")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (auto *controller = BracketMatchingController::get(editor))
            controller->jumpToBracket();
        return QVariant();
    }
};

// 对位 SelectToBracketAction（:38 'editor.action.selectToBracket'，args.selectBrackets）。
class SelectToBracketAction final : public EditorAction
{
public:
    SelectToBracketAction()
        : EditorAction({QStringLiteral("editor.action.selectToBracket"), QStringLiteral("Select to Bracket"), QString(),
                        nullptr, QVariantMap{{QStringLiteral("selectBrackets"), true}}})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                 const QVariantMap &args) override
    {
        // 对位 :58-61 args.selectBrackets === false → 否定（默认 true）。
        bool selectBrackets = true;
        if (args.contains(QStringLiteral("selectBrackets")) && !args.value(QStringLiteral("selectBrackets")).toBool())
            selectBrackets = false;
        if (auto *controller = BracketMatchingController::get(editor))
            controller->selectToBracket(selectBrackets);
        return QVariant();
    }
};

// 对位 RemoveBracketsAction（:66 'editor.action.removeBrackets'，Ctrl+Alt+Backspace）。
class RemoveBracketsAction final : public EditorAction
{
public:
    RemoveBracketsAction()
        : EditorAction({QStringLiteral("editor.action.removeBrackets"), QStringLiteral("Remove Brackets")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (auto *controller = BracketMatchingController::get(editor))
            controller->removeBrackets();
        return QVariant();
    }
};

// 对位 :415-417 registerEditorContribution(AfterFirstRender) + registerEditorAction 三连。
struct BracketMatchingRegistrar
{
    BracketMatchingRegistrar()
    {
        static JumpToBracketAction jumpToBracket;
        static SelectToBracketAction selectToBracket;
        static RemoveBracketsAction removeBrackets;
        registerEditorAction(&jumpToBracket);
        registerEditorAction(&selectToBracket);
        registerEditorAction(&removeBrackets);
        registerEditorContribution(
            QString::fromUtf8(BracketMatchingController::ID),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * {
                return new BracketMatchingController(editor, editor);
            },
            EditorContributionInstantiation::AfterFirstRender);
    }
};

const BracketMatchingRegistrar s_bracketMatchingRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

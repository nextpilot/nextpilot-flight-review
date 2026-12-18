#include "editor/contrib/bracketMatching/browser/bracketMatching.h"

#include "editor/browser/editorBrowser.h"

#include "editor/common/core/editOperation.h"

namespace nextpilot::plotscope::editor {

namespace {

using editor::ICodeEditor;

// 对位 RunOnceScheduler 防抖时长（bracketMatching.ts:125 new RunOnceScheduler(..., 50)）。
constexpr int kUpdateDelayMs = 50;
// 对位 :306 selections.length > 100 停用上限（单区间承载后不可达，保留对位）。
constexpr int kMaxSelectionCount = 100;
// 对位 bracketMatching.ts:207 MODEL_DECORATION_OPTIONS className 'bracket-match'：
// 装饰经 ICodeEditor.deltaDecorations 投放，className 承载语义，样式映射归承载层。
constexpr char kBracketMatchClassName[] = "bracket-match";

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

BracketMatchingController::BracketMatchingController(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 对位 :125 _updateBracketsSoon(new RunOnceScheduler(..., 50))（差异 5）。
    m_updateTimer.setSingleShot(true);
    m_updateTimer.setInterval(kUpdateDelayMs);
    connect(&m_updateTimer, &QTimer::timeout, this, &BracketMatchingController::updateBrackets);

    // 对位 :126 onDidChangeCursorPosition → scheduleUpdate。
    m_disposables.add(editor->onDidChangeCursorPosition([this](const auto &) { scheduleUpdate(); }));
    // 对位 :132 onDidChangeModelContent → scheduleUpdate。
    m_disposables.add(editor->onDidChangeModelContent([this](const auto &) { scheduleUpdate(); }));
    // 对位 :158/:161 onDidBlurEditorWidget / onDidFocusEditorWidget → scheduleUpdate。
    m_disposables.add(editor->onDidFocusEditorText([this] { scheduleUpdate(); }));
    m_disposables.add(editor->onDidBlurEditorText([this] { scheduleUpdate(); }));

    // 对位 :142 构造即调度一轮（首帧光标括号面）。
    scheduleUpdate();
}

BracketMatchingController *BracketMatchingController::get(editor::ICodeEditor *editor)
{
    // 对位 :110 editor.getContribution<ID> 的类型化包装。
    return static_cast<BracketMatchingController *>(editor->getContribution(ID));
}

void BracketMatchingController::dispose()
{
    // 对位 dispose：装饰清空 + 数据清空（贡献生命周期由编辑器父子树兜底）。
    if (!m_editor)
        return;
    if (!m_decorationIds.isEmpty())
        m_editor->deltaDecorations(m_decorationIds, {});
    m_decorationIds.clear();
    m_lastBracketsData.clear();
    m_disposables.dispose();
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
    if (!m_editor || !m_editor->hasModel() || !m_editor->hasWidgetFocus())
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
    // 对位 bracketMatching.ts:194-210 _setDecorations：经 ICodeEditor 契约投放 className 装饰，
    // 承载层翻译成 SCI 高亮（对位 links.cpp / wordHighlighter 的装饰路径）。
    if (!m_editor)
        return;
    QList<editor::IModelDeltaDecoration> decorations;
    if (m_matchBrackets != MatchBrackets::Never)
    {
        for (const BracketsData &data : m_lastBracketsData)
        {
            if (!data.hasBrackets)
                continue;
            for (const core::Range &range : {data.open, data.close})
            {
                editor::IModelDeltaDecoration deco;
                deco.range = range;
                deco.options.className = QString::fromLatin1(kBracketMatchClassName);
                decorations.append(deco);
            }
        }
    }
    m_decorationIds = m_editor->deltaDecorations(m_decorationIds, decorations);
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
    // 对位 :198 revealRange：走契约 revealRangeInCenter（清零 SCI_GOTOPOS，不触碰选区）。
    m_editor->revealRangeInCenter(newSelection, ScrollType::Smooth);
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
    // 对位 :250 revealRange：走契约 revealRangeInCenter（清零 SCI_SCROLLCARET，不触碰选区）。
    m_editor->revealRangeInCenter(newSelection, ScrollType::Smooth);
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
    const core::Range open = bracketRange(source, brackets->openPos);
    const core::Range close = bracketRange(source, brackets->closePos);
    // 对位基准 :266-272 pushUndoStop + executeEdits(删两括号) + pushUndoStop。
    // 基准两编辑同批归一（TextModel 按降序应用）；本仓 executeEdits 逐项落地，按 close 在前
    // 降序排列避免先删 open 后 close 列偏移（等价结果：删两括号）。
    m_editor->pushUndoStop(); // 对位 :267 pushUndoStop
    m_editor->executeEdits(QStringLiteral("removeBrackets"),
                           {core::EditOperation::delete_(close), core::EditOperation::delete_(open)});
    m_editor->pushUndoStop(); // 对位 :271 pushUndoStop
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &args) override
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new BracketMatchingController(editor, editor->getDomNode());
            },
            EditorContributionInstantiation::AfterFirstRender);
    }
};

const BracketMatchingRegistrar s_bracketMatchingRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

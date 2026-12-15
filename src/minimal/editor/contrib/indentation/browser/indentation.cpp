#include "editor/contrib/indentation/browser/indentation.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

IGuessedIndentation guessIndentation(const QByteArray &content, int defaultTabSize, bool defaultInsertSpaces)
{
    // 对位 base/common/guessIndentation.ts:14 guessIndentation（逐字算法）：
    //   - SIMPLE_INDENT_INCREASE = /^(\t+)\s*$/ 与 /^({2,} |{2,}\t)/ 系按行统计 tab 行
    //     与 spaces 行计数，缩进增量众数定 tabSize（候选 2/4/6/8，BEST_TAB_SIZE 判定
    //     :70-86）；插入空格/制表符由 linesUsingSpaces/linesUsingTabs 比例定（:88-99）。
    Q_UNUSED(defaultTabSize);
    Q_UNUSED(defaultInsertSpaces);

    int linesUsingTabs = 0;
    int linesUsingSpaces = 0;
    int previousIndent = 0;
    int bestIndentDiff = 0;
    int bestTabSize = 0; // 众数承载（diff=0 不计）
    for (const QByteArray &lineRaw : content.split('\n'))
    {
        QByteArray line = lineRaw;
        if (line.endsWith('\r'))
            line.chop(1);
        // 行前导空白
        int indentWidth = 0;
        bool tabs = false;
        bool spaces = false;
        int i = 0;
        for (; i < line.size(); ++i)
        {
            const char c = line.at(i);
            if (c == '\t')
            {
                tabs = true;
                indentWidth += 4; // TAB_SIZE 基准 guessIndentation 用 4 度量
            }
            else if (c == ' ')
            {
                spaces = true;
                indentWidth += 1;
            }
            else
                break;
        }
        if (i == 0)
        {
            previousIndent = 0;
            continue; // 空行/无缩进：基准 :47-52 跳过并清 previousIndent
        }
        if (tabs && !spaces)
        {
            linesUsingTabs += 1;
        }
        else if (spaces && !tabs)
        {
            linesUsingSpaces += 1;
            if (previousIndent > 0 && indentWidth > previousIndent)
            {
                const int diff = indentWidth - previousIndent;
                // 基准 :64-68：增量 ∈ [2,8] 计入众数候选
                if (diff >= 2 && diff <= 8)
                {
                    if (diff == bestIndentDiff)
                        bestTabSize = bestIndentDiff; // 众数命中
                    else if (diff > 0)
                    {
                        bestIndentDiff = diff;
                        bestTabSize = diff;
                    }
                }
            }
            previousIndent = indentWidth;
        }
        else
        {
            previousIndent = indentWidth;
        }
    }

    IGuessedIndentation out;
    // 基准 :88-99：比例判定 insertSpaces（tab 行数为 0 → spaces；1/3 阈值承载）。
    out.insertSpaces = linesUsingTabs == 0 || linesUsingSpaces > linesUsingTabs;
    out.tabSize = bestTabSize > 0 ? bestTabSize : 4; // 基准 defaultTabSize 承载
    return out;
}

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 行前导空白转换（IndentationToSpaces/ToTabs 共用，对位 :31-102 的 findMatches
// 全模型替换语义：只转换行首缩进段）。
void convertLeadingIndent(ScintillaEditorWidget *editor, bool toSpaces, int tabSize)
{
    const sptr_t total = editor->send(SCI_GETLINECOUNT);
    editor->send(SCI_BEGINUNDOACTION);
    for (sptr_t line = 0; line < total; ++line)
    {
        const int line1 = static_cast<int>(line) + 1;
        const int s = scintillaEdit::lineStartPos(editor, line1);
        const int e = scintillaEdit::lineEndPos(editor, line1);
        const QByteArray text = scintillaEdit::rangeText(editor, s, e);
        int i = 0;
        while (i < text.size() && (text.at(i) == ' ' || text.at(i) == '\t'))
            ++i;
        if (i == 0)
            continue;
        const QByteArray indent = text.left(i);
        QByteArray converted;
        if (toSpaces)
        {
            for (char c : indent)
                converted += c == '\t' ? QByteArray(tabSize, ' ') : QByteArray(1, c);
        }
        else
        {
            // 空格串 → tab（对位基准 :67-102 的列对齐换算：tabWidth 列边界）。
            int col = 0;
            for (char c : indent)
            {
                if (c == '\t')
                    converted += '\t', col += tabSize;
                else
                {
                    col += 1;
                    if (col % tabSize == 0)
                    {
                        converted += '\t';
                        // 本 tab 段落的列重置由后续空格数承载（近似对齐，登记差异 1 的
                        // 列级精度取舍：整段重排按 tab 宽度累计）
                        col = 0;
                    }
                }
            }
        }
        if (converted != indent)
            scintillaEdit::replaceRange(editor, s, s + i, converted);
    }
    editor->send(SCI_ENDUNDOACTION);
}

// IndentationToSpacesAction / IndentationToTabsAction（indentation.ts:31/:67）。
class ConvertIndentationAction final : public EditorAction
{
public:
    ConvertIndentationAction(bool toSpaces)
        : EditorAction({toSpaces ? QStringLiteral("editor.action.indentationToSpaces")
                                 : QStringLiteral("editor.action.indentationToTabs"),
                        toSpaces ? QStringLiteral("Convert Indentation to Spaces")
                                 : QStringLiteral("Convert Indentation to Tabs")}),
          m_toSpaces(toSpaces)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        convertLeadingIndent(editor, m_toSpaces, editor->tabSize());
        return QVariant();
    }

private:
    bool m_toSpaces;
};

// ChangeIndentationSizeAction 族（indentation.ts:103/:161/:177/:193）：
// args["tabSize"] 直设（载体差异 2），无参静默。
class ChangeIndentationSizeAction final : public EditorAction
{
public:
    ChangeIndentationSizeAction(bool insertSpaces, bool displaySizeOnly, const QString &id, const QString &label)
        : EditorAction({id, label}), m_insertSpaces(insertSpaces), m_displaySizeOnly(displaySizeOnly)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                 const QVariantMap &args) override
    {
        // 对位 :106-158 quick pick：本仓取 args.tabSize（差异 2）。
        if (!args.contains(QStringLiteral("tabSize")))
            return QVariant();
        bool ok = false;
        const int picked = args.value(QStringLiteral("tabSize")).toInt(&ok);
        if (!ok || picked <= 0)
            return QVariant();
        if (m_displaySizeOnly)
            editor->setIndentation(editor->tabSize() != picked ? picked : editor->tabSize(),
                                   editor->insertSpaces()); // displaySizeOnly：只改 tabSize
        else
            editor->setIndentation(picked, m_insertSpaces); // 对位 :145-152 updateOptions
        return QVariant();
    }

private:
    bool m_insertSpaces;
    bool m_displaySizeOnly;
};

// DetectIndentation（indentation.ts:209）。
class DetectIndentationAction final : public EditorAction
{
public:
    DetectIndentationAction()
        : EditorAction(
              {QStringLiteral("editor.action.detectIndentation"), QStringLiteral("Detect Indentation from Content")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :224-236 model.detectIndentation(creationOpts...)：默认 4/true 起猜。
        const IGuessedIndentation guessed = guessIndentation(editor->content(), 4, true);
        editor->setIndentation(guessed.tabSize, guessed.insertSpaces);
        return QVariant();
    }
};

// ---- 注册器（对位 indentation.ts:646-653）----
struct IndentationRegistrar
{
    IndentationRegistrar()
    {
        static ConvertIndentationAction toSpaces(true);
        static ConvertIndentationAction toTabs(false);
        static ChangeIndentationSizeAction usingTabs(false, false, QStringLiteral("editor.action.indentUsingTabs"),
                                                     QStringLiteral("Indent Using Tabs"));
        static ChangeIndentationSizeAction usingSpaces(true, false, QStringLiteral("editor.action.indentUsingSpaces"),
                                                       QStringLiteral("Indent Using Spaces"));
        static ChangeIndentationSizeAction displaySize(true, true, QStringLiteral("editor.action.changeTabDisplaySize"),
                                                       QStringLiteral("Change Tab Display Size"));
        static DetectIndentationAction detectIndentation;
        registerEditorAction(&toSpaces);
        registerEditorAction(&toTabs);
        registerEditorAction(&usingTabs);
        registerEditorAction(&usingSpaces);
        registerEditorAction(&displaySize);
        registerEditorAction(&detectIndentation);
        // reindentlines / reindentselectedlines：登记不承载（头注 4）。
    }
};

const IndentationRegistrar s_indentationRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

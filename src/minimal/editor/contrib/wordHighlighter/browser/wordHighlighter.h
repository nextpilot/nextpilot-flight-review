#pragma once

// wordHighlighter.h —— 对位 VSCode 1.148.0
// `src/vs/editor/contrib/wordHighlighter/browser/wordHighlighter.ts`（879 行）+
// `textualHighlightProvider.ts`（89 行）+ `highlightDecorations.ts`（113 行）。
//
// 基准出处：ctxHasWordHighlights（wordHighlighter.ts:44，'hasWordHighlights' 上下文键）、
// IWordHighlighterQuery（:115）、WordHighlighter（:234，runDelayer 50ms :265、
// hasDecorations :395、restore :399、trigger :408、stop :413、moveNext :428、
// moveBack :447、_getWord :600、_run :675、_beginRenderDecorations :799、
// renderDecorations :815、dispose :861）、WordHighlighterContribution（:867，
// ID 'editor.contrib.wordHighlighter' :869、get :871、saveViewState :911、
// moveNext :918、moveBack :922、restoreViewState :926、stopHighlighting :932）、
// NextWordHighlightAction（:969 'editor.action.wordHighlight.next' F7）、
// PrevWordHighlightAction（:984 'editor.action.wordHighlight.prev' Shift+F7）、
// TriggerWordHighlightAction（:999 'editor.action.wordHighlight.trigger'）、
// 注册（:1023-1026 Eager + 三 EditorAction + registerEditorFeature）。
//
// 词匹配语义来自 textualHighlightProvider.ts:32：
// `model.findMatches(word.word, /*subWord*/ true, /*caseSensitive*/ false,
//  /*wordSeparators*/ true, USUAL_WORD_SEPARATORS, false)`——全词、大小写不敏感。
//
// 载体差异（登记）：
//   1. 装饰（MODEL_DECORATION_OPTIONS 'word-highlight-text'，highlightDecorations.ts:76
//      className wordHighlightText + overviewRuler + minimap）→ Scintilla indicator 槽位
//      11 承载（本仓 indicator 分配：8 = 定义悬停、9 = 链接悬停、10 = 括号匹配、
//      11 = 出现处高亮）；无 overview ruler / minimap 装饰面（登记，与 bracketMatching 差异 1 同源）。
//   2. 颜色（registerColor('editor.wordHighlightTextBackground',
//      { dark: '#575757B8', light: '#57575740' })，highlightDecorations.ts:16）→ 常量
//      0x575757 + SCI_INDICSETALPHA 0x50 承载；主题只读通道接入随主题单元（登记 gap，
//      与 bracketMatching 差异 8 同源）。
//   3. 词边界按字节判定 wordchars（字母数字下划线）+ SCFIND_WHOLEWORD。基准走
//      model.getWordAtPosition(wordHelper) + findMatches(USUAL_WORD_SEPARATORS)；词字符集
//      与基准边界等价。基准「光标落在分隔符串上时高亮该分隔符串」的分支（_getWord :600
//      的第二段）不承载（差异已登记）。
//   4. DocumentHighlightProvider / MultiDocumentHighlightProvider 注册面
//      （service + registry）→ 无 provider 面：本仓无语言扩展宿主，直接以基准的文本
//      provider 语义承载（即 textualHighlightProvider 的 findMatches 口径），
//      语义高亮档（kind = Read/Write）不承载。
//   5. 多文件/多模型高亮（occurrencesHighlight = 'multiFile'，getOtherModelsToHighlight
//      :615）→ 不承载：跨编辑器列表服务（ICodeEditorService.listCodeEditors）本仓无
//      对应部分，setOccurrencesHighlight(MultiFile) 按 SingleFile 处理并登记。
//   6. EditorOption.occurrencesHighlight（'off'|'singleFile'|'multiFile'，默认
//      'singleFile'）→ QString 常量承载（'off'/'singleFile'/'multiFile' 字符串联合，
//      不新造枚举名）+ setOccurrencesHighlight 承载，配置服务装配随配置单元
//      （登记 gap，与 bracketMatching 差异 3 同源）。
//   7. 上下文键 hasWordHighlights（:44/:260）→ 无 contextkey 面承载；动作的
//      precondition 判定改为控制器内 hasDecorations() 早退（登记）。
//   8. aria alert（:440/:459 导航读屏播报）→ 不承载（本仓无读屏播报面，登记）。
//   9. RunOnceScheduler / setTimeout 渲染延迟（:799-813）→ QTimer 单发承载（差异 5 同源）。
//  10. isTooLargeForTokenization / accessibleView scheme 前置（:888）→ 文档长度上限
//      常量前置承载（大量文本不高亮，登记）。
//  11. onDidChangeModelContent（:271）→ Scintilla SCN_MODIFIED 承载：该通知也会因
//      indicator/样式等非内容改动发出，故按 InsertText/DeleteText 位过滤，避免自身
//      写 indicator 触发"停高亮"把结果清掉（载体行为差异，登记）。

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>
#include <QTimer>

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"

namespace nextpilot::plotscope::editor {

// 对位 WordHighlighter（wordHighlighter.ts:234）：光标处词的出现处高亮与 F7 导航。
class WordHighlighter final : public QObject
{
public:
    explicit WordHighlighter(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    bool hasDecorations() const { return !m_highlights.isEmpty(); } // 对位 :395
    void restore(int delayMs);                                      // 对位 :399 restore(delay)
    void trigger() { run(); }                                       // 对位 :408
    void stop();                                                    // 对位 :413
    void moveNext();                                                // 对位 :428
    void moveBack();                                                // 对位 :447
    void dispose();                                                 // 对位 :861

    // 差异 6：配置面（EditorOption.occurrencesHighlight）。基准取值是字符串联合
    // 'off' | 'singleFile' | 'multiFile'（editorOptions.ts），本仓同形承载，不新造枚举名。
    void setOccurrencesHighlight(const QString &mode);
    QString occurrencesHighlight() const { return m_occurrencesHighlight; }

    // 对位 _run（:675）：public 作为测试/宿主观察入口（bracketMatching.updateBrackets 同例）。
    void run();

    // 测试/宿主观察面（对位 decorations.getRanges()）。
    const QList<core::Range> &lastHighlights() const { return m_highlights; }
    QString lastWord() const { return m_word; }

private:
    void scheduleRun();       // 对位 runDelayer.trigger（差异 9）
    void renderDecorations(); // 对位 :815
    void clearDecorations();  // 对位 _stopSingular / _removeAllDecorations

    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    QString m_occurrencesHighlight = QStringLiteral("singleFile"); // 对位默认 'singleFile'
    QTimer m_runTimer;                                             // 对位 runDelayer(50)（:265）
    QList<core::Range> m_highlights;                               // 对位 decorations.getRanges()
    QString m_word;                                                // 对位 _getWord() 结果
    QList<QPair<int, int>> m_decoratedRanges;                      // indicator 已填充区间（字节偏移半开区间）
};

// 对位 WordHighlighterContribution（:867，IEditorContribution Eager 档）。
class WordHighlighterContribution final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.wordHighlighter";                      // 对位 :869
    static WordHighlighterContribution *get(scintillaeditor::ScintillaEditorWidget *editor); // 对位 :871

    explicit WordHighlighterContribution(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    void dispose() override;

    WordHighlighter *wordHighlighter() { return &m_highlighter; } // 对位 :907

    bool saveViewState() const;        // 对位 :911
    void restoreViewState(bool state); // 对位 :926
    void moveNext();                   // 对位 :918
    void moveBack();                   // 对位 :922
    void stopHighlighting();           // 对位 :932

private:
    WordHighlighter m_highlighter;
};

} // namespace nextpilot::plotscope::editor

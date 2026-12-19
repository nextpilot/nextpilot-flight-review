#pragma once

// bracketMatching.h —— 对位 VSCode
// `editor/contrib/bracketMatching/browser/bracketMatching.ts`（1.148.0，429 行）。
//
// 基准出处：JumpToBracketAction（:14 'editor.action.jumpToBracket' Ctrl+Shift+\）、
// SelectToBracketAction（:38 'editor.action.selectToBracket'，args.selectBrackets 默认 true）、
// RemoveBracketsAction（:66 'editor.action.removeBrackets' Ctrl+Alt+Backspace）、
// Brackets = [Range, Range]（:92）、BracketsData（:94）、BracketMatchingController
// （:106，ID 'editor.contrib.bracketMatchingController' :108）、装饰 options（:317/:328）、
// _updateBrackets（:386）、_recomputeBrackets（:295）、jumpToBracket（:162）、
// selectToBracket（:201）、removeBrackets（:254），注册 :415-417（贡献
// AfterFirstRender + 三 EditorAction）；MenubarGoMenu 菜单项 :419-427；
// theming participant（bracket-match-inline 色 !important 覆盖彩色化）:421-432。
//
// model.bracketPairs 三查询（matchBracket / findEnclosingBrackets / findNextBracket）
// 的纯计算承载在 common/model/bracketPairsTextModelPart/bracketPairsImpl.h
// （基准 BracketPairsImpl.ts 同名方法）。
//
// 载体差异（登记）：
//   1. 装饰（ModelDecorationOptions bracket-match className + overviewRuler 两档）
//      → Scintilla indicator 槽位 10 承载（本仓 indicator 分配：8 = 定义悬停、
//      9 = 链接悬停、10 = 括号匹配）；'near' 与 'always'（enclosing）两档 options
//      以 BracketsData.enclosing 布尔承载（本仓无 overview ruler 面，登记）。
//   2. matchBracket(position, 20ms) 截断 → 全量栈扫描承载（bracketPairsImpl.h 头注）。
//   3. EditorOption.matchBrackets（'never'|'near'|'always'）→ MatchBrackets 枚举 +
//      setMatchBrackets 承载，默认 'near'（对位 EditorOption.matchBrackets 默认
//      'near'，editorOptions.ts）；配置服务装配随配置单元（登记 gap）。
//   4. 多光标 selections map → 单区间 Selection 承载（cursorUndo 头注 1 同源）；
//      selections > 100 停用上限随单区间承载不可达，常量保留对位。
//   5. RunOnceScheduler(50ms) 防抖 → QTimer 单发承载；onDidChangeModelContent →
//      ScintillaEditBase::modified、onDidChangeModelLanguageConfiguration 与
//      onDidChangeConfiguration(matchBrackets) → 不承载（差异 3 同源）。
//   6. _lastVersionId 缓存命中 → 直接重算承载（性能优化面，语义无差）。
//   7. 呈现面让位：widget onUpdateUi 既有自造 SCI_BRACEHIGHLIGHT 段随本贡献落地
//      移除（基准中该职责全在 BracketMatchingController；登记于 dir-baseline）。
//   8. theming participant（editorBracketMatchForeground 覆盖彩色化色）→ indicator
//      前景常量 0xA0A0A0（对位 registerColor 默认值）承载，主题只读通道接入随主题
//      单元（MenuIcons 先例同源，登记 gap）。
//   9. MenubarGoMenu 菜单注册 → workbench 层不承载（E1-C1 头注同源）；kbOpts 键位
//      只登记数据面，呈现走 SARibbon workbench 聚合。

#include "base/common/lifecycle.h"
#include <QList>
#include <QObject>
#include <QTimer>

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsImpl.h"

namespace nextpilot::plotscope::editor {

// 对位 EditorOption.matchBrackets 取值域（editorOptions.ts 'never'|'near'|'always'）。
// 语言差异可豁免：基准是内联字符串字面量联合（无具名类型），C++ 以 enum class 承载；
// Never/Near/Always 三值与基准逐一对位、默认 near，只换实现形式，功能与结果一致。
enum class MatchBrackets
{
    Never,
    Near,
    Always,
};

// 对位 bracketMatching.ts:101 `type Brackets = [Range, Range]`：括号对两端的 Range 元组。
// C++ 承载为 QPair<core::Range, core::Range>（open/close 顺序同基准）。
using Brackets = QPair<core::Range, core::Range>;

// 对位 BracketsData（bracketMatching.ts:103）：光标位置 + 匹配结果两端 + options
// 分档标志。
struct BracketsData
{
    core::Position position;  // 光标位置（1 基行列）
    bool hasBrackets = false; // brackets 非空（基准 Brackets | null）
    core::Range open;         // brackets[0]
    core::Range close;        // brackets[1]
    bool enclosing = false;   // 载体差异 1：_DECORATION_OPTIONS_WITHOUT_OVERVIEW_RULER 分档
};

// 对位 BracketMatchingController（bracketMatching.ts:106，IEditorContribution
// AfterFirstRender）。
class BracketMatchingController final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.bracketMatchingController"; // 对位 :108
    static BracketMatchingController *get(editor::ICodeEditor *editor);           // 对位 :110

    explicit BracketMatchingController(editor::ICodeEditor *editor, QObject *parent = nullptr);

    void dispose() override;

    void setMatchBrackets(MatchBrackets mode) { m_matchBrackets = mode; } // 差异 3：配置面
    MatchBrackets matchBrackets() const { return m_matchBrackets; }

    void updateBrackets(); // 对位 :386 _updateBrackets（public：测试/宿主观察入口）

    void jumpToBracket();                      // 对位 :162
    void selectToBracket(bool selectBrackets); // 对位 :201
    void removeBrackets();                     // 对位 :254（editSource 串不承载，头注 9 同源）

    // 测试/宿主观察面（对位 _lastBracketsData）。
    const QList<BracketsData> &lastBracketsData() const { return m_lastBracketsData; }

private:
    void recomputeBrackets(); // 对位 :295 _recomputeBrackets
    void scheduleUpdate();    // 差异 5：RunOnceScheduler(50ms) → QTimer 单发
    void setDecorations();    // 装饰承载（差异 1：indicator 槽 10）

    editor::ICodeEditor *m_editor = nullptr;
    base::DisposableStore m_disposables;    // 订阅契约事件的生命周期
    QList<BracketsData> m_lastBracketsData; // 对位 :121
    MatchBrackets m_matchBrackets = MatchBrackets::Near;
    QTimer m_updateTimer;        // 对位 :125 _updateBracketsSoon
    QStringList m_decorationIds; // 对位 IEditorDecorationsCollection 持有的装饰 id（契约投放）
};

} // namespace nextpilot::plotscope::editor

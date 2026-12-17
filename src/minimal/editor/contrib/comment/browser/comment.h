#pragma once

// comment.h —— 对位 VSCode `editor/contrib/comment/browser/comment.ts`
// （1.148.0，181 行）+ blockCommentCommand.ts / lineCommentCommand.ts 的命令面。
//
// 基准出处：CommentLineAction(:20) ToggleCommentLineAction(:81 'editor.action.commentLine')
// AddLineCommentAction(:103 'editor.action.addCommentLine')
// RemoveLineCommentAction(:119 'editor.action.removeCommentLine')
// BlockCommentAction(:135 'editor.action.blockComment')，注册 :178-181。
// LineCommentCommand(:46) / BlockCommentCommand(:20) 算法对位在各动作内承载。
//
// 载体差异（登记）：
//   1. 注释 token 来自基准 ILanguageConfigurationService.getLanguageConfiguration
//      (languageId).comments；本仓语言层无 languageConfiguration 承载，以
//      languageCommentTokens(languageId) 表承载（C 系/Rust/Lua/Python/Ruby 等
//      常用 lexer 的行/块注释符），未登记语言不承载（动作静默，基准 :27 无模型
//      同款静默语义）。
//   2. 基准多选区 selections 数组与 ignoreFirstLine 去重（:33-53）→ 单区间承载。
//   3. insertSpace=true / ignoreEmptyLines 默认值按基准 EditorOption.comments 默认
//      （commentsOptions 默认）逐字承载。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 对位基准 LanguageConfiguration.comments（languageConfiguration.ts）：
// 行注释符列表 + 块注释 open/close（未登记语言返回空 → 动作静默）。
struct CommentTokens
{
    QStringList lineCommentTokens; // 基准 comments.lineCommentToken: string | string[]
    QString blockCommentStart;     // 基准 comments.blockComment[0]
    QString blockCommentEnd;       // 基准 comments.blockComment[1]
};

CommentTokens languageCommentTokens(const QString &languageId);

// 行注释算法执行入口（对位 CommentLineAction.run，comment.ts:20）：按 type 对选区行增/删/切注释。
// type 取 0=Toggle / 1=Add / 2=Remove（对位 lineCommentCommand.ts:19 的 Type 枚举值）。
QVariant runLineComment(scintillaeditor::ScintillaEditorWidget *editor, int type);

// 对位 ToggleCommentLineAction（comment.ts:81，'editor.action.commentLine'）。
class ToggleCommentLineAction : public EditorAction
{
public:
    ToggleCommentLineAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 AddLineCommentAction（comment.ts:103，'editor.action.addCommentLine'）。
class AddLineCommentAction : public EditorAction
{
public:
    AddLineCommentAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 RemoveLineCommentAction（comment.ts:119，'editor.action.removeCommentLine'）。
class RemoveLineCommentAction : public EditorAction
{
public:
    RemoveLineCommentAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

} // namespace nextpilot::plotscope::editor

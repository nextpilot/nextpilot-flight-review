#pragma once

// types.h —— 对位 VSCode `editor/contrib/codeAction/common/types.ts`
//（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：CodeActionKind（types.ts:13）、CodeActionAutoApply（:30）、
// CodeActionTriggerSource（:36）、CodeActionFilter（:51）、mayIncludeActionsOfKind（:58）、
// filtersAction（:78）、excludesAction（:110）、CodeActionTrigger（:121）、
// CodeActionCommandArgs（:132）、CodeActionItem（:171）、CodeActionSet（:195）。
//
// 承载差异（如实标注）：
//   1. 基准 CodeActionKind 是模块级单例对象（`export const CodeActionKind = new class`）；
//      C++ 以不可实例化类 + 静态工厂函数承载，返回 base::HierarchicalKind（基准同类）。
//   2. 基准 CodeActionSet extends ActionSet<CodeActionItem>（actionWidget.ts:8：validActions/
//      allActions/hasAutoFix/hasAIFix/allAIFixes）；ActionSet 载体文件未建，其数据面直接
//      平铺进 CodeActionSet 并补 documentation（CodeActionSet 自有成员）。判据的计算实现在
//      codeAction.h 的 ManagedCodeActionSet（对位 managedCodeActionSet.ts）。
//   3. CodeActionCommandArgs::fromUser 的 arg（any）以 QVariantMap 承载。

#include <QList>
#include <QString>
#include <QVariantMap>

#include <optional>

#include "base/common/cancellation.h"
#include "base/common/hierarchicalKind.h"
#include "editor/common/core/position.h"
#include "editor/common/languages.h"

namespace nextpilot::plotscope::editor {

using base::HierarchicalKind;

// types.ts:13 `export const CodeActionKind = new class`（单例对象，不可实例化）。
class CodeActionKind
{
public:
    CodeActionKind() = delete;

    // types.ts:14 `public readonly QuickFix = new HierarchicalKind('quickfix')`
    static HierarchicalKind QuickFix() { return HierarchicalKind(QStringLiteral("quickfix")); }
    // types.ts:16 `public readonly Refactor = new HierarchicalKind('refactor')`
    static HierarchicalKind Refactor() { return HierarchicalKind(QStringLiteral("refactor")); }
    // types.ts:17 `public readonly RefactorExtract = this.Refactor.append('extract')`
    static HierarchicalKind RefactorExtract() { return CodeActionKind::Refactor().append({QStringLiteral("extract")}); }
    // types.ts:18 `public readonly RefactorInline = this.Refactor.append('inline')`
    static HierarchicalKind RefactorInline() { return CodeActionKind::Refactor().append({QStringLiteral("inline")}); }
    // types.ts:19 `public readonly RefactorMove = this.Refactor.append('move')`
    static HierarchicalKind RefactorMove() { return CodeActionKind::Refactor().append({QStringLiteral("move")}); }
    // types.ts:20 `public readonly RefactorRewrite = this.Refactor.append('rewrite')`
    static HierarchicalKind RefactorRewrite() { return CodeActionKind::Refactor().append({QStringLiteral("rewrite")}); }
    // types.ts:22 `public readonly Notebook = new HierarchicalKind('notebook')`
    static HierarchicalKind Notebook() { return HierarchicalKind(QStringLiteral("notebook")); }
    // types.ts:24 `public readonly Source = new HierarchicalKind('source')`
    static HierarchicalKind Source() { return HierarchicalKind(QStringLiteral("source")); }
    // types.ts:25 `public readonly SourceOrganizeImports = this.Source.append('organizeImports')`
    static HierarchicalKind SourceOrganizeImports()
    {
        return CodeActionKind::Source().append({QStringLiteral("organizeImports")});
    }
    // types.ts:26 `public readonly SourceFixAll = this.Source.append('fixAll')`
    static HierarchicalKind SourceFixAll() { return CodeActionKind::Source().append({QStringLiteral("fixAll")}); }
    // types.ts:27 `public readonly SurroundWith = this.Refactor.append('surround')`
    static HierarchicalKind SurroundWith() { return CodeActionKind::Refactor().append({QStringLiteral("surround")}); }
};

// types.ts:30 `export const enum CodeActionAutoApply`（基准字符串枚举：
// 'ifSingle'/'first'/'never'；C++ 枚举值序与基准声明序一致）。
enum class CodeActionAutoApply
{
    IfSingle,
    First,
    Never,
};

// types.ts:36 `export enum CodeActionTriggerSource`（基准字符串枚举，C++ 承载为
// enum class，值序与基准声明序一致）。
enum class CodeActionTriggerSource
{
    Refactor,
    RefactorPreview,
    Lightbulb,
    Default,
    SourceAction,
    QuickFix,
    FixAll,
    OrganizeImports,
    AutoFix,
    QuickFixHover,
    OnSave,
    ProblemsView,
};

// types.ts:51 `export interface CodeActionFilter`。
struct CodeActionFilter
{
    std::optional<HierarchicalKind> include;  // 对位 include?: HierarchicalKind
    QList<HierarchicalKind> excludes;         // 对位 excludes?: readonly HierarchicalKind[]
    bool includeSourceActions = false;        // 对位 includeSourceActions?: boolean
    bool onlyIncludePreferredActions = false; // 对位 onlyIncludePreferredActions?: boolean
};

// types.ts:58 `export function mayIncludeActionsOfKind(filter, providedKind)`。
bool mayIncludeActionsOfKind(const CodeActionFilter &filter, const HierarchicalKind &providedKind);

// types.ts:78 `export function filtersAction(filter, action: languages.CodeAction)`。
bool filtersAction(const CodeActionFilter &filter, const CodeAction &action);

// types.ts:121 `export interface CodeActionTrigger`。
struct CodeActionTrigger
{
    CodeActionTriggerType type; // 对位 type: languages.CodeActionTriggerType
    CodeActionTriggerSource triggerAction = CodeActionTriggerSource::Default; // 对位 triggerAction
    std::optional<CodeActionFilter> filter;                                   // 对位 filter?: CodeActionFilter
    std::optional<CodeActionAutoApply> autoApply;                             // 对位 autoApply?: CodeActionAutoApply
    // 对位 context?: { notAvailableMessage: string; position: Position }。
    struct Context
    {
        QString notAvailableMessage;
        core::Position position;
    };
    std::optional<Context> context;
};

// types.ts:132 `export class CodeActionCommandArgs`（'editor.action.codeAction' 命令
// 参数解析面）。基准 ctor 私有、经 fromUser 构造；C++ 同构。
class CodeActionCommandArgs
{
public:
    // types.ts:133 `public static fromUser(arg, defaults: { kind; apply })`：
    // defaults 以两参承载（kind/apply）。
    static CodeActionCommandArgs fromUser(const QVariantMap &arg, const HierarchicalKind &defaultKind,
                                          CodeActionAutoApply defaultApply);

    const HierarchicalKind &kind() const { return m_kind; }
    CodeActionAutoApply apply() const { return m_apply; }
    bool preferred() const { return m_preferred; }

private:
    CodeActionCommandArgs(HierarchicalKind kind, CodeActionAutoApply apply, bool preferred);
    // types.ts:152 getApplyFromUser（'first'/'never'/'ifsingle'，其余回落默认）。
    static CodeActionAutoApply getApplyFromUser(const QVariantMap &arg, CodeActionAutoApply defaultAutoApply);
    // types.ts:161 getKindFromUser（kind 为字符串则构造，否则回落默认）。
    static HierarchicalKind getKindFromUser(const QVariantMap &arg, const HierarchicalKind &defaultKind);
    // types.ts:166 getPreferredUser（preferred 为布尔才取，否则 false）。
    static bool getPreferredUser(const QVariantMap &arg);

    HierarchicalKind m_kind;
    CodeActionAutoApply m_apply;
    bool m_preferred;
};

// types.ts:171 `export class CodeActionItem`。
struct CodeActionItem
{
    CodeAction action;                      // 对位 action: languages.CodeAction
    CodeActionProvider *provider = nullptr; // 对位 provider: languages.CodeActionProvider | undefined
    bool highlightRange = false;            // 对位 highlightRange?: boolean

    // types.ts:178 `async resolve(token)`：edit 缺失且 provider 支持时补全
    //（resolveCodeAction 结果写回 action.edit）。C++ 同步承载，无外部错误上报面。
    CodeActionItem &resolve(const foundation::CancellationToken &token);
};

// types.ts:195 `export interface CodeActionSet extends ActionSet<CodeActionItem>`
//（ActionSet 数据面平铺，见文件头承载差异 2）。
struct CodeActionSet
{
    QList<CodeActionItem> validActions;        // 对位 validActions: readonly CodeActionItem[]
    QList<CodeActionItem> allActions;          // 对位 allActions: readonly CodeActionItem[]
    QList<languagests::Command> documentation; // 对位 documentation: readonly languages.Command[]
    bool hasAutoFix = false;                   // 对位 ActionSet.hasAutoFix（计算实现在 ManagedCodeActionSet）
    bool hasAIFix = false;                     // 对位 ActionSet.hasAIFix
    bool allAIFixes = false;                   // 对位 ActionSet.allAIFixes
};

} // namespace nextpilot::plotscope::editor

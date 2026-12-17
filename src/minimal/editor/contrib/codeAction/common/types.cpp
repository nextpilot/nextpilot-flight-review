#include "editor/contrib/codeAction/common/types.h"

namespace nextpilot::plotscope::editor {

namespace {

// types.ts:110 `function excludesAction(providedKind, exclude, include)`：
// exclude 覆盖 providedKind 才算命中；include 更具体（也被 exclude 覆盖）时不过滤。
bool excludesAction(const HierarchicalKind &providedKind, const HierarchicalKind &exclude,
                    const std::optional<HierarchicalKind> &include)
{
    if (!exclude.contains(providedKind))
        return false;
    if (include && exclude.contains(*include))
        return false;
    return true;
}

} // namespace

// types.ts:58-75 mayIncludeActionsOfKind：include 有交集、excludes 无命中、
// source 类动作必须显式请求（includeSourceActions）。
bool mayIncludeActionsOfKind(const CodeActionFilter &filter, const HierarchicalKind &providedKind)
{
    if (filter.include && !filter.include->intersects(providedKind))
        return false;
    for (const HierarchicalKind &exclude : filter.excludes)
    {
        if (excludesAction(providedKind, exclude, filter.include))
            return false;
    }
    if (!filter.includeSourceActions && CodeActionKind::Source().contains(providedKind))
        return false;
    return true;
}

// types.ts:78-107 filtersAction：include 包含 + excludes 不含 + source 类显式请求 +
// onlyIncludePreferredActions 只留 preferred。
bool filtersAction(const CodeActionFilter &filter, const CodeAction &action)
{
    // 基准 action.kind 为可选字符串；C++ 空 = 未设置（对位 actionKind undefined）。
    const bool hasKind = !action.kind.isEmpty();
    const HierarchicalKind actionKind(hasKind ? action.kind : QString());

    if (filter.include)
    {
        if (!hasKind || !filter.include->contains(actionKind))
            return false;
    }
    if (hasKind)
    {
        for (const HierarchicalKind &exclude : filter.excludes)
        {
            if (excludesAction(actionKind, exclude, filter.include))
                return false;
        }
    }
    if (!filter.includeSourceActions && hasKind && CodeActionKind::Source().contains(actionKind))
        return false;
    if (filter.onlyIncludePreferredActions && !action.isPreferred)
        return false;
    return true;
}

// types.ts:133-149 fromUser：非对象 arg 回落 defaults；对象则逐字段解析。
CodeActionCommandArgs CodeActionCommandArgs::fromUser(const QVariantMap &arg, const HierarchicalKind &defaultKind,
                                                      CodeActionAutoApply defaultApply)
{
    // QVariantMap 天然是对象面，无基准 `!arg || typeof arg !== 'object'` 分支。
    return CodeActionCommandArgs(getKindFromUser(arg, defaultKind), getApplyFromUser(arg, defaultApply),
                                 getPreferredUser(arg));
}

CodeActionCommandArgs::CodeActionCommandArgs(HierarchicalKind kind, CodeActionAutoApply apply, bool preferred)
    : m_kind(std::move(kind)), m_apply(apply), m_preferred(preferred)
{
}

// types.ts:152-159 getApplyFromUser：字符串 apply 小写匹配，其余回落默认。
CodeActionAutoApply CodeActionCommandArgs::getApplyFromUser(const QVariantMap &arg,
                                                            CodeActionAutoApply defaultAutoApply)
{
    const QString apply = arg.value(QStringLiteral("apply")).toString().toLower();
    if (apply == QStringLiteral("first"))
        return CodeActionAutoApply::First;
    if (apply == QStringLiteral("never"))
        return CodeActionAutoApply::Never;
    if (apply == QStringLiteral("ifsingle"))
        return CodeActionAutoApply::IfSingle;
    return defaultAutoApply;
}

// types.ts:161-164 getKindFromUser：字符串 kind 才构造，否则回落默认。
HierarchicalKind CodeActionCommandArgs::getKindFromUser(const QVariantMap &arg, const HierarchicalKind &defaultKind)
{
    const QVariant kind = arg.value(QStringLiteral("kind"));
    return kind.typeId() == QMetaType::QString ? HierarchicalKind(kind.toString()) : defaultKind;
}

// types.ts:166-169 getPreferredUser：布尔 preferred 才取，否则 false。
bool CodeActionCommandArgs::getPreferredUser(const QVariantMap &arg)
{
    const QVariant preferred = arg.value(QStringLiteral("preferred"));
    return preferred.typeId() == QMetaType::Bool ? preferred.toBool() : false;
}

// types.ts:178-194 resolve：provider 支持 resolveCodeAction 且 edit 缺失时补全。
// 基准 async + try/catch（onUnexpectedExternalError）；C++ 同步承载，provider 端
// 返回 false = 未解析，无异常上报面。
CodeActionItem &CodeActionItem::resolve(const foundation::CancellationToken &token)
{
    if (provider && action.edit.isEmpty())
    {
        provider->resolveCodeAction(action, token);
    }
    return *this;
}

} // namespace nextpilot::plotscope::editor

#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/common/editor.h" // DEFAULT_EDITOR_ASSOCIATION（对位基准 workbench/common/editor.ts:39）

#include <QDebug>
#include <QJsonObject>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

using base::IDisposable;

bool editorPriorityFromString(const QString &text, RegisteredEditorPriority *out)
{
    if (out == nullptr)
        return false;
    // 五档全覆盖，字符串逐字对齐基准 RegisteredEditorPriority（editorResolverService.ts:144-154）。
    if (text.compare(QLatin1String("exclusive"), Qt::CaseInsensitive) == 0)
    {
        *out = RegisteredEditorPriority::Exclusive;
        return true;
    }
    if (text.compare(QLatin1String("default"), Qt::CaseInsensitive) == 0)
    {
        *out = RegisteredEditorPriority::Default;
        return true;
    }
    if (text.compare(QLatin1String("builtin"), Qt::CaseInsensitive) == 0)
    {
        *out = RegisteredEditorPriority::Builtin;
        return true;
    }
    if (text.compare(QLatin1String("option"), Qt::CaseInsensitive) == 0)
    {
        *out = RegisteredEditorPriority::Option;
        return true;
    }
    if (text.compare(QLatin1String("explicit"), Qt::CaseInsensitive) == 0)
    {
        *out = RegisteredEditorPriority::Explicit;
        return true;
    }
    return false;
}

QString editorPriorityToString(RegisteredEditorPriority priority)
{
    switch (priority)
    {
        case RegisteredEditorPriority::Exclusive: return QStringLiteral("exclusive");
        case RegisteredEditorPriority::Default: return QStringLiteral("default");
        case RegisteredEditorPriority::Builtin: return QStringLiteral("builtin");
        case RegisteredEditorPriority::Option: return QStringLiteral("option");
        case RegisteredEditorPriority::Explicit: return QStringLiteral("explicit");
    }
    return QStringLiteral("default");
}

namespace {
// 声明里的 priority 是字符串（基准 IWebviewEditor.priority: string），裁决时转枚举取排名；
// 未知值按 default 处理（与 platform 解析层的白名单拒收互为兜底）。
int priorityRank(const QString &text)
{
    RegisteredEditorPriority priority = RegisteredEditorPriority::Default;
    if (!editorPriorityFromString(text, &priority))
        priority = RegisteredEditorPriority::Default;
    return editorPriorityToRank(priority);
}
constexpr const char *kEditorAssociationsKey = "workbench.editorAssociations";
// 默认编辑器 id 唯一来源：DEFAULT_EDITOR_ASSOCIATION.id（不再散落 "default" 字面量）。
constexpr const char *kDefaultEditorId = DEFAULT_EDITOR_ASSOCIATION.id;
// 兼容读：关联里出现旧的 editor.scintilla viewType 时映射到默认 id（不写回）。
constexpr const char *kLegacyScintillaViewType = "editor.scintilla";

// 简单 glob：仅支持 '*'（任意段）与 '?'（单字符），大小写不敏感。
bool globMatch(const QString &pattern, const QString &text)
{
    auto match = [](auto self, int pi, int ti, const QString &p, const QString &t) -> bool {
        while (pi < p.size())
        {
            const QChar pc = p.at(pi);
            if (pc == QLatin1Char('*'))
            {
                if (pi + 1 == p.size())
                    return true;
                for (int k = ti; k <= t.size(); ++k)
                    if (self(self, pi + 1, k, p, t))
                        return true;
                return false;
            }
            if (ti >= t.size())
                return false;
            const QChar tc = t.at(ti);
            const bool ok = (pc == QLatin1Char('?')) || pc.toLower() == tc.toLower();
            if (!ok)
                return false;
            ++pi;
            ++ti;
        }
        return ti == t.size();
    };
    return match(match, 0, 0, pattern, text);
}

// 关联设置条目的键形态：有后缀的写成 "*.csv"（同一后缀的所有文件），无后缀写文件全名。
QString associationPatternFor(const QString &resource)
{
    const int slash = qMax(resource.lastIndexOf(QLatin1Char('/')), resource.lastIndexOf(QLatin1Char('\\')));
    const QString name = slash >= 0 ? resource.mid(slash + 1) : resource;
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    if (dot <= 0 || dot == name.size() - 1)
        return name;
    return QLatin1Char('*') + name.mid(dot);
}
} // namespace

bool EditorResolverService::validate(const IExtensionContributions &doc, const QString &owner) const
{
    if (owner.isEmpty())
        return false;
    for (const auto &candidate : doc.customEditors)
        for (const auto &existing : m_editors)
            if (!candidate.viewType.isEmpty() && candidate.viewType == existing.viewType && existing.owner != owner)
            {
                qWarning() << "EditorResolverService::validate: customEditor viewType 已被其他 owner 声明:"
                           << candidate.viewType << "existing=" << existing.owner << "new=" << owner;
                return false;
            }
    return true;
}

void EditorResolverService::declare(const IExtensionContributions &doc, const QString &owner)
{
    if (owner.isEmpty())
        return;
    for (const auto &e : doc.customEditors)
    {
        auto withOwner = e;
        withOwner.owner = owner;
        m_editors.append(withOwner);
    }
}

void EditorResolverService::undeclare(const QString &owner)
{
    for (int i = m_editors.size() - 1; i >= 0; --i)
        if (m_editors.at(i).owner == owner)
            m_editors.removeAt(i);
}

std::unique_ptr<IDisposable> EditorResolverService::registerEditor(const IWebviewEditor &editor,
                                                                   CustomTextEditorProvider *provider)
{
    // 对位 VSCode `registerEditor(globPattern, editorInfo, options, factoryObject): IDisposable`：
    // 一次调用完成 selector 声明 + provider 注册，返回句柄精确撤销这一条。
    const QString &viewType = editor.viewType;
    if (viewType.isEmpty() || provider == nullptr || editor.selector.isEmpty())
        return nullptr;
    // viewType 跨 owner 全局唯一：已声明或已注册一律拒（承载基准的 throw）。
    if (!editorOwner(viewType).isEmpty() || m_providers.contains(viewType))
        return nullptr;

    IWebviewEditor declared = editor;
    declared.owner = editor.owner.isEmpty() ? viewType : editor.owner;
    m_editors.append(declared);
    m_providers.insert(viewType, ProviderEntry{provider, declared.owner, false});

    class Handle final : public IDisposable
    {
    public:
        Handle(EditorResolverService *reg, QString viewType) : m_reg(reg), m_viewType(std::move(viewType)) {}
        void dispose() override
        {
            if (m_reg && !m_viewType.isEmpty())
            {
                m_reg->m_providers.remove(m_viewType);
                for (int i = m_reg->m_editors.size() - 1; i >= 0; --i)
                    if (m_reg->m_editors.at(i).viewType == m_viewType)
                        m_reg->m_editors.removeAt(i);
                m_viewType.clear();
            }
        }

    private:
        EditorResolverService *m_reg;
        QString m_viewType;
    };
    return std::make_unique<Handle>(this, viewType);
}

// 扩展点解析路径：声明已由 declare 写入，这里仅为该 viewType 挂 provider。
std::unique_ptr<IDisposable>
EditorResolverService::registerEditor(const QString &viewType, CustomTextEditorProvider *provider, const QString &owner)
{
    if (viewType.isEmpty() || provider == nullptr || owner.isEmpty())
        return nullptr;
    if (editorOwner(viewType) != owner)
        return nullptr;
    if (m_providers.contains(viewType))
        return nullptr; // 先到者为准
    m_providers.insert(viewType, ProviderEntry{provider, owner, false});

    class Handle final : public IDisposable
    {
    public:
        Handle(EditorResolverService *reg, QString viewType) : m_reg(reg), m_viewType(std::move(viewType)) {}
        void dispose() override
        {
            if (m_reg && !m_viewType.isEmpty())
            {
                m_reg->m_providers.remove(m_viewType);
                m_viewType.clear();
            }
        }

    private:
        EditorResolverService *m_reg;
        QString m_viewType;
    };
    return std::make_unique<Handle>(this, viewType);
}

CustomTextEditorProvider *EditorResolverService::providerFor(const QString &viewType) const
{
    auto it = m_providers.constFind(viewType);
    return it == m_providers.constEnd() ? nullptr : it.value().provider;
}

QString EditorResolverService::schemeOf(const IResourceEditorInput &ref)
{
    // 显式带 scheme 的资源（settings:、untitled: 等）取前缀；文件路径没有前缀，一律 file。
    const int colon = ref.resource.indexOf(QLatin1Char(':'));
    if (colon <= 0)
        return QStringLiteral("file");
    // Windows 盘符（"D:\..." / "c:/..."）：单字母 + 冒号是驱动器，不是 scheme。
    if (colon == 1 && ref.resource.at(0).isLetter())
        return QStringLiteral("file");
    const QString prefix = ref.resource.left(colon);
    for (const QChar c : prefix)
        if (!(c.isLetterOrNumber() || c == QLatin1Char('+') || c == QLatin1Char('-') || c == QLatin1Char('.')))
            return QStringLiteral("file");
    return prefix.toLower();
}

bool EditorResolverService::isGlobExcludedScheme(const QString &scheme)
{
    // 对位基准 globMatchesResource 的 excludedSchemes（editorResolverService.ts:484-489）：
    // extension / webviewPanel / vscodeWorkspaceTrust / vscodeSettings 不匹配任何 glob。
    // 本仓 scheme 命名沿用既有小写习惯（settings / extension / webviewpanel / workspaceTrust）。
    return scheme.compare(QLatin1String("settings"), Qt::CaseInsensitive) == 0 ||
           scheme.compare(QLatin1String("extension"), Qt::CaseInsensitive) == 0 ||
           scheme.compare(QLatin1String("webviewpanel"), Qt::CaseInsensitive) == 0 ||
           scheme.compare(QLatin1String("workspacetrust"), Qt::CaseInsensitive) == 0;
}

bool EditorResolverService::canSupport(const IWebviewEditor &editor, const IResourceEditorInput &ref)
{
    // 对位基准：options.canSupportResource 省略即 assume everything（common:176-178）。
    return !editor.canSupportResource || editor.canSupportResource(ref);
}

bool EditorResolverService::isCandidate(const IWebviewEditor &editor, const IResourceEditorInput &ref) const
{
    // 裁决阶段候选的统一入口：provider 在位 + selector 命中 + canSupportResource 放行。
    // 对位基准 findMatchingEditors:676-678（canSupportResource 过滤）与 canSupportResource 在三处的复用。
    return providerFor(editor.viewType) != nullptr && selectorMatches(editor, ref) && canSupport(editor, ref);
}

bool EditorResolverService::selectorMatches(const IWebviewEditor &editor, const IResourceEditorInput &ref)
{
    const QString scheme = schemeOf(ref);
    for (const auto &sel : editor.selector)
    {
        // 显式 scheme selector 是精确声明，不走 glob 排除（设置页正是靠它命中）。
        if (!sel.scheme.isEmpty())
        {
            if (sel.scheme.compare(scheme, Qt::CaseInsensitive) == 0)
                return true;
            continue;
        }
        // glob（filenamePattern）匹配遵循基准：被排除的 scheme 不匹配任何 glob。
        if (!sel.filenamePattern.isEmpty() && !isGlobExcludedScheme(scheme) &&
            globMatch(sel.filenamePattern, ref.resource))
            return true;
        if (!sel.mime.isEmpty() && sel.mime == ref.mime)
            return true;
    }
    return false;
}

QString EditorResolverService::editorAssociationFor(const IResourceEditorInput &ref) const
{
    if (m_configuration == nullptr || ref.resource.isEmpty())
        return QString();
    const QJsonValue value = m_configuration->getValue(QString::fromLatin1(kEditorAssociationsKey));
    if (!value.isObject())
        return QString();
    const QJsonObject associations = value.toObject();
    // 命中多条时取最具体的规则：整条路径相等优先，其次文件名精确，再次通配。
    // 具体度排序对位基准 getMatchingRawAssociationsForResource（browser:467-469）：长 glob 更具体。
    QString best;
    int bestScore = -1;
    int bestLen = -1;
    for (auto it = associations.constBegin(); it != associations.constEnd(); ++it)
    {
        if (!it.value().isString() || !globMatch(it.key(), ref.resource))
            continue;
        const bool hasWildcard = it.key().contains(QLatin1Char('*')) || it.key().contains(QLatin1Char('?'));
        const int score = hasWildcard ? 1 : 2;
        // 同分取更长的 glob（更具体），与注册顺序无关。
        if (score > bestScore || (score == bestScore && it.key().size() > bestLen))
        {
            bestScore = score;
            bestLen = it.key().size();
            best = it.value().toString();
        }
    }
    // 旧持久化 id 迁移：editor.scintilla → default，仅读时映射，不写回用户配置。
    if (best == QLatin1String(kLegacyScintillaViewType))
        return QString::fromLatin1(kDefaultEditorId);
    return best;
}

bool EditorResolverService::setEditorAssociation(const QString &filePattern, const QString &editorId)
{
    if (m_configuration == nullptr || filePattern.isEmpty() || editorId.isEmpty())
        return false;
    if (editorId != QLatin1String(kDefaultEditorId) && providerFor(editorId) == nullptr)
        return false;
    const QString key = QString::fromLatin1(kEditorAssociationsKey);
    QJsonObject associations = m_configuration->getValue(key).toObject();
    associations.insert(filePattern, editorId);
    m_configuration->updateValue(key, QJsonValue(associations), ConfigurationTarget::User);
    return true;
}

QString EditorResolverService::resolveWithoutAssociation(const IResourceEditorInput &ref) const
{
    // 对位基准 getDefaultEditorSelection（browser:753-796）+ findMatchingEditors（:664-696）：
    // 收集命中编辑器 → 按 priorityToRank 降序、同档按 glob 长度（具体度）降序 → 取首个。
    // 滤掉 id==default 的编辑器自身（基准 :756），排除项 explicit(rank 0) / option(rank 1)
    // 因 rank 低于 builtin(rank 3) 自然不进默认裁决；exclusive(rank 5) 排首即独占短路。
    struct Hit
    {
        const IWebviewEditor *editor;
        int globLen; // 该条 selector 中最长 glob 的长度；scheme/mime 不参与（基准只比 string glob）
    };
    QList<Hit> hits;
    for (const auto &e : m_editors)
    {
        // 候选须 provider 在位 + selector 命中 + canSupportResource 放行（基准 :676-678）。
        if (!isCandidate(e, ref))
            continue;
        // 默认编辑器本体不参与默认裁决竞争（基准 :756 滤 DEFAULT_EDITOR_ASSOCIATION.id）。
        if (e.viewType == QLatin1String(kDefaultEditorId))
            continue;
        // minPriority = builtin（基准 :755）：低于 builtin 档不进默认裁决。
        if (priorityRank(e.priority) < editorPriorityToRank(RegisteredEditorPriority::Builtin))
            continue;
        int globLen = 0;
        for (const auto &sel : e.selector)
            if (!sel.filenamePattern.isEmpty())
                globLen = qMax(globLen, sel.filenamePattern.size());
        hits.append(Hit{&e, globLen});
    }
    std::stable_sort(hits.begin(), hits.end(), [](const Hit &a, const Hit &b) {
        const int ra = priorityRank(a.editor->priority);
        const int rb = priorityRank(b.editor->priority);
        if (ra == rb)
            return a.globLen > b.globLen; // 同档具体度高（glob 长）者胜，与注册顺序无关
        return ra > rb;
    });
    if (hits.isEmpty())
        return QString();
    // exclusive 排首即独占（基准 :766/:776）：取它，不再看 configured/builtin。
    return hits.first().editor->viewType;
}

QString EditorResolverService::resolveEditor(const IResourceEditorInput &ref) const
{
    const QString associated = editorAssociationFor(ref);
    if (!associated.isEmpty())
    {
        // "default" 表示用户显式退回默认编辑器。默认编辑器本体即 id==default（基准里二者本就是同一实体）。
        if (associated == QLatin1String(kDefaultEditorId))
            return defaultEditorFor(ref);
        if (providerFor(associated) != nullptr)
            return associated;
    }
    // 无用户关联：按基准先跑默认裁决（已滤默认编辑器本体）。
    const QString decided = resolveWithoutAssociation(ref);
    if (!decided.isEmpty())
        return decided;
    // 对位基准 resolveEditor:188-196：默认裁决无人接管时，回落到默认编辑器本体（id==default）。
    // Scintilla 归位后正是这唯一的默认编辑器，所有本地文件由此兜底打开。
    return defaultEditorFor(ref);
}

QString EditorResolverService::defaultEditorFor(const IResourceEditorInput &ref) const
{
    // 对位基准 getEditor(resource, DEFAULT_EDITOR_ASSOCIATION.id) → findEditor:798-808：
    // 只取 id==default 的编辑器本体，且须 canSupportResource 放行（基准 :806）。
    // 基准里默认编辑器恒注册，找不到即返回 undefined（ResolvedStatus.NONE），不做 Builtin 降级。
    for (const auto &e : m_editors)
        if (e.viewType == QLatin1String(kDefaultEditorId) && isCandidate(e, ref))
            return e.viewType;
    return QString();
}

QString EditorResolverService::resolveEditor(const IResourceEditorInput &ref, const QString &forceViewType) const
{
    if (forceViewType.isEmpty())
        return resolveEditor(ref);
    // forceOpenAs：跳过关联与优先级，只要该编辑器声明存在、provider 在位、selector 命中即可
    // （对位 explicit 编辑器"仅显式强开/关联命中才生效"的语义）。
    if (providerFor(forceViewType) == nullptr)
        return QString();
    // 对位基准 findEditor:806：显式 id 也须 canSupportResource 放行。
    for (const auto &e : m_editors)
        if (e.viewType == forceViewType && selectorMatches(e, ref) && canSupport(e, ref))
            return forceViewType;
    return QString();
}

QList<IWebviewEditor> EditorResolverService::getEditors(const IResourceEditorInput &ref) const
{
    // 对位基准 getEditors(resource)（browser:698-721）+ getEditorPicks（openWithEditorPicker.ts:177-210）：
    // - exclusive 命中 → 返回空（基准 :704-706 的 hasExclusiveMatch 短路）；
    // - 候选**包含**默认编辑器本体并置顶（基准 :318-333 补入 default、picker :187-189 置顶），
    //   不在候选里滤掉它（issue 目标 4 措辞与基准源码冲突，按用户金标准以源码为准）；
    // - 其余按 priorityToRank 降序、同档按 glob 长度降序（基准 picker :192 + findMatchingEditors :691-694）。
    QList<IWebviewEditor> hits;
    bool hasExclusive = false;
    for (const auto &e : m_editors)
    {
        // 候选须 canSupportResource 放行（基准 getEditors → getEditorMatches → findMatchingEditors:676）。
        if (!isCandidate(e, ref))
            continue;
        if (e.priority == editorPriorityToString(RegisteredEditorPriority::Exclusive))
            hasExclusive = true;
        hits.append(e);
    }
    if (hasExclusive)
        return {};

    const auto globLenOf = [](const IWebviewEditor &e) {
        int n = 0;
        for (const auto &sel : e.selector)
            if (!sel.filenamePattern.isEmpty())
                n = qMax(n, sel.filenamePattern.size());
        return n;
    };
    const auto isDefault = [](const IWebviewEditor &e) { return e.viewType == QLatin1String(kDefaultEditorId); };
    std::stable_sort(hits.begin(), hits.end(), [&](const IWebviewEditor &a, const IWebviewEditor &b) {
        if (isDefault(a) != isDefault(b))
            return isDefault(a); // 默认编辑器置顶
        const int ra = priorityRank(a.priority);
        const int rb = priorityRank(b.priority);
        if (ra == rb)
            return globLenOf(a) > globLenOf(b);
        return ra > rb;
    });
    return hits;
}

bool EditorResolverService::hasConflictingDefault(const IResourceEditorInput &ref) const
{
    // 对位基准 getDefaultEditorSelection:780-789：
    // - 用户已有关联（associationsFromSetting 非空）→ 不冲突；
    // - possibleEditors 已滤掉 default 本体（:756）、exclusive 与 canSupportResource 不放行（:782-786）；
    // - 剩余多于一个 → conflictingDefault = true。
    if (!editorAssociationFor(ref).isEmpty())
        return false;
    const int builtinRank = editorPriorityToRank(RegisteredEditorPriority::Builtin);
    int possible = 0;
    for (const auto &e : m_editors)
    {
        if (!isCandidate(e, ref))
            continue;
        if (e.viewType == QLatin1String(kDefaultEditorId))
            continue;
        if (e.priority == editorPriorityToString(RegisteredEditorPriority::Exclusive))
            continue;
        if (priorityRank(e.priority) < builtinRank)
            continue;
        ++possible;
    }
    return possible > 1;
}

QList<IWebviewEditor> EditorResolverService::customEditorsOf(const QString &owner) const
{
    QList<IWebviewEditor> out;
    for (const auto &e : m_editors)
        if (e.owner == owner)
            out.append(e);
    return out;
}

QStringList EditorResolverService::declaredOwners() const
{
    QStringList out;
    for (const auto &e : m_editors)
        if (!e.owner.isEmpty() && !out.contains(e.owner))
            out.append(e.owner);
    return out;
}

QString EditorResolverService::editorOwner(const QString &viewType) const
{
    for (const auto &e : m_editors)
        if (e.viewType == viewType)
            return e.owner;
    return QString();
}

} // namespace nextpilot::plotscope::workbench

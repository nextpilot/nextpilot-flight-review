#include "editor/common/services/languageService.h"

#include "platform/configuration/common/configuration.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {

constexpr const char *kFilesAssociationsKey = "files.associations";

// glob：对位基准 `base/common/glob.ts` 的 `parse(pattern, {ignoreCase:true})`。
//   - '?' 匹配单个非路径分隔符字符（基准 NO_PATH_REGEX = [^/\\]）；
//   - 单个 '*' 匹配任意个非路径分隔符字符（基准 starsToRegExp(1) = [^/\\]*）；
//   - 连续 '**' 为 globstar，可跨路径段。
// 大小写不敏感（基准 ignoreCase:true -> RegExp 的 i 标志）。
// 注意：本函数用于 basename 或含分隔符的完整 path（见 filepatternMatches）；
// editorResolverService.cpp 的同名实现对完整 resource 匹配、'*' 不挡分隔符，二者语义不同，
// 各自按基准消费点承载（本仓无 base/common/glob 抽象）。
bool globMatch(const QString &pattern, const QString &text)
{
    const auto isSeparator = [](QChar c) { return c == QLatin1Char('/') || c == QLatin1Char('\\'); };
    auto match = [&](auto self, int pi, int ti) -> bool {
        while (pi < pattern.size())
        {
            const QChar pc = pattern.at(pi);
            if (pc == QLatin1Char('*'))
            {
                int starEnd = pi;
                while (starEnd < pattern.size() && pattern.at(starEnd) == QLatin1Char('*'))
                    ++starEnd;
                const bool globstar = (starEnd - pi) >= 2;
                pi = starEnd;
                // "**/"（globstar 后紧跟分隔符）：对位基准 starsToRegExp(2)，匹配零个或多个
                // 路径段。零段时整段 "**/" 可被跳过；多段时逐分隔符推进。
                if (globstar && pi < pattern.size() && isSeparator(pattern.at(pi)))
                {
                    const int afterSlash = pi + 1;
                    if (self(self, afterSlash, ti)) // 零个路径段
                        return true;
                    for (int k = ti; k < text.size(); ++k)
                        if (isSeparator(text.at(k)) && self(self, afterSlash, k + 1))
                            return true;
                    return false;
                }
                if (pi == pattern.size())
                {
                    if (globstar)
                        return true;
                    for (int k = ti; k < text.size(); ++k)
                        if (isSeparator(text.at(k)))
                            return false;
                    return true;
                }
                for (int k = ti; k <= text.size(); ++k)
                {
                    if (!globstar && k > ti && isSeparator(text.at(k - 1)))
                        break;
                    if (self(self, pi, k))
                        return true;
                }
                return false;
            }
            if (ti >= text.size())
                return false;
            const QChar tc = text.at(ti);
            if (pc == QLatin1Char('?'))
            {
                if (isSeparator(tc))
                    return false;
                ++pi;
                ++ti;
                continue;
            }
            if (pc.toLower() != tc.toLower())
                return false;
            ++pi;
            ++ti;
        }
        return ti == text.size();
    };
    return match(match, 0, 0);
}

QString basenameOf(const QString &path)
{
    const int slash = qMax(path.lastIndexOf(QLatin1Char('/')), path.lastIndexOf(QLatin1Char('\\')));
    return slash >= 0 ? path.mid(slash + 1) : path;
}

// 对位基准 `getAssociationByPath` 的 filepattern 分支：pattern 含路径分隔符时
// 匹配完整 path，否则只匹配 basename。
bool filepatternMatches(const QString &pattern, const QString &path)
{
    const bool matchOnPath = pattern.contains(QLatin1Char('/')) || pattern.contains(QLatin1Char('\\'));
    return globMatch(pattern, matchOnPath ? path : basenameOf(path));
}

} // namespace

LanguageService::LanguageService(IConfigurationService *configuration) : m_configuration(configuration)
{
    updateMime();
}

LanguageService::~LanguageService() = default;

bool LanguageService::registerLanguage(const ILanguageContribution &def)
{
    if (def.id.isEmpty())
        return false;
    if (m_languages.contains(def.id))
        qWarning() << "LanguageService::registerLanguage: 语言 id 重复声明，后声明者优先:" << def.id;
    else
        m_order.append(def.id);
    m_languages.insert(def.id, def);
    rebuildAssociations();
    fireChanged();
    return true;
}

void LanguageService::unregisterLanguage(const QString &languageId)
{
    if (!m_languages.remove(languageId))
        return;
    m_order.removeAll(languageId);
    rebuildAssociations();
    fireChanged();
}

bool LanguageService::isRegisteredLanguageId(const QString &languageId) const
{
    return !languageId.isEmpty() && m_languages.contains(languageId);
}

QStringList LanguageService::getRegisteredLanguageIds() const { return m_order; }

QStringList LanguageService::getExtensions(const QString &languageId) const
{
    return m_languages.value(languageId).extensions;
}

QStringList LanguageService::getFilenames(const QString &languageId) const
{
    return m_languages.value(languageId).filenames;
}

QString LanguageService::mimeForLanguage(const QString &languageId) const
{
    const ILanguageContribution lang = m_languages.value(languageId);
    if (!lang.mimetypes.isEmpty())
        return lang.mimetypes.first();
    // 对位基准 `updateMime` 的 `|| 'text/x-' + langId` 分支。
    return QStringLiteral("text/x-") + languageId;
}

QString LanguageService::getMimeType(const QString &languageId) const
{
    if (!isRegisteredLanguageId(languageId))
        return QString();
    return mimeForLanguage(languageId);
}

QString LanguageService::getLanguageIdByLanguageName(const QString &languageName) const
{
    if (languageName.isEmpty())
        return QString();
    for (const QString &id : m_order)
        for (const QString &alias : m_languages.value(id).aliases)
            if (alias.compare(languageName, Qt::CaseInsensitive) == 0)
                return id;
    return QString();
}

QString LanguageService::iconForLanguage(const QString &languageId, bool dark) const
{
    const ILanguageContribution lang = m_languages.value(languageId);
    if (lang.id.isEmpty())
        return QString();
    // 对位基准 languageExtensionPoint.icon：按当前主题取 light/dark，空则回退另一支（基准同口径）。
    const QString icon = dark ? lang.iconDark : lang.iconLight;
    return icon.isEmpty() ? (dark ? lang.iconLight : lang.iconDark) : icon;
}

void LanguageService::rebuildAssociations()
{
    m_associations.clear();
    // 顺序对位基准 LanguagesRegistry：按声明顺序展开，后声明者在同优先级下覆盖先声明者
    // （`getAssociationByPath` 正序遍历 + 直接赋值，等价于后写优先）。
    for (const QString &id : m_order)
    {
        const ILanguageContribution lang = m_languages.value(id);
        const QString mime = mimeForLanguage(id);
        for (const QString &filename : lang.filenames)
        {
            Association a;
            a.id = id;
            a.mime = mime;
            a.filename = filename;
            m_associations.append(a);
        }
        for (const QString &pattern : lang.filenamePatterns)
        {
            Association a;
            a.id = id;
            a.mime = mime;
            a.filepattern = pattern;
            m_associations.append(a);
        }
        for (const QString &extension : lang.extensions)
        {
            Association a;
            a.id = id;
            a.mime = mime;
            a.extension = extension.startsWith(QLatin1Char('.')) ? extension : QLatin1Char('.') + extension;
            m_associations.append(a);
        }
        if (!lang.firstLine.isEmpty())
        {
            Association a;
            a.id = id;
            a.mime = mime;
            a.firstline = lang.firstLine;
            m_associations.append(a);
        }
    }
}

const LanguageService::Association *LanguageService::associationByPath(const QList<Association> &associations,
                                                                       const QString &path) const
{
    if (path.isEmpty())
        return nullptr;
    const QString name = basenameOf(path);
    const Association *filenameMatch = nullptr;
    const Association *filepatternMatch = nullptr;
    const Association *extensionMatch = nullptr;

    // 对位基准 `getAssociationByPath`：filename 精确 > filepattern 最长 > extension 最长。
    // 倒序遍历（后注册者优先，基准 issue 20074）：同级打平时取最后声明的一条。
    // 基准 filename 用 equals(..., true) 大小写不敏感，这里对齐。
    for (int i = associations.size() - 1; i >= 0; --i)
    {
        const Association &a = associations.at(i);
        if (filenameMatch == nullptr && !a.filename.isEmpty() && a.filename.compare(name, Qt::CaseInsensitive) == 0)
            filenameMatch = &a; // 锁定首次命中（倒序 = 后声明优先），对位基准命中即 break
        else if (!a.filepattern.isEmpty() && filepatternMatches(a.filepattern, path))
        {
            if (filepatternMatch == nullptr || a.filepattern.size() > filepatternMatch->filepattern.size())
                filepatternMatch = &a;
        }
        else if (!a.extension.isEmpty() && name.endsWith(a.extension, Qt::CaseInsensitive))
        {
            if (extensionMatch == nullptr || a.extension.size() > extensionMatch->extension.size())
                extensionMatch = &a;
        }
    }
    return filenameMatch ? filenameMatch : (filepatternMatch ? filepatternMatch : extensionMatch);
}

const LanguageService::Association *LanguageService::associationByFirstline(const QList<Association> &associations,
                                                                            const QString &firstLine) const
{
    if (firstLine.isEmpty())
        return nullptr;
    // 对位基准 `getAssociationByFirstline`：先剥 UTF8 BOM，再倒序遍历（后注册者优先），
    // 逐条 `firstLine.match(pattern)`，第一个命中即返回。
    QString text = firstLine;
    if (text.startsWith(QChar(0xFEFF)))
        text.remove(0, 1);
    for (int i = associations.size() - 1; i >= 0; --i)
    {
        const Association &a = associations.at(i);
        if (a.firstline.isEmpty())
            continue;
        const QRegularExpression re(a.firstline);
        if (!re.isValid())
            continue; // 对位基准 `try { new RegExp(...) } catch {}`：坏正则跳过，不抛。
        if (re.match(text).hasMatch())
            return &a;
    }
    return nullptr;
}

QString LanguageService::guessLanguageIdByFilepathOrFirstLine(const QString &path, const QString &firstLine) const
{
    // 三级对位基准 `getAssociations`（languagesAssociations.ts）：
    //   1) files.associations 用户关联 → 2) 已注册语言 → 3) firstLine。
    // firstLine 分支扫的是 registeredAssociations 全表（user + platform，基准 getAssociationByFirstline），
    // 不是只有 contributes.languages；这里合并两张表后倒序匹配。
    if (const Association *hit = associationByPath(m_userAssociations, path))
        return hit->id;
    if (const Association *hit = associationByPath(m_associations, path))
        return hit->id;
    QList<Association> allAssociations = m_userAssociations;
    allAssociations.append(m_associations);
    if (const Association *hit = associationByFirstline(allAssociations, firstLine))
        return hit->id;
    return QString::fromLatin1(kPlaintextLanguageId);
}

std::unique_ptr<base::IDisposable> LanguageService::onDidChange(std::function<void()> listener)
{
    if (!listener)
        return nullptr;
    const quint64 id = m_nextListenerId++;
    m_listeners.insert(id, std::move(listener));
    return std::make_unique<base::LambdaDisposable>([this, id]() { m_listeners.remove(id); });
}

void LanguageService::fireChanged()
{
    // 遍历副本：监听器内可能再注册/撤销（对位 Event 的分发语义，不改迭代中的容器）。
    const QList<std::function<void()>> snapshot = m_listeners.values();
    for (const auto &listener : snapshot)
        listener();
}

void LanguageService::updateMime()
{
    m_userAssociations.clear();
    if (m_configuration != nullptr)
    {
        const QJsonValue value = m_configuration->getValue(QString::fromLatin1(kFilesAssociationsKey));
        if (value.isObject())
        {
            const QJsonObject associations = value.toObject();
            for (auto it = associations.constBegin(); it != associations.constEnd(); ++it)
            {
                if (!it.value().isString())
                {
                    // 对位基准：非 string 值打 warn 后跳过，不让一条脏值废掉整张表。
                    qWarning() << "LanguageService::updateMime: 忽略 files.associations 的非字符串值:" << it.key()
                               << it.value().type();
                    continue;
                }
                Association a;
                a.id = it.value().toString();
                a.mime = mimeForLanguage(a.id);
                a.filepattern = it.key();
                m_userAssociations.append(a);
            }
        }
    }
    fireChanged();
}

} // namespace nextpilot::plotscope::workbench

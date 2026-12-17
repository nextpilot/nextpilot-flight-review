#pragma once

// 对位 VSCode `src/vs/base/common/labels.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件搬完：`IPathLabelFormatting`（labels.ts:12）、`IRelativePathProvider`（:32）、
// `IUserHomeProvider`（:41）、`getPathLabel`（:45）、`getRelativePathLabel`（:98）、
// `normalizeDriveLetter`（:139）、`normalizedUserHomeCached`/`tildify`（:148）、`untildify`（:178）、
// `shorten`（:217）、`ISeparator`/`Type`/`ISegment`（:318-329）、`template`（:337）、
// `mnemonicMenuLabel`（:418）、`mnemonicButtonLabel`（:434）、`unmnemonicLabel`（:461）、
// `splitRecentLabel`（:468）/`splitName`（:483）。
//
// 承载差异（如实标注）：
//   - 基准 `resource.fsPath` 是 URI getter，本仓由 `uriToFsPath(uri, keepDriveLetterCasing)` 承载
//     （uri.ts 侧已登记的同一承载），调用点写 `uriToFsPath(resource, false)`。
//   - 基准匿名对象类型（`{ folders: ... }`、`{ uri; name? }`、`{ name; parentPath }`、
//     `{ withMnemonic; withoutMnemonic }`）按本仓约定落 `std::tuple`（不新增具名类型），
//     第 0/1 元素即基准字段序。
//   - 基准 `template(template, values = Object.create(null))` 的值域是
//     `string | ISeparator | undefined | null`，C++ 落 `std::variant<QString, ISeparator>`，
//     缺键即基准的 undefined/null。基准函数名 `template` 是 C++ 关键字，改名 `templateString`
//     （同 `SetWithKey.delete` → `remove` 的关键字承载），参数与语义不变。
//   - 基准 `mnemonicButtonLabel` 两个重载（`forceDisableMnemonics: true` 返回 string，否则返回
//     `{ withMnemonic, withoutMnemonic }`）只靠参数值 + 返回类型区分，C++ 重载不能只靠返回类型
//     区分，故落单函数返回 `std::variant<QString, std::tuple<QString, QString>>`，两支逐支对应。
//   - 基准 `enum Type { TEXT, VARIABLE, SEPARATOR }`（非 const enum）落 `enum class Type`，次序一致。
//   - 基准 `pathLib.normalize/basename/dirname` 走本仓 `foundation::path::win32` / `posix`
//     的 `std::function` 字段（path.h 已登记）。
//   - 基准 `extUri` / `extUriIgnorePathCase` 常量实例在本仓是 `extUri()` / `extUriIgnorePathCase()`
//     单例函数（resources.h 已登记）。

#include "base/common/extpath.h"
#include "base/common/path.h"
#include "base/common/platform.h"
#include "base/common/resources.h"
#include "base/common/strings.h"
#include "base/common/uri.h"

#include <QChar>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <map>
#include <optional>
#include <tuple>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

class IRelativePathProvider;
struct IUserHomeProvider;

// labels.ts:12 `export interface IPathLabelFormatting`
struct IPathLabelFormatting
{
    // The OS the path label is from to produce a label that matches OS expectations.
    foundation::platform::OperatingSystem os;
    // Whether to add a `~` when the path is in the user home directory
    // (only applies to Linux, macOS but not Windows).
    std::optional<IUserHomeProvider *> tildify;
    // Whether to convert to a relative path if the path is within any of the opened workspace folders.
    std::optional<IRelativePathProvider *> relative;
};

// labels.ts:32 `export interface IRelativePathProvider`
class IRelativePathProvider
{
public:
    virtual ~IRelativePathProvider() = default;

    // Whether to not add a prefix when in multi-root workspace.
    virtual bool noPrefix() const = 0;

    virtual std::tuple<std::vector<std::tuple<foundation::URI, std::optional<QString>>>> getWorkspace() const = 0;
    virtual std::optional<std::tuple<foundation::URI, std::optional<QString>>>
    getWorkspaceFolder(const foundation::URI &resource) const = 0;
};

// labels.ts:41 `export interface IUserHomeProvider`
struct IUserHomeProvider
{
    foundation::URI userHome;
};

// 基准 labels.ts 中 `normalizeDriveLetter` / `tildify` 位于 `getPathLabel` 之下，TS 的函数提升
// 让调用合法；C++ 没有提升，故在此声明。默认实参只写在声明处。
inline QString normalizeDriveLetter(const QString &path, bool isWindowsOS = foundation::platform::isWindows);
inline QString tildify(const QString &path, const QString &userHome,
                       foundation::platform::OperatingSystem os = foundation::platform::OS);

// labels.ts:98 `function getRelativePathLabel(...)`
inline std::optional<QString> getRelativePathLabel(const foundation::URI &resource,
                                                   const IRelativePathProvider &relativePathProvider,
                                                   foundation::platform::OperatingSystem os)
{
    const foundation::path::IPath &pathLib =
        os == foundation::platform::OperatingSystem::Windows ? foundation::path::win32 : foundation::path::posix;
    const foundation::IExtUri &extUriLib =
        os == foundation::platform::OperatingSystem::Linux ? foundation::extUri() : foundation::extUriIgnorePathCase();

    const std::tuple<std::vector<std::tuple<foundation::URI, std::optional<QString>>>> workspace =
        relativePathProvider.getWorkspace();
    if (std::get<0>(workspace).empty())
    {
        return std::nullopt;
    }
    const std::tuple<foundation::URI, std::optional<QString>> &firstFolder = std::get<0>(workspace).front();

    // This is a bit of a hack, but in order to figure out the folder the resource belongs to, we need
    // to make sure to convert it to a workspace resource. We cannot assume that the resource is
    // already matching the workspace.
    foundation::URI relativeResource = resource;
    if (relativeResource.scheme() != std::get<0>(firstFolder).scheme() && relativeResource.path().size() > 0 &&
        relativeResource.path().at(0) == QLatin1Char('/') &&
        (relativeResource.path().size() < 2 || relativeResource.path().at(1) != QLatin1Char('/')))
    {
        relativeResource = std::get<0>(firstFolder).with({}, {}, relativeResource.path());
    }

    const std::optional<std::tuple<foundation::URI, std::optional<QString>>> folder =
        relativePathProvider.getWorkspaceFolder(relativeResource);
    if (!folder)
    {
        return std::nullopt;
    }
    const foundation::URI &folderUri = std::get<0>(*folder);

    std::optional<QString> relativePathLabel;
    if (extUriLib.isEqual(&folderUri, &relativeResource))
    {
        relativePathLabel = QStringLiteral(""); // no label if paths are identical
    }
    else
    {
        relativePathLabel = extUriLib.relativePath(folderUri, relativeResource).value_or(QStringLiteral(""));
    }

    // normalize
    if (relativePathLabel && !relativePathLabel->isEmpty())
    {
        relativePathLabel = pathLib.normalize(*relativePathLabel);
    }

    // always show root basename if there are multiple folders
    if (std::get<0>(workspace).size() > 1 && !relativePathProvider.noPrefix())
    {
        const std::optional<QString> &folderName = std::get<1>(*folder);
        const QString rootName = folderName ? *folderName : extUriLib.basenameOrAuthority(folderUri);
        relativePathLabel = (relativePathLabel && !relativePathLabel->isEmpty())
                                ? QStringLiteral("%1 • %2").arg(rootName, *relativePathLabel)
                                : rootName;
    }

    return relativePathLabel;
}

// labels.ts:45 `export function getPathLabel(resource: URI, formatting: IPathLabelFormatting): string`
inline QString getPathLabel(const foundation::URI &resource, const IPathLabelFormatting &formatting)
{
    const foundation::platform::OperatingSystem os = formatting.os;
    IUserHomeProvider *const tildifier = formatting.tildify ? *formatting.tildify : nullptr;
    IRelativePathProvider *const relatifier = formatting.relative ? *formatting.relative : nullptr;

    // return early with a relative path if we can resolve one
    if (relatifier)
    {
        const std::optional<QString> relativePath = getRelativePathLabel(resource, *relatifier, os);
        if (relativePath)
        {
            return *relativePath;
        }
    }

    // otherwise try to resolve a absolute path label and apply target OS standard path separators if
    // target OS differs from actual OS we are running in
    QString absolutePath = uriToFsPath(resource, false);
    if (os == foundation::platform::OperatingSystem::Windows && !foundation::platform::isWindows)
    {
        absolutePath.replace(QLatin1Char('/'), QLatin1Char('\\'));
    }
    else if (os != foundation::platform::OperatingSystem::Windows && foundation::platform::isWindows)
    {
        absolutePath.replace(QLatin1Char('\\'), QLatin1Char('/'));
    }

    // macOS/Linux: tildify with provided user home directory
    if (os != foundation::platform::OperatingSystem::Windows && tildifier)
    {
        const QString userHome = uriToFsPath(tildifier->userHome, false);

        // This is a bit of a hack, but in order to figure out if the resource is in the user home, we
        // need to make sure to convert it to a user home resource. We cannot assume that the resource
        // is already a user home resource.
        QString userHomeCandidate;
        if (resource.scheme() != tildifier->userHome.scheme() && !resource.path().isEmpty() &&
            resource.path().at(0) == QLatin1Char('/') &&
            (resource.path().size() < 2 || resource.path().at(1) != QLatin1Char('/')))
        {
            userHomeCandidate = uriToFsPath(tildifier->userHome.with({}, {}, resource.path()), false);
        }
        else
        {
            userHomeCandidate = absolutePath;
        }

        absolutePath = tildify(userHomeCandidate, userHome, os);
    }

    // normalize
    const foundation::path::IPath &pathLib =
        os == foundation::platform::OperatingSystem::Windows ? foundation::path::win32 : foundation::path::posix;
    return pathLib.normalize(normalizeDriveLetter(absolutePath, os == foundation::platform::OperatingSystem::Windows));
}

// labels.ts:139 `export function normalizeDriveLetter(path: string, isWindowsOS: boolean = isWindows): string`
inline QString normalizeDriveLetter(const QString &path, bool isWindowsOS)
{
    if (foundation::hasDriveLetter(path, isWindowsOS))
    {
        return QString(path.at(0)).toUpper() + path.mid(1);
    }

    return path;
}

// labels.ts:148 `let normalizedUserHomeCached: { original: string; normalized: string }`
inline std::tuple<QString, QString> &normalizedUserHomeCached()
{
    static std::tuple<QString, QString> cache; // 基准 Object.create(null) → 空 cache
    return cache;
}

// labels.ts:149 `export function tildify(path: string, userHome: string, os = OS): string`
inline QString tildify(const QString &path, const QString &userHome, foundation::platform::OperatingSystem os)
{
    if (os == foundation::platform::OperatingSystem::Windows || path.isEmpty() || userHome.isEmpty())
    {
        return path; // unsupported on Windows
    }

    std::optional<QString> normalizedUserHome;
    if (std::get<0>(normalizedUserHomeCached()) == userHome)
    {
        normalizedUserHome = std::get<1>(normalizedUserHomeCached());
    }
    if (!normalizedUserHome)
    {
        QString value = userHome;
        if (foundation::platform::isWindows)
        {
            value = foundation::toSlashes(value); // make sure the path is POSIX normalized on Windows
        }
        value = QStringLiteral("%1%2").arg(foundation::strings::rtrim(value, foundation::path::posix.sep),
                                           foundation::path::posix.sep);
        normalizedUserHomeCached() = std::make_tuple(userHome, value);
        normalizedUserHome = value;
    }

    QString normalizedPath = path;
    if (foundation::platform::isWindows)
    {
        normalizedPath = foundation::toSlashes(normalizedPath);
    }

    // Linux: case sensitive, macOS: case insensitive
    const bool inHome = os == foundation::platform::OperatingSystem::Linux
                            ? normalizedPath.startsWith(*normalizedUserHome)
                            : foundation::strings::startsWithIgnoreCase(normalizedPath, *normalizedUserHome);
    if (inHome)
    {
        return QStringLiteral("~%1%2").arg(foundation::path::posix.sep, normalizedPath.mid(normalizedUserHome->size()));
    }

    return path;
}

// labels.ts:178 `export function untildify(path: string, userHome: string): string`
inline QString untildify(const QString &path, const QString &userHome)
{
    // 基准 `path.replace(/^~($|\/|\\)/, `${userHome}$1`)`
    static const QRegularExpression pattern(QStringLiteral("^~($|/|\\\\)"));
    const QRegularExpressionMatch match = pattern.match(path);
    if (!match.hasMatch())
    {
        return path;
    }
    return userHome + match.captured(1) + path.mid(match.capturedLength(0));
}

// labels.ts:200 `const ellipsis = '\u2026'` / `const unc = '\\\\'` / `const home = '~'`
inline const QString ellipsis = QString(QChar(0x2026));
inline const QString unc = QStringLiteral("\\\\");
inline const QString home = QStringLiteral("~");

// labels.ts:203 `const urlSchemaRegexp = /^[^:/\\?#]+?:\/\//`
inline const QRegularExpression urlSchemaRegexp(QStringLiteral(R"(^[^:/\\?#]+?:\/\/)"));

// labels.ts:205 `export function shorten(paths: string[], defaultPathSeparator: string = sep): string[]`
inline std::vector<QString> shorten(const std::vector<QString> &paths,
                                    const QString &defaultPathSeparator = foundation::path::sep)
{
    std::vector<QString> shortenedPaths(paths.size());

    // for every path
    bool match = false;
    for (size_t pathIndex = 0; pathIndex < paths.size(); pathIndex++)
    {
        QString pathSeparator = defaultPathSeparator;
        const QString &originalPath = paths[pathIndex];

        if (originalPath.isEmpty())
        {
            shortenedPaths[pathIndex] = QStringLiteral(".%1").arg(pathSeparator);
            continue;
        }

        match = true;

        // trim for now and concatenate unc path (e.g. \\network) or root path (/etc, ~/etc) later
        QString prefix;
        QString trimmedPath = originalPath;
        if (urlSchemaRegexp.match(trimmedPath).hasMatch())
        {
            prefix = trimmedPath.left(static_cast<int>(trimmedPath.indexOf(QStringLiteral("//"))) + 2);
            trimmedPath = trimmedPath.mid(static_cast<int>(trimmedPath.indexOf(QStringLiteral("//"))) + 2);
            pathSeparator = QStringLiteral("/");
        }
        else if (trimmedPath.indexOf(unc) == 0)
        {
            prefix = trimmedPath.left(static_cast<int>(trimmedPath.indexOf(unc)) + unc.size());
            trimmedPath = trimmedPath.mid(static_cast<int>(trimmedPath.indexOf(unc)) + unc.size());
        }
        else if (trimmedPath.indexOf(pathSeparator) == 0)
        {
            prefix = trimmedPath.left(static_cast<int>(trimmedPath.indexOf(pathSeparator)) + pathSeparator.size());
            trimmedPath = trimmedPath.mid(static_cast<int>(trimmedPath.indexOf(pathSeparator)) + pathSeparator.size());
        }
        else if (trimmedPath.indexOf(home) == 0)
        {
            prefix = trimmedPath.left(static_cast<int>(trimmedPath.indexOf(home)) + home.size());
            trimmedPath = trimmedPath.mid(static_cast<int>(trimmedPath.indexOf(home)) + home.size());
        }

        // pick the first shortest subpath found
        const QStringList segmentsList = trimmedPath.split(pathSeparator);
        std::vector<QString> segments;
        segments.reserve(static_cast<size_t>(segmentsList.size()));
        for (const QString &segment : segmentsList)
        {
            segments.push_back(segment);
        }

        for (int subpathLength = 1; match && subpathLength <= static_cast<int>(segments.size()); subpathLength++)
        {
            for (int start = static_cast<int>(segments.size()) - subpathLength; match && start >= 0; start--)
            {
                match = false;
                QStringList subpathSegments;
                for (int i = start; i < start + subpathLength; i++)
                {
                    subpathSegments.push_back(segments[static_cast<size_t>(i)]);
                }
                QString subpath = subpathSegments.join(pathSeparator);

                // that is unique to any other path
                for (size_t otherPathIndex = 0; !match && otherPathIndex < paths.size(); otherPathIndex++)
                {
                    // suffix subpath treated specially as we consider no match 'x' and 'x/...'
                    if (otherPathIndex != pathIndex && !paths[otherPathIndex].isEmpty() &&
                        paths[otherPathIndex].indexOf(subpath) > -1)
                    {
                        const bool isSubpathEnding = (start + subpathLength == static_cast<int>(segments.size()));

                        // Adding separator as prefix for subpath, such that 'endsWith(src, trgt)' considers
                        // subpath as directory name instead of plain string. prefix is not added when either
                        // subpath is root directory or path[otherPathIndex] does not have multiple directories.
                        const QString subpathWithSep = (start > 0 && paths[otherPathIndex].indexOf(pathSeparator) > -1)
                                                           ? pathSeparator + subpath
                                                           : subpath;
                        const bool isOtherPathEnding = paths[otherPathIndex].endsWith(subpathWithSep);

                        match = !isSubpathEnding || isOtherPathEnding;
                    }
                }

                // found unique subpath
                if (!match)
                {
                    QString result;

                    // preserve disk drive or root prefix
                    if (segments[0].endsWith(QLatin1Char(':')) || !prefix.isEmpty())
                    {
                        if (start == 1)
                        {
                            // extend subpath to include disk drive prefix
                            start = 0;
                            subpathLength++;
                            subpath = segments[0] + pathSeparator + subpath;
                        }

                        if (start > 0)
                        {
                            result = segments[0] + pathSeparator;
                        }

                        result = prefix + result;
                    }

                    // add ellipsis at the beginning if needed
                    if (start > 0)
                    {
                        result = result + ellipsis + pathSeparator;
                    }

                    result = result + subpath;

                    // add ellipsis at the end if needed
                    if (start + subpathLength < static_cast<int>(segments.size()))
                    {
                        // If the last segment is empty, preserve the trailing slash.
                        if (start + subpathLength == static_cast<int>(segments.size()) - 1 && segments.back().isEmpty())
                        {
                            result = result + pathSeparator;
                        }
                        else
                        {
                            result = result + pathSeparator + ellipsis;
                        }
                    }

                    shortenedPaths[pathIndex] = result;
                }
            }
        }

        if (match)
        {
            shortenedPaths[pathIndex] = originalPath; // use original path if no unique subpaths found
        }
    }

    return shortenedPaths;
}

// labels.ts:318 `export interface ISeparator`
struct ISeparator
{
    QString label;
};

// labels.ts:322 `enum Type { TEXT, VARIABLE, SEPARATOR }`
enum class Type
{
    TEXT,
    VARIABLE,
    SEPARATOR
};

// labels.ts:328 `interface ISegment`
struct ISegment
{
    QString value;
    Type type;
};

// labels.ts:337 `export function template(...)`（函数名 `template` 是 C++ 关键字，见文件头）
inline QString templateString(const QString &templateValue,
                              const std::map<QString, std::variant<QString, ISeparator>> &values =
                                  std::map<QString, std::variant<QString, ISeparator>>())
{
    std::vector<ISegment> segments;

    bool inVariable = false;
    QString curVal;
    for (const QChar &character : templateValue)
    {
        // Beginning of variable
        if (character == QLatin1Char('$') || (inVariable && character == QLatin1Char('{')))
        {
            if (!curVal.isEmpty())
            {
                segments.push_back(ISegment{curVal, Type::TEXT});
            }

            curVal = QString();
            inVariable = true;
        }
        // End of variable
        else if (character == QLatin1Char('}') && inVariable)
        {
            const auto resolvedIt = values.find(curVal);

            if (resolvedIt != values.end())
            {
                // Variable
                if (std::holds_alternative<QString>(resolvedIt->second))
                {
                    const QString &resolved = std::get<QString>(resolvedIt->second);
                    if (!resolved.isEmpty())
                    {
                        segments.push_back(ISegment{resolved, Type::VARIABLE});
                    }
                }
                // Separator
                else
                {
                    if (segments.empty() || segments.back().type != Type::SEPARATOR)
                    {
                        // prevent duplicate separators
                        segments.push_back(ISegment{std::get<ISeparator>(resolvedIt->second).label, Type::SEPARATOR});
                    }
                }
            }

            curVal = QString();
            inVariable = false;
        }
        // Text or Variable Name
        else
        {
            curVal += character;
        }
    }

    // Tail
    if (!curVal.isEmpty() && !inVariable)
    {
        segments.push_back(ISegment{curVal, Type::TEXT});
    }

    QString result;
    for (size_t index = 0; index < segments.size(); index++)
    {
        const ISegment &segment = segments[index];

        // Only keep separator if we have values to the left and right
        if (segment.type == Type::SEPARATOR)
        {
            const ISegment *left = index > 0 ? &segments[index - 1] : nullptr;
            const ISegment *right = index + 1 < segments.size() ? &segments[index + 1] : nullptr;

            const auto acceptable = [](const ISegment *candidate) {
                return candidate != nullptr && (candidate->type == Type::VARIABLE || candidate->type == Type::TEXT) &&
                       !candidate->value.isEmpty();
            };
            if (!acceptable(left) || !acceptable(right))
            {
                continue;
            }
        }

        // accept any TEXT and VARIABLE
        result += segment.value;
    }
    return result;
}

// labels.ts:418 `export function mnemonicMenuLabel(label: string, forceDisableMnemonics?: boolean): string`
inline QString mnemonicMenuLabel(const QString &label, bool forceDisableMnemonics = false)
{
    // 基准两条 branch 都用 `label.replace(/&&|&/g, m => m === '&' ? '&&' : '&')`（Windows 语义）
    const auto replaceMnemonics = [](const QString &value) {
        static const QRegularExpression pairOrSingle(QStringLiteral("&&|&"));
        QString out;
        int lastIndex = 0;
        QRegularExpressionMatchIterator it = pairOrSingle.globalMatch(value);
        while (it.hasNext())
        {
            const QRegularExpressionMatch match = it.next();
            out += value.mid(lastIndex, static_cast<int>(match.capturedStart(0)) - lastIndex);
            out += match.captured(0) == QStringLiteral("&") ? QStringLiteral("&&") : QStringLiteral("&");
            lastIndex = static_cast<int>(match.capturedEnd(0));
        }
        out += value.mid(lastIndex);
        return out;
    };

    if (foundation::platform::isMacintosh || forceDisableMnemonics)
    {
        // 基准 `label.replace(/\(&&\w\)|&&/g, '').replace(/&/g, isMacintosh ? '&' : '&&')`
        static const QRegularExpression accelerators(QStringLiteral(R"(\(&&\w\)|&&)"));
        QString without = label;
        without.remove(accelerators);
        return without.replace(QRegularExpression(QStringLiteral("&")),
                               foundation::platform::isMacintosh ? QStringLiteral("&") : QStringLiteral("&&"));
    }

    return replaceMnemonics(label);
}

// labels.ts:434 `export function mnemonicButtonLabel(...)`（两个重载 → variant，见文件头）
inline std::variant<QString, std::tuple<QString, QString>> mnemonicButtonLabel(const QString &label,
                                                                               bool forceDisableMnemonics = false)
{
    static const QRegularExpression accelerators(QStringLiteral(R"(\(&&\w\)|&&)"));
    QString withoutMnemonic = label;
    withoutMnemonic.remove(accelerators);

    if (forceDisableMnemonics)
    {
        return withoutMnemonic;
    }
    if (foundation::platform::isMacintosh)
    {
        return std::make_tuple(withoutMnemonic, withoutMnemonic);
    }

    QString withMnemonic;
    if (foundation::platform::isWindows)
    {
        // 基准 `label.replace(/&&|&/g, m => m === '&' ? '&&' : '&')`
        static const QRegularExpression pairOrSingle(QStringLiteral("&&|&"));
        int lastIndex = 0;
        QRegularExpressionMatchIterator it = pairOrSingle.globalMatch(label);
        while (it.hasNext())
        {
            const QRegularExpressionMatch match = it.next();
            withMnemonic += label.mid(lastIndex, static_cast<int>(match.capturedStart(0)) - lastIndex);
            withMnemonic += match.captured(0) == QStringLiteral("&") ? QStringLiteral("&&") : QStringLiteral("&");
            lastIndex = static_cast<int>(match.capturedEnd(0));
        }
        withMnemonic += label.mid(lastIndex);
    }
    else
    {
        // 基准 `label.replace(/&&/g, '_')`
        withMnemonic = label;
        withMnemonic.replace(QRegularExpression(QStringLiteral("&&")), QStringLiteral("_"));
    }
    return std::make_tuple(withMnemonic, withoutMnemonic);
}

// labels.ts:461 `export function unmnemonicLabel(label: string): string`
inline QString unmnemonicLabel(const QString &label)
{
    QString result = label;
    return result.replace(QRegularExpression(QStringLiteral("&")), QStringLiteral("&&"));
}

// labels.ts:483 `function splitName(fullPath: string): { name: string; parentPath: string }`
inline std::tuple<QString, QString> splitName(const QString &fullPath)
{
    const foundation::path::IPath &p =
        fullPath.indexOf(QLatin1Char('/')) != -1 ? foundation::path::posix : foundation::path::win32;
    const QString name = p.basename(fullPath, std::nullopt);
    const QString parentPath = p.dirname(fullPath);
    if (!name.isEmpty())
    {
        return std::make_tuple(name, parentPath);
    }
    // only the root segment
    return std::make_tuple(parentPath, QStringLiteral(""));
}

// labels.ts:468 `export function splitRecentLabel(recentLabel: string): { name: string; parentPath: string }`
inline std::tuple<QString, QString> splitRecentLabel(const QString &recentLabel)
{
    if (recentLabel.endsWith(QLatin1Char(']')))
    {
        // label with workspace suffix
        const int lastIndexOfSquareBracket =
            static_cast<int>(recentLabel.lastIndexOf(QStringLiteral(" ["), recentLabel.size() - 2));
        if (lastIndexOfSquareBracket != -1)
        {
            const std::tuple<QString, QString> split = splitName(recentLabel.left(lastIndexOfSquareBracket));
            const QString remoteNameWithSpace = recentLabel.mid(lastIndexOfSquareBracket);
            return std::make_tuple(std::get<0>(split) + remoteNameWithSpace, std::get<1>(split));
        }
    }
    return splitName(recentLabel);
}

} // namespace nextpilot::plotscope::base

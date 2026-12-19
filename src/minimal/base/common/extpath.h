#pragma once

// 对位 VSCode `src/vs/base/common/extpath.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `isPathSeparator`（:15）、`toSlashes`（:23）、`toPosixPath`（:36）、`getRoot`（:50）、
// `isUNC`（:109）、`isValidBasename`（:148）、`isEqual`（:181）、`isEqualOrParent`（:199）、
// `isWindowsDriveLetter`（:245）、`sanitizeFilePath`（:249）、`removeTrailingPathSeparator`（:272）、
// `isRootOrDriveLetter`（:290）、`hasDriveLetter`（:305）、`getDriveLetter`（:315）、
// `indexOfPath`（:319）、`IPathWithLineAndColumn` + `parseLineAndColumnAware`（:336）、
// `randomPath`（:378）。
//
// 语言映射：
//   - `string | null | undefined` → `std::optional<QString>`；`number | undefined` → `std::optional<int>`；
//     `ignoreCase?: boolean` 是“缺省即 false”的三态 → `std::optional<bool>` 并按 `value_or(false)` 取值，
//     与基准 `!ignoreCase || ...` 的短路语义一致。
//   - `path.charCodeAt(i)` 越界返回 `NaN`（与任何字符码都不相等）→ C++ 以 `-1` 承载同语义。
//   - `Number(segment)` → `QString::toDouble`，但 JS 把全空串当 0，故空串单独折算为 0。
//   - `Math.random()` → `QRandomGenerator::global()->bounded(...)`。
//   - `platform::isWindows`/`isMacintosh`/`OS`/`sep` 直接取 `platform.h` 与 `path::win32`/`path::posix` 的实例字段。

#include "base/common/charCode.h"
#include "base/common/path.h"
#include "base/common/platform.h"
#include "base/common/strings.h"
#include "base/common/types.h"

#include <QRegularExpression>
#include <QRandomGenerator>
#include <QString>

#include <cmath>
#include <optional>
#include <stdexcept>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 基准 TS 有声明提升，C++ 在使用前前置声明（默认参数只在此声明处给出）。
inline bool isWindowsDriveLetter(int char0);
inline bool hasDriveLetter(const QString &path, bool isWindowsOS = platform::isWindows);
inline QString removeTrailingPathSeparator(QString candidate);

// 对位 extpath.ts:12 isPathSeparator(code)：'/' 或 '\'。
inline bool isPathSeparator(int code)
{
    return code == static_cast<int>(CharCode::Slash) || code == static_cast<int>(CharCode::Backslash);
}

// 对位 extpath.ts:23 toSlashes(osPath)：反斜杠与正斜杠统一成正斜杠。
inline QString toSlashes(const QString &osPath)
{
    QString result = osPath;
    result.replace(QRegularExpression(QStringLiteral("[\\\\/]")), path::posix.sep);
    return result;
}

// 对位 extpath.ts:32 toPosixPath(osPath)：转正斜杠，盘符路径补前导 '/'。
inline QString toPosixPath(QString osPath)
{
    if (osPath.indexOf(QLatin1Char('/')) == -1)
    {
        osPath = toSlashes(osPath);
    }
    static const QRegularExpression driveLetterRe(QStringLiteral("^[a-zA-Z]:(\\/|$)"));
    if (driveLetterRe.match(osPath).hasMatch())
    {
        osPath = QLatin1Char('/') + osPath;
    }
    return osPath;
}

// 对位 extpath.ts:47 getRoot(path, sep)：算路径的 _root_（`c:\`、`files:///`、`\\server\shares\`）。
inline QString getRoot(const QString &path, const QString &sep = path::posix.sep)
{
    if (path.isEmpty())
    {
        return QString();
    }

    const auto cc = [&path](int index) {
        return index < path.size() ? static_cast<int>(path.at(index).unicode()) : -1;
    };
    const int len = path.size();
    const int firstLetter = cc(0);
    if (isPathSeparator(firstLetter))
    {
        if (isPathSeparator(cc(1)))
        {
            // UNC candidate \\localhost\shares\ddd
            if (!isPathSeparator(cc(2)))
            {
                int pos = 3;
                const int start = pos;
                for (; pos < len; pos++)
                {
                    if (isPathSeparator(cc(pos)))
                    {
                        break;
                    }
                }
                if (start != pos && !isPathSeparator(cc(pos + 1)))
                {
                    pos += 1;
                    for (; pos < len; pos++)
                    {
                        if (isPathSeparator(cc(pos)))
                        {
                            return path.left(pos + 1).replace(QRegularExpression(QStringLiteral("[\\\\/]")), sep);
                        }
                    }
                }
            }
        }

        // /user/far
        return sep;
    }

    if (isWindowsDriveLetter(firstLetter))
    {
        // c:\ 或 c:
        if (cc(1) == static_cast<int>(CharCode::Colon))
        {
            if (isPathSeparator(cc(2)))
            {
                return path.left(2) + sep;
            }
            return path.left(2);
        }
    }

    // scheme://authority/path
    int pos = path.indexOf(QStringLiteral("://"));
    if (pos != -1)
    {
        pos += 3;
        for (; pos < len; pos++)
        {
            if (isPathSeparator(cc(pos)))
            {
                return path.left(pos + 1);
            }
        }
    }

    return QString();
}

// 对位 extpath.ts:121 isUNC(path)：是否 `\\hostname\sharename`（非 Windows 恒 false）。
inline bool isUNC(const QString &path)
{
    if (!platform::isWindows)
    {
        return false;
    }
    if (path.size() < 5)
    {
        return false;
    }

    const auto cc = [&path](int index) {
        return index < path.size() ? static_cast<int>(path.at(index).unicode()) : -1;
    };

    if (cc(0) != static_cast<int>(CharCode::Backslash))
    {
        return false;
    }
    if (cc(1) != static_cast<int>(CharCode::Backslash))
    {
        return false;
    }

    int pos = 2;
    const int start = pos;
    for (; pos < path.size(); pos++)
    {
        if (cc(pos) == static_cast<int>(CharCode::Backslash))
        {
            break;
        }
    }
    if (start == pos)
    {
        return false;
    }

    const int code = cc(pos + 1);
    if (code < 0 || code == static_cast<int>(CharCode::Backslash))
    {
        return false;
    }

    return true;
}

namespace {

const QRegularExpression WINDOWS_INVALID_FILE_CHARS(QStringLiteral("[\\\\/:*?\"<>|]"));
const QRegularExpression UNIX_INVALID_FILE_CHARS(QStringLiteral("[/]"));
const QRegularExpression
    WINDOWS_FORBIDDEN_NAMES(QStringLiteral("^(con|prn|aux|clock\\$|nul|lpt[0-9]|com[0-9])(\\.(.*?))?$"),
                            QRegularExpression::CaseInsensitiveOption);

} // namespace

// 对位 extpath.ts:169 isValidBasename(name, isWindowsOS)：文件名的跨平台合法性。
inline bool isValidBasename(const std::optional<QString> &name, bool isWindowsOS = platform::isWindows)
{
    const QRegularExpression &invalidFileChars = isWindowsOS ? WINDOWS_INVALID_FILE_CHARS : UNIX_INVALID_FILE_CHARS;

    if (!name || name->isEmpty() || QRegularExpression(QStringLiteral("^\\s+$")).match(*name).hasMatch())
    {
        return false;
    }
    if (invalidFileChars.match(*name).hasMatch())
    {
        return false;
    }
    if (isWindowsOS && WINDOWS_FORBIDDEN_NAMES.match(*name).hasMatch())
    {
        return false;
    }
    if (*name == QStringLiteral(".") || *name == QStringLiteral(".."))
    {
        return false;
    }
    if (isWindowsOS && name->at(name->size() - 1) == QLatin1Char('.'))
    {
        return false;
    }
    if (isWindowsOS && name->size() != QString(*name).trimmed().size())
    {
        return false;
    }
    if (name->size() > 255)
    {
        return false;
    }

    return true;
}

// 对位 extpath.ts:209 isEqual(pathA, pathB, ignoreCase?)（已 deprecated，语义照搬）。
inline bool isEqual(const QString &pathA, const QString &pathB, std::optional<bool> ignoreCase = std::nullopt)
{
    const bool identityEquals = (pathA == pathB);
    if (!ignoreCase.value_or(false) || identityEquals)
    {
        return identityEquals;
    }
    if (pathA.isEmpty() || pathB.isEmpty())
    {
        return false;
    }
    return strings::equalsIgnoreCase(pathA, pathB);
}

// 对位 extpath.ts:227 isEqualOrParent(base, parentCandidate, ignoreCase?, forcePosixSemantics)。
inline bool isEqualOrParent(QString base, QString parentCandidate, std::optional<bool> ignoreCase = std::nullopt,
                            bool forcePosixSemantics = false)
{
    const QString separator =
        forcePosixSemantics ? path::posix.sep : (platform::isWindows ? path::win32.sep : path::posix.sep);

    if (base == parentCandidate)
    {
        return true;
    }
    if (base.isEmpty() || parentCandidate.isEmpty())
    {
        return false;
    }

    if (base.indexOf(QStringLiteral("..")) >= 0 || parentCandidate.indexOf(QStringLiteral("..")) >= 0)
    {
        base = forcePosixSemantics ? path::posix.normalize(base) : path::normalize(base);
        parentCandidate =
            forcePosixSemantics ? path::posix.normalize(parentCandidate) : path::normalize(parentCandidate);
    }

    if (parentCandidate.size() > base.size())
    {
        return false;
    }

    if (ignoreCase.value_or(false))
    {
        if (!strings::startsWithIgnoreCase(base, parentCandidate))
        {
            return false;
        }
        if (parentCandidate.size() == base.size())
        {
            return true;
        }
        int sepOffset = parentCandidate.size();
        if (parentCandidate.at(parentCandidate.size() - 1) == separator.at(0))
        {
            sepOffset--;
        }
        return base.at(sepOffset) == separator.at(0);
    }

    if (parentCandidate.at(parentCandidate.size() - 1) != separator.at(0))
    {
        parentCandidate += separator;
    }
    return base.indexOf(parentCandidate) == 0;
}

// 对位 extpath.ts:275 isWindowsDriveLetter(char0)。
inline bool isWindowsDriveLetter(int char0)
{
    return char0 >= static_cast<int>(CharCode::A) && char0 <= static_cast<int>(CharCode::Z) ||
           char0 >= static_cast<int>(CharCode::a) && char0 <= static_cast<int>(CharCode::z);
}

// 对位 extpath.ts:279 sanitizeFilePath(candidate, cwd)：补绝对、归一化、去尾分隔符。
inline QString sanitizeFilePath(QString candidate, const QString &cwd)
{
    const QString sep = platform::isWindows ? path::win32.sep : path::posix.sep;

    // 特例：允许只给盘符（不带反斜杠）
    if (platform::isWindows && candidate.endsWith(QLatin1Char(':')))
    {
        candidate += sep;
    }
    if (!path::isAbsolute(candidate))
    {
        candidate = path::join({cwd, candidate});
    }
    candidate = path::normalize(candidate);
    return removeTrailingPathSeparator(candidate);
}

// 对位 extpath.ts:298 removeTrailingPathSeparator(candidate)。
inline QString removeTrailingPathSeparator(QString candidate)
{
    const QString sep = platform::isWindows ? path::win32.sep : path::posix.sep;
    candidate = strings::rtrim(candidate, sep);

    if (platform::isWindows)
    {
        // 特例：允许打开盘根（C:\）
        if (candidate.endsWith(QLatin1Char(':')))
        {
            candidate += sep;
        }
    }
    else
    {
        // 特例：允许打开根（/）
        if (candidate.isEmpty())
        {
            candidate = sep;
        }
    }
    return candidate;
}

// 基准 TS 有声明提升，C++ 需在使用前前置声明。
inline bool isWindowsDriveLetter(int char0);
inline bool hasDriveLetter(const QString &path, bool isWindowsOS);
inline QString removeTrailingPathSeparator(QString candidate);

// 对位 extpath.ts:319 isRootOrDriveLetter(path)。
inline bool isRootOrDriveLetter(const QString &path)
{
    const QString pathNormalized = path::normalize(path);

    if (platform::isWindows)
    {
        if (path.size() > 3)
        {
            return false;
        }
        return hasDriveLetter(pathNormalized) && (path.size() == 2 || pathNormalized.at(2) == path::win32.sep.at(0));
    }

    return pathNormalized == path::posix.sep;
}

// 对位 extpath.ts:334 hasDriveLetter(path, isWindowsOS)。
inline bool hasDriveLetter(const QString &path, bool isWindowsOS)
{
    if (isWindowsOS)
    {
        const auto codeAt = [&path](int index) {
            return index < path.size() ? static_cast<int>(path.at(index).unicode()) : -1;
        };
        return isWindowsDriveLetter(codeAt(0)) && codeAt(1) == static_cast<int>(CharCode::Colon);
    }
    return false;
}

// 对位 extpath.ts:342 getDriveLetter(path, isWindowsOS)。
inline std::optional<QString> getDriveLetter(const QString &path, bool isWindowsOS = platform::isWindows)
{
    if (hasDriveLetter(path, isWindowsOS))
    {
        return path.left(1);
    }
    return std::nullopt;
}

// 对位 extpath.ts:346 indexOfPath(path, candidate, ignoreCase?)。
inline int indexOfPath(QString path, QString candidate, std::optional<bool> ignoreCase = std::nullopt)
{
    if (candidate.size() > path.size())
    {
        return -1;
    }
    if (path == candidate)
    {
        return 0;
    }
    if (ignoreCase.value_or(false))
    {
        path = path.toLower();
        candidate = candidate.toLower();
    }
    return static_cast<int>(path.indexOf(candidate));
}

// 对位 extpath.ts:363 IPathWithLineAndColumn。
struct IPathWithLineAndColumn
{
    QString path;
    std::optional<int> line;
    std::optional<int> column;
};

// 对位 extpath.ts:369 parseLineAndColumnAware(rawPath)：拆 `FILE:LINE(:COLUMN)`。
inline IPathWithLineAndColumn parseLineAndColumnAware(const QString &rawPath)
{
    const QStringList segments = rawPath.split(QLatin1Char(':'));

    std::optional<QString> path;
    std::optional<int> line;
    std::optional<int> column;

    for (const QString &segment : segments)
    {
        const QString trimmed = segment.trimmed();
        bool ok = false;
        const double segmentAsNumber = trimmed.isEmpty() ? 0.0 : trimmed.toDouble(&ok);
        const bool isSegmentNumber = trimmed.isEmpty() || (ok && !std::isnan(segmentAsNumber));

        if (!isSegmentNumber)
        {
            // 冒号也可能是路径的一部分（如 C:\...）
            path = path ? QStringList{*path, segment}.join(QLatin1Char(':')) : segment;
        }
        else if (!line)
        {
            line = static_cast<int>(segmentAsNumber);
        }
        else if (!column)
        {
            column = static_cast<int>(segmentAsNumber);
        }
    }

    if (!path)
    {
        throw std::runtime_error("Format for `--goto` should be: `FILE:LINE(:COLUMN)`");
    }

    IPathWithLineAndColumn result;
    result.path = *path;
    result.line = line;
    // 有行号就要有列号
    result.column = column ? column : (line ? std::optional<int>(1) : std::nullopt);
    return result;
}

namespace {

const QString pathChars = QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789");
const QString windowsSafePathFirstChars = QStringLiteral("BDEFGHIJKMOQRSTUVWXYZbdefghijkmoqrstuvwxyz0123456789");

} // namespace

// 对位 extpath.ts:401 randomPath(parent?, prefix?, randomLength)。
inline QString randomPath(const std::optional<QString> &parent = std::nullopt,
                          const std::optional<QString> &prefix = std::nullopt, int randomLength = 8)
{
    QString suffix;
    for (int i = 0; i < randomLength; i++)
    {
        QString pathCharsTouse;
        if (i == 0 && platform::isWindows && !prefix && (randomLength == 3 || randomLength == 4))
        {
            // Windows 保留名（AUX/CON/PRN 等）首字母避让
            pathCharsTouse = windowsSafePathFirstChars;
        }
        else
        {
            pathCharsTouse = pathChars;
        }
        suffix += pathCharsTouse.at(QRandomGenerator::global()->bounded(pathCharsTouse.size()));
    }

    const QString randomFileName = prefix ? QStringLiteral("%1-%2").arg(*prefix, suffix) : suffix;

    if (parent)
    {
        return path::join({*parent, randomFileName});
    }
    return randomFileName;
}

} // namespace nextpilot::plotscope::foundation

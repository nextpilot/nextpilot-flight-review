// 对位基准 1.148.0 src/vs/base/common/path.ts（逐成员移植，带基准行号）。
// 基准是 nodejs v22.15.0 lib/path.js 的搬入版；本仓按同一实现搬运 win32 / posix 两套。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
// Copyright Joyent, Inc. and other Node contributors. Licensed under the MIT License.
#pragma once

#include "base/common/platform.h"
#include "base/common/process.h"

#include <QString>
#include <QStringList>

#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::foundation {
namespace path {

// 对位 path.ts:38-46 字符码常量。
inline constexpr int CHAR_UPPERCASE_A = 65;    /* A */
inline constexpr int CHAR_LOWERCASE_A = 97;    /* a */
inline constexpr int CHAR_UPPERCASE_Z = 90;    /* Z */
inline constexpr int CHAR_LOWERCASE_Z = 122;   /* z */
inline constexpr int CHAR_DOT = 46;            /* . */
inline constexpr int CHAR_FORWARD_SLASH = 47;  /* / */
inline constexpr int CHAR_BACKWARD_SLASH = 92; /* \ */
inline constexpr int CHAR_COLON = 58;          /* : */
inline constexpr int CHAR_QUESTION_MARK = 63;  /* ? */

namespace Detail {

// 对位基准的 `str.charCodeAt(i)`：越界在 JS 返回 NaN（与任何码值都不相等），
// 本仓以 -1 承载，各调用点按"不等于任何码值"的本来语义分支。
inline int charCodeAt(const QString &value, int index)
{
    return index >= 0 && index < value.size() ? value.at(index).unicode() : -1;
}

// 对位 path.ts:84 isPathSeparator(code)。
inline bool isPathSeparator(int code) { return code == CHAR_FORWARD_SLASH || code == CHAR_BACKWARD_SLASH; }

// 对位 path.ts:88 isPosixPathSeparator(code)。
inline bool isPosixPathSeparator(int code) { return code == CHAR_FORWARD_SLASH; }

// 对位 path.ts:92 isWindowsDeviceRoot(code)。
inline bool isWindowsDeviceRoot(int code)
{
    return (code >= CHAR_UPPERCASE_A && code <= CHAR_UPPERCASE_Z) ||
           (code >= CHAR_LOWERCASE_A && code <= CHAR_LOWERCASE_Z);
}

// 对位 path.ts:97 normalizeString(path, allowAboveRoot, separator, isPathSeparator)：
// 消解路径里的 . 与 .. 段。
inline QString normalizeString(const QString &path, bool allowAboveRoot, const QString &separator,
                               bool (*isPathSeparatorFn)(int))
{
    QString res;
    int lastSegmentLength = 0;
    int lastSlash = -1;
    int dots = 0;
    int code = 0;
    for (int i = 0; i <= path.size(); ++i)
    {
        if (i < path.size())
        {
            code = path.at(i).unicode();
        }
        else if (isPathSeparatorFn(code))
        {
            break;
        }
        else
        {
            code = CHAR_FORWARD_SLASH;
        }

        if (isPathSeparatorFn(code))
        {
            if (lastSlash == i - 1 || dots == 1)
            {
                // 连续分隔符或单个 . 段：跳过
            }
            else if (dots == 2)
            {
                if (res.size() < 2 || lastSegmentLength != 2 || res.at(res.size() - 1).unicode() != CHAR_DOT ||
                    res.at(res.size() - 2).unicode() != CHAR_DOT)
                {
                    if (res.size() > 2)
                    {
                        const int lastSlashIndex = res.lastIndexOf(separator);
                        if (lastSlashIndex == -1)
                        {
                            res.clear();
                            lastSegmentLength = 0;
                        }
                        else
                        {
                            res = res.left(lastSlashIndex);
                            lastSegmentLength = res.size() - 1 - res.lastIndexOf(separator);
                        }
                        lastSlash = i;
                        dots = 0;
                        continue;
                    }
                    else if (!res.isEmpty())
                    {
                        res.clear();
                        lastSegmentLength = 0;
                        lastSlash = i;
                        dots = 0;
                        continue;
                    }
                }
                if (allowAboveRoot)
                {
                    res += res.size() > 0 ? separator + QStringLiteral("..") : QStringLiteral("..");
                    lastSegmentLength = 2;
                }
            }
            else
            {
                if (res.size() > 0)
                {
                    res += separator + path.mid(lastSlash + 1, i - lastSlash - 1);
                }
                else
                {
                    res = path.mid(lastSlash + 1, i - lastSlash - 1);
                }
                lastSegmentLength = i - lastSlash - 1;
            }
            lastSlash = i;
            dots = 0;
        }
        else if (code == CHAR_DOT && dots != -1)
        {
            ++dots;
        }
        else
        {
            dots = -1;
        }
    }
    return res;
}

// 对位 path.ts:166 formatExt(ext)。
inline QString formatExt(const QString &ext)
{
    if (ext.isEmpty())
        return QString();
    return (ext.at(0) == QLatin1Char('.') ? QString() : QStringLiteral(".")) + ext;
}

} // namespace Detail

// 对位 path.ts:181 ParsedPath。
struct ParsedPath
{
    QString root;
    QString dir;
    QString base;
    QString ext;
    QString name;
};

// 对位 path.ts:189 IPath。
// 基准是接口（一组方法 + sep/delimiter 与 win32/posix 自引用）；C++ 以 std::function 字段承载
// 同名方法，两个平台对象用聚合初始化承载基准的对象字面量，字段名与次序不变。
struct IPath
{
    std::function<QString(const QString &)> normalize;
    std::function<bool(const QString &)> isAbsolute;
    std::function<QString(const std::vector<QString> &)> join;
    std::function<QString(const std::vector<QString> &)> resolve;
    std::function<QString(const QString &, const QString &)> relative;
    std::function<QString(const QString &)> dirname;
    std::function<QString(const QString &, const std::optional<QString> &)> basename;
    std::function<QString(const QString &)> extname;
    std::function<QString(const ParsedPath &)> format;
    std::function<ParsedPath(const QString &)> parse;
    std::function<QString(const QString &)> toNamespacedPath;
    QString sep;
    QString delimiter;
    const IPath *win32;
    const IPath *posix;
};

// 对位 path.ts:170 _format(sep, pathObject)。
inline QString _format(const QString &sep, const ParsedPath &pathObject)
{
    const QString dir = !pathObject.dir.isEmpty() ? pathObject.dir : pathObject.root;
    const QString base =
        !pathObject.base.isEmpty() ? pathObject.base : pathObject.name + Detail::formatExt(pathObject.ext);
    if (dir.isEmpty())
        return base;

    return dir == pathObject.root ? dir + base : dir + sep + base;
}

namespace Detail {

// 对位 path.ts:207-1133 win32 对象。基准以对象字面量声明，本仓拆成具名实现函数后聚合进 win32。
inline QString win32Resolve(const std::vector<QString> &pathSegments)
{
    QString resolvedDevice;
    QString resolvedTail;
    bool resolvedAbsolute = false;

    for (int i = static_cast<int>(pathSegments.size()) - 1; i >= -1; i--)
    {
        QString pathValue;
        if (i >= 0)
        {
            pathValue = pathSegments[static_cast<size_t>(i)];

            // 跳过空项
            if (pathValue.isEmpty())
                continue;
        }
        else if (resolvedDevice.isEmpty())
        {
            pathValue = process::cwd();
        }
        else
        {
            // Windows 有"按盘符区分工作目录"的概念：已解析出盘符但还没有绝对路径时，
            // 取该盘符的 cwd，取不到就用进程 cwd。
            pathValue = process::env().count(QStringLiteral("=") + resolvedDevice)
                            ? process::env().at(QStringLiteral("=") + resolvedDevice)
                            : process::cwd();

            // 找不到指向该盘符的 cwd 时退回盘符根
            if (pathValue.left(2).toLower() != resolvedDevice.toLower() &&
                charCodeAt(pathValue, 2) == CHAR_BACKWARD_SLASH)
            {
                pathValue = resolvedDevice + QStringLiteral("\\");
            }
        }

        const int len = pathValue.size();
        int rootEnd = 0;
        QString device;
        bool isAbsolute = false;
        const int code = charCodeAt(pathValue, 0);

        // 尝试匹配根
        if (len == 1)
        {
            if (isPathSeparator(code))
            {
                rootEnd = 1;
                isAbsolute = true;
            }
        }
        else if (isPathSeparator(code))
        {
            // 可能是 UNC 根：以分隔符开头即视为某种绝对路径
            isAbsolute = true;

            if (isPathSeparator(charCodeAt(pathValue, 1)))
            {
                int j = 2;
                int last = j;
                while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
                {
                    j++;
                }
                if (j < len && j != last)
                {
                    const QString firstPart = pathValue.mid(last, j - last);
                    last = j;
                    while (j < len && isPathSeparator(charCodeAt(pathValue, j)))
                    {
                        j++;
                    }
                    if (j < len && j != last)
                    {
                        last = j;
                        while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
                        {
                            j++;
                        }
                        if (j == len || j != last)
                        {
                            // 命中 UNC 根
                            device = QStringLiteral("\\\\") + firstPart + QStringLiteral("\\") +
                                     pathValue.mid(last, j - last);
                            rootEnd = j;
                        }
                    }
                }
            }
            else
            {
                rootEnd = 1;
            }
        }
        else if (isWindowsDeviceRoot(code) && charCodeAt(pathValue, 1) == CHAR_COLON)
        {
            // 可能是盘符根
            device = pathValue.left(2);
            rootEnd = 2;
            if (len > 2 && isPathSeparator(charCodeAt(pathValue, 2)))
            {
                isAbsolute = true;
                rootEnd = 3;
            }
        }

        if (!device.isEmpty())
        {
            if (!resolvedDevice.isEmpty())
            {
                if (device.toLower() != resolvedDevice.toLower())
                    continue;
            }
            else
            {
                resolvedDevice = device;
            }
        }

        if (resolvedAbsolute)
        {
            if (!resolvedDevice.isEmpty())
                break;
        }
        else
        {
            resolvedTail = pathValue.mid(rootEnd) + QStringLiteral("\\") + resolvedTail;
            resolvedAbsolute = isAbsolute;
            if (isAbsolute && !resolvedDevice.isEmpty())
                break;
        }
    }

    resolvedTail =
        Detail::normalizeString(resolvedTail, !resolvedAbsolute, QStringLiteral("\\"), Detail::isPathSeparator);

    const QString combined =
        resolvedAbsolute ? resolvedDevice + QStringLiteral("\\") + resolvedTail : resolvedDevice + resolvedTail;
    return combined.isEmpty() ? QStringLiteral(".") : combined;
}

inline QString win32Normalize(const QString &pathValue)
{
    const int len = pathValue.size();
    if (len == 0)
        return QStringLiteral(".");

    int rootEnd = 0;
    std::optional<QString> device;
    bool isAbsolute = false;
    const int code = charCodeAt(pathValue, 0);

    if (len == 1)
        return isPosixPathSeparator(code) ? QStringLiteral("\\") : pathValue;

    if (isPathSeparator(code))
    {
        isAbsolute = true;

        if (isPathSeparator(charCodeAt(pathValue, 1)))
        {
            int j = 2;
            int last = j;
            while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
            {
                j++;
            }
            if (j < len && j != last)
            {
                const QString firstPart = pathValue.mid(last, j - last);
                last = j;
                while (j < len && isPathSeparator(charCodeAt(pathValue, j)))
                {
                    j++;
                }
                if (j < len && j != last)
                {
                    last = j;
                    while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
                    {
                        j++;
                    }
                    if (j == len)
                    {
                        // 只有 UNC 根，没有剩余段
                        return QStringLiteral("\\\\") + firstPart + QStringLiteral("\\") + pathValue.mid(last) +
                               QStringLiteral("\\");
                    }
                    if (j != last)
                    {
                        device =
                            QStringLiteral("\\\\") + firstPart + QStringLiteral("\\") + pathValue.mid(last, j - last);
                        rootEnd = j;
                    }
                }
            }
        }
        else
        {
            rootEnd = 1;
        }
    }
    else if (isWindowsDeviceRoot(code) && charCodeAt(pathValue, 1) == CHAR_COLON)
    {
        device = pathValue.left(2);
        rootEnd = 2;
        if (len > 2 && isPathSeparator(charCodeAt(pathValue, 2)))
        {
            isAbsolute = true;
            rootEnd = 3;
        }
    }

    QString tail = rootEnd < len ? Detail::normalizeString(pathValue.mid(rootEnd), !isAbsolute, QStringLiteral("\\"),
                                                           Detail::isPathSeparator)
                                 : QString();
    if (tail.isEmpty() && !isAbsolute)
        tail = QStringLiteral(".");
    if (!tail.isEmpty() && isPathSeparator(charCodeAt(pathValue, len - 1)))
        tail += QStringLiteral("\\");

    if (!isAbsolute && !device.has_value() && pathValue.contains(QLatin1Char(':')))
    {
        // 相对路径 + 有未归到设备的冒号时，避免 tail 被 Windows 当作绝对路径（CVE-2024-36139）
        if (tail.size() >= 2 && isWindowsDeviceRoot(charCodeAt(tail, 0)) && charCodeAt(tail, 1) == CHAR_COLON)
            return QStringLiteral(".\\") + tail;

        int index = pathValue.indexOf(QLatin1Char(':'));
        do
        {
            if (index == len - 1 || isPathSeparator(charCodeAt(pathValue, index + 1)))
                return QStringLiteral(".\\") + tail;
        } while ((index = pathValue.indexOf(QLatin1Char(':'), index + 1)) != -1);
    }

    if (!device.has_value())
        return isAbsolute ? QStringLiteral("\\") + tail : tail;

    return isAbsolute ? *device + QStringLiteral("\\") + tail : *device + tail;
}

inline bool win32IsAbsolute(const QString &pathValue)
{
    const int len = pathValue.size();
    if (len == 0)
        return false;

    const int code = charCodeAt(pathValue, 0);
    return isPathSeparator(code) || (len > 2 && isWindowsDeviceRoot(code) && charCodeAt(pathValue, 1) == CHAR_COLON &&
                                     isPathSeparator(charCodeAt(pathValue, 2)));
}

inline QString win32Join(const std::vector<QString> &paths);
inline QString win32Relative(const QString &fromIn, const QString &toIn);
inline QString win32ToNamespacedPath(const QString &pathValue);
inline QString win32Dirname(const QString &pathValue);
inline QString win32Basename(const QString &pathValue, const std::optional<QString> &suffix);
inline QString win32Extname(const QString &pathValue);
inline ParsedPath win32Parse(const QString &pathValue);

inline QString win32Join(const std::vector<QString> &paths)
{
    if (paths.empty())
        return QStringLiteral(".");

    std::optional<QString> joined;
    std::optional<QString> firstPart;
    for (size_t i = 0; i < paths.size(); ++i)
    {
        const QString &arg = paths[i];
        if (!arg.isEmpty())
        {
            if (!joined.has_value())
            {
                joined = arg;
                firstPart = arg;
            }
            else
            {
                *joined += QStringLiteral("\\") + arg;
            }
        }
    }

    if (!joined.has_value())
        return QStringLiteral(".");

    // 合并结果不能以两个斜杠开头，否则 normalize 会误判成 UNC 路径；
    // 但首段确实指向 UNC 时不做替换。
    bool needsReplace = true;
    int slashCount = 0;
    if (firstPart.has_value() && isPathSeparator(charCodeAt(*firstPart, 0)))
    {
        ++slashCount;
        const int firstLen = firstPart->size();
        if (firstLen > 1 && isPathSeparator(charCodeAt(*firstPart, 1)))
        {
            ++slashCount;
            if (firstLen > 2)
            {
                if (isPathSeparator(charCodeAt(*firstPart, 2)))
                    ++slashCount;
                else
                    needsReplace = false; // 首段已是 UNC 路径
            }
        }
    }
    if (needsReplace)
    {
        while (slashCount < joined->size() && isPathSeparator(charCodeAt(*joined, slashCount)))
            slashCount++;

        if (slashCount >= 2)
            *joined = QStringLiteral("\\") + joined->mid(slashCount);
    }

    return win32Normalize(*joined);
}

inline QString win32Relative(const QString &fromIn, const QString &toIn)
{
    if (fromIn == toIn)
        return QString();

    QString fromOrig = win32Resolve({fromIn});
    QString toOrig = win32Resolve({toIn});

    if (fromOrig == toOrig)
        return QString();

    QString from = fromOrig.toLower();
    QString to = toOrig.toLower();

    if (from == to)
        return QString();

    if (fromOrig.size() != from.size() || toOrig.size() != to.size())
    {
        QStringList fromSplit = fromOrig.split(QLatin1Char('\\'));
        QStringList toSplit = toOrig.split(QLatin1Char('\\'));
        if (!fromSplit.isEmpty() && fromSplit.last().isEmpty())
            fromSplit.removeLast();
        if (!toSplit.isEmpty() && toSplit.last().isEmpty())
            toSplit.removeLast();

        const int fromLen = fromSplit.size();
        const int toLen = toSplit.size();
        const int length = fromLen < toLen ? fromLen : toLen;

        int i = 0;
        for (; i < length; i++)
        {
            if (fromSplit.at(i).toLower() != toSplit.at(i).toLower())
                break;
        }

        if (i == 0)
            return toOrig;
        if (i == length)
        {
            if (toLen > length)
                return toSplit.mid(i).join(QStringLiteral("\\"));
            if (fromLen > length)
                return QStringLiteral("..\\").repeated(fromLen - 1 - i) + QStringLiteral("..");
            return QString();
        }

        return QStringLiteral("..\\").repeated(fromLen - i) + toSplit.mid(i).join(QStringLiteral("\\"));
    }

    // 去掉前导反斜杠
    int fromStart = 0;
    while (fromStart < from.size() && from.at(fromStart).unicode() == CHAR_BACKWARD_SLASH)
        fromStart++;
    // 去掉尾部反斜杠（仅 UNC 路径会有）
    int fromEnd = from.size();
    while (fromEnd - 1 > fromStart && from.at(fromEnd - 1).unicode() == CHAR_BACKWARD_SLASH)
        fromEnd--;
    const int fromLen = fromEnd - fromStart;

    int toStart = 0;
    while (toStart < to.size() && to.at(toStart).unicode() == CHAR_BACKWARD_SLASH)
        toStart++;
    int toEnd = to.size();
    while (toEnd - 1 > toStart && to.at(toEnd - 1).unicode() == CHAR_BACKWARD_SLASH)
        toEnd--;
    const int toLen = toEnd - toStart;

    const int length = fromLen < toLen ? fromLen : toLen;
    int lastCommonSep = -1;
    int i = 0;
    for (; i < length; i++)
    {
        const int fromCode = from.at(fromStart + i).unicode();
        if (fromCode != to.at(toStart + i).unicode())
        {
            break;
        }
        else if (fromCode == CHAR_BACKWARD_SLASH)
        {
            lastCommonSep = i;
        }
    }

    // 在第一个公共分隔符之前就不一致：原样返回 to
    if (i != length)
    {
        if (lastCommonSep == -1)
            return toOrig;
    }
    else
    {
        if (toLen > length)
        {
            if (Detail::charCodeAt(to, toStart + i) == CHAR_BACKWARD_SLASH)
                return toOrig.mid(toStart + i + 1); // from 是 to 的精确父路径
            if (i == 2)
                return toOrig.mid(toStart + i); // from 是盘符根
        }
        if (fromLen > length)
        {
            if (Detail::charCodeAt(from, fromStart + i) == CHAR_BACKWARD_SLASH)
                lastCommonSep = i; // to 是 from 的精确父路径
            else if (i == 2)
                lastCommonSep = 3; // to 是盘符根
        }
        if (lastCommonSep == -1)
            lastCommonSep = 0;
    }

    QString out;
    for (i = fromStart + lastCommonSep + 1; i <= fromEnd; ++i)
    {
        if (i == fromEnd || from.at(i).unicode() == CHAR_BACKWARD_SLASH)
            out += out.isEmpty() ? QStringLiteral("..") : QStringLiteral("\\..");
    }

    toStart += lastCommonSep;

    if (!out.isEmpty())
        return out + toOrig.mid(toStart, toEnd - toStart);

    if (Detail::charCodeAt(toOrig, toStart) == CHAR_BACKWARD_SLASH)
        ++toStart;

    return toOrig.mid(toStart, toEnd - toStart);
}

inline QString win32ToNamespacedPath(const QString &pathValue)
{
    if (pathValue.isEmpty())
        return pathValue;

    const QString resolvedPath = win32Resolve({pathValue});

    if (resolvedPath.size() <= 2)
        return pathValue;

    if (resolvedPath.at(0).unicode() == CHAR_BACKWARD_SLASH)
    {
        if (resolvedPath.at(1).unicode() == CHAR_BACKWARD_SLASH)
        {
            const int code = charCodeAt(resolvedPath, 2);
            if (code != CHAR_QUESTION_MARK && code != CHAR_DOT)
                return QStringLiteral("\\\\?\\UNC\\") + resolvedPath.mid(2); // 普通 UNC 根转长 UNC
        }
    }
    else if (isWindowsDeviceRoot(resolvedPath.at(0).unicode()) && charCodeAt(resolvedPath, 1) == CHAR_COLON &&
             charCodeAt(resolvedPath, 2) == CHAR_BACKWARD_SLASH)
    {
        return QStringLiteral("\\\\?\\") + resolvedPath; // 盘符根转长 UNC
    }

    return resolvedPath;
}

inline QString win32Dirname(const QString &pathValue)
{
    const int len = pathValue.size();
    if (len == 0)
        return QStringLiteral(".");

    int rootEnd = -1;
    int offset = 0;
    const int code = charCodeAt(pathValue, 0);

    if (len == 1)
        return isPathSeparator(code) ? pathValue : QStringLiteral(".");

    if (isPathSeparator(code))
    {
        rootEnd = offset = 1;

        if (isPathSeparator(charCodeAt(pathValue, 1)))
        {
            int j = 2;
            int last = j;
            while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
            {
                j++;
            }
            if (j < len && j != last)
            {
                last = j;
                while (j < len && isPathSeparator(charCodeAt(pathValue, j)))
                {
                    j++;
                }
                if (j < len && j != last)
                {
                    last = j;
                    while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
                    {
                        j++;
                    }
                    if (j == len)
                        return pathValue; // 只有 UNC 根
                    if (j != last)
                        rootEnd = offset = j + 1; // UNC 根后带剩余，按"根 + 分隔符"处理
                }
            }
        }
    }
    else if (isWindowsDeviceRoot(code) && charCodeAt(pathValue, 1) == CHAR_COLON)
    {
        rootEnd = len > 2 && isPathSeparator(charCodeAt(pathValue, 2)) ? 3 : 2;
        offset = rootEnd;
    }

    int end = -1;
    bool matchedSlash = true;
    for (int i = len - 1; i >= offset; --i)
    {
        if (isPathSeparator(charCodeAt(pathValue, i)))
        {
            if (!matchedSlash)
            {
                end = i;
                break;
            }
        }
        else
        {
            matchedSlash = false;
        }
    }

    if (end == -1)
    {
        if (rootEnd == -1)
            return QStringLiteral(".");
        end = rootEnd;
    }
    return pathValue.left(end);
}

inline QString win32Basename(const QString &pathValue, const std::optional<QString> &suffix)
{
    int start = 0;
    int end = -1;
    bool matchedSlash = true;
    int i;

    // 先跳过盘符前缀，避免把后面的分隔符误当成多余的尾部只有一个的分隔符
    if (pathValue.size() >= 2 && isWindowsDeviceRoot(charCodeAt(pathValue, 0)) &&
        charCodeAt(pathValue, 1) == CHAR_COLON)
    {
        start = 2;
    }

    if (suffix.has_value() && !suffix->isEmpty() && suffix->size() <= pathValue.size())
    {
        if (*suffix == pathValue)
            return QString();

        int extIdx = suffix->size() - 1;
        int firstNonSlashEnd = -1;
        for (i = pathValue.size() - 1; i >= start; --i)
        {
            const int code = pathValue.at(i).unicode();
            if (isPathSeparator(code))
            {
                if (!matchedSlash)
                {
                    start = i + 1;
                    break;
                }
            }
            else
            {
                if (firstNonSlashEnd == -1)
                {
                    matchedSlash = false;
                    firstNonSlashEnd = i + 1;
                }
                if (extIdx >= 0)
                {
                    if (code == suffix->at(extIdx).unicode())
                    {
                        if (--extIdx == -1)
                            end = i; // 后缀匹配完，此处是组件末尾
                    }
                    else
                    {
                        extIdx = -1; // 后缀不匹配，结果就是整个组件
                        end = firstNonSlashEnd;
                    }
                }
            }
        }

        if (start == end)
            end = firstNonSlashEnd;
        else if (end == -1)
            end = pathValue.size();
        return pathValue.mid(start, end - start);
    }

    for (i = pathValue.size() - 1; i >= start; --i)
    {
        if (isPathSeparator(charCodeAt(pathValue, i)))
        {
            if (!matchedSlash)
            {
                start = i + 1;
                break;
            }
        }
        else if (end == -1)
        {
            matchedSlash = false;
            end = i + 1;
        }
    }

    if (end == -1)
        return QString();
    return pathValue.mid(start, end - start);
}

inline QString win32Extname(const QString &pathValue)
{
    int start = 0;
    int startDot = -1;
    int startPart = 0;
    int end = -1;
    bool matchedSlash = true;
    int preDotState = 0;

    if (pathValue.size() >= 2 && charCodeAt(pathValue, 1) == CHAR_COLON &&
        isWindowsDeviceRoot(charCodeAt(pathValue, 0)))
    {
        start = startPart = 2;
    }

    for (int i = pathValue.size() - 1; i >= start; --i)
    {
        const int code = pathValue.at(i).unicode();
        if (isPathSeparator(code))
        {
            if (!matchedSlash)
            {
                startPart = i + 1;
                break;
            }
            continue;
        }
        if (end == -1)
        {
            matchedSlash = false;
            end = i + 1;
        }
        if (code == CHAR_DOT)
        {
            if (startDot == -1)
                startDot = i;
            else if (preDotState != 1)
                preDotState = 1;
        }
        else if (startDot != -1)
        {
            preDotState = -1;
        }
    }

    if (startDot == -1 || end == -1 || preDotState == 0 ||
        (preDotState == 1 && startDot == end - 1 && startDot == startPart + 1))
    {
        return QString();
    }
    return pathValue.mid(startDot, end - startDot);
}

inline ParsedPath win32Parse(const QString &pathValue)
{
    ParsedPath ret;
    if (pathValue.isEmpty())
        return ret;

    const int len = pathValue.size();
    int rootEnd = 0;
    int code = charCodeAt(pathValue, 0);

    if (len == 1)
    {
        if (isPathSeparator(code))
        {
            ret.root = ret.dir = pathValue;
            return ret;
        }
        ret.base = ret.name = pathValue;
        return ret;
    }

    if (isPathSeparator(code))
    {
        rootEnd = 1;
        if (isPathSeparator(charCodeAt(pathValue, 1)))
        {
            int j = 2;
            int last = j;
            while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
            {
                j++;
            }
            if (j < len && j != last)
            {
                last = j;
                while (j < len && isPathSeparator(charCodeAt(pathValue, j)))
                {
                    j++;
                }
                if (j < len && j != last)
                {
                    last = j;
                    while (j < len && !isPathSeparator(charCodeAt(pathValue, j)))
                    {
                        j++;
                    }
                    if (j == len)
                        rootEnd = j;
                    else if (j != last)
                        rootEnd = j + 1;
                }
            }
        }
    }
    else if (isWindowsDeviceRoot(code) && charCodeAt(pathValue, 1) == CHAR_COLON)
    {
        if (len <= 2)
        {
            ret.root = ret.dir = pathValue;
            return ret;
        }
        rootEnd = 2;
        if (isPathSeparator(charCodeAt(pathValue, 2)))
        {
            if (len == 3)
            {
                ret.root = ret.dir = pathValue;
                return ret;
            }
            rootEnd = 3;
        }
    }
    if (rootEnd > 0)
        ret.root = pathValue.left(rootEnd);

    int startDot = -1;
    int startPart = rootEnd;
    int end = -1;
    bool matchedSlash = true;
    int i = pathValue.size() - 1;
    int preDotState = 0;

    for (; i >= rootEnd; --i)
    {
        code = pathValue.at(i).unicode();
        if (isPathSeparator(code))
        {
            if (!matchedSlash)
            {
                startPart = i + 1;
                break;
            }
            continue;
        }
        if (end == -1)
        {
            matchedSlash = false;
            end = i + 1;
        }
        if (code == CHAR_DOT)
        {
            if (startDot == -1)
                startDot = i;
            else if (preDotState != 1)
                preDotState = 1;
        }
        else if (startDot != -1)
        {
            preDotState = -1;
        }
    }

    if (end != -1)
    {
        if (startDot == -1 || preDotState == 0 ||
            (preDotState == 1 && startDot == end - 1 && startDot == startPart + 1))
        {
            ret.base = ret.name = pathValue.mid(startPart, end - startPart);
        }
        else
        {
            ret.name = pathValue.mid(startPart, startDot - startPart);
            ret.base = pathValue.mid(startPart, end - startPart);
            ret.ext = pathValue.mid(startDot, end - startDot);
        }
    }

    if (startPart > 0 && startPart != rootEnd)
        ret.dir = pathValue.left(startPart - 1);
    else
        ret.dir = ret.root;

    return ret;
}

} // namespace Detail

// 对位 path.ts:207 win32。
inline IPath win32 = [] {
    IPath result;
    result.normalize = [](const QString &pathValue) { return Detail::win32Normalize(pathValue); };
    result.isAbsolute = [](const QString &pathValue) { return Detail::win32IsAbsolute(pathValue); };
    result.join = [](const std::vector<QString> &paths) { return Detail::win32Join(paths); };
    result.resolve = [](const std::vector<QString> &pathSegments) { return Detail::win32Resolve(pathSegments); };
    result.relative = [](const QString &from, const QString &to) { return Detail::win32Relative(from, to); };
    result.dirname = [](const QString &pathValue) { return Detail::win32Dirname(pathValue); };
    result.basename = [](const QString &pathValue, const std::optional<QString> &suffix) {
        return Detail::win32Basename(pathValue, suffix);
    };
    result.extname = [](const QString &pathValue) { return Detail::win32Extname(pathValue); };
    result.format = [](const ParsedPath &pathObject) { return _format(QStringLiteral("\\"), pathObject); };
    result.parse = [](const QString &pathValue) { return Detail::win32Parse(pathValue); };
    result.toNamespacedPath = [](const QString &pathValue) { return Detail::win32ToNamespacedPath(pathValue); };
    result.sep = QStringLiteral("\\");
    result.delimiter = QStringLiteral(";");
    result.win32 = nullptr;
    result.posix = nullptr;
    return result;
}();

namespace Detail {

// 对位 path.ts:1135 posixCwd：win32 上把反斜杠换成斜杠并截掉盘符。
inline QString posixCwd()
{
    if (platform::isWindows)
    {
        QString cwd = process::cwd();
        cwd.replace(QLatin1Char('\\'), QLatin1Char('/'));
        return cwd.mid(cwd.indexOf(QLatin1Char('/')));
    }
    return process::cwd();
}

inline QString posixResolve(const std::vector<QString> &pathSegments)
{
    QString resolvedPath;
    bool resolvedAbsolute = false;

    for (int i = static_cast<int>(pathSegments.size()) - 1; i >= 0 && !resolvedAbsolute; i--)
    {
        const QString &pathValue = pathSegments[static_cast<size_t>(i)];

        if (pathValue.isEmpty())
            continue;

        resolvedPath = pathValue + QStringLiteral("/") + resolvedPath;
        resolvedAbsolute = pathValue.at(0).unicode() == CHAR_FORWARD_SLASH;
    }

    if (!resolvedAbsolute)
    {
        const QString cwd = posixCwd();
        resolvedPath = cwd + QStringLiteral("/") + resolvedPath;
        resolvedAbsolute = charCodeAt(cwd, 0) == CHAR_FORWARD_SLASH;
    }

    resolvedPath =
        Detail::normalizeString(resolvedPath, !resolvedAbsolute, QStringLiteral("/"), Detail::isPosixPathSeparator);

    if (resolvedAbsolute)
        return QStringLiteral("/") + resolvedPath;
    return resolvedPath.size() > 0 ? resolvedPath : QStringLiteral(".");
}

inline QString posixNormalize(const QString &pathIn)
{
    if (pathIn.size() == 0)
        return QStringLiteral(".");

    const bool isAbsolute = pathIn.at(0).unicode() == CHAR_FORWARD_SLASH;
    const bool trailingSeparator = pathIn.at(pathIn.size() - 1).unicode() == CHAR_FORWARD_SLASH;

    QString pathValue = Detail::normalizeString(pathIn, !isAbsolute, QStringLiteral("/"), Detail::isPosixPathSeparator);

    if (pathValue.size() == 0)
    {
        if (isAbsolute)
            return QStringLiteral("/");
        return trailingSeparator ? QStringLiteral("./") : QStringLiteral(".");
    }
    if (trailingSeparator)
        pathValue += QStringLiteral("/");

    return isAbsolute ? QStringLiteral("/") + pathValue : pathValue;
}

inline bool posixIsAbsolute(const QString &pathValue)
{
    return pathValue.size() > 0 && pathValue.at(0).unicode() == CHAR_FORWARD_SLASH;
}

inline QString posixJoin(const std::vector<QString> &paths)
{
    if (paths.empty())
        return QStringLiteral(".");

    std::vector<QString> parts;
    for (const QString &arg : paths)
    {
        if (!arg.isEmpty())
            parts.push_back(arg);
    }

    if (parts.empty())
        return QStringLiteral(".");

    QString joined;
    for (size_t i = 0; i < parts.size(); ++i)
    {
        if (i > 0)
            joined += QLatin1Char('/');
        joined += parts[i];
    }
    return posixNormalize(joined);
}

inline QString posixRelative(const QString &fromIn, const QString &toIn)
{
    if (fromIn == toIn)
        return QString();

    const QString from = posixResolve({fromIn});
    const QString to = posixResolve({toIn});

    if (from == to)
        return QString();

    const int fromStart = 1;
    const int fromEnd = from.size();
    const int fromLen = fromEnd - fromStart;
    const int toStart = 1;
    const int toLen = to.size() - toStart;

    const int length = fromLen < toLen ? fromLen : toLen;
    int lastCommonSep = -1;
    int i = 0;
    for (; i < length; i++)
    {
        const int fromCode = from.at(fromStart + i).unicode();
        if (fromCode != to.at(toStart + i).unicode())
        {
            break;
        }
        else if (fromCode == CHAR_FORWARD_SLASH)
        {
            lastCommonSep = i;
        }
    }
    if (i == length)
    {
        if (toLen > length)
        {
            if (Detail::charCodeAt(to, toStart + i) == CHAR_FORWARD_SLASH)
                return to.mid(toStart + i + 1); // from 是 to 的精确父路径
            if (i == 0)
                return to.mid(toStart + i); // from 是根
        }
        else if (fromLen > length)
        {
            if (Detail::charCodeAt(from, fromStart + i) == CHAR_FORWARD_SLASH)
                lastCommonSep = i; // to 是 from 的精确父路径
            else if (i == 0)
                lastCommonSep = 0; // to 是根
        }
    }

    QString out;
    for (i = fromStart + lastCommonSep + 1; i <= fromEnd; ++i)
    {
        if (i == fromEnd || from.at(i).unicode() == CHAR_FORWARD_SLASH)
            out += out.isEmpty() ? QStringLiteral("..") : QStringLiteral("/..");
    }

    return out + to.mid(toStart + lastCommonSep);
}

inline QString posixDirname(const QString &pathValue)
{
    if (pathValue.size() == 0)
        return QStringLiteral(".");

    const bool hasRoot = pathValue.at(0).unicode() == CHAR_FORWARD_SLASH;
    int end = -1;
    bool matchedSlash = true;
    for (int i = pathValue.size() - 1; i >= 1; --i)
    {
        if (pathValue.at(i).unicode() == CHAR_FORWARD_SLASH)
        {
            if (!matchedSlash)
            {
                end = i;
                break;
            }
        }
        else
        {
            matchedSlash = false;
        }
    }

    if (end == -1)
        return hasRoot ? QStringLiteral("/") : QStringLiteral(".");
    if (hasRoot && end == 1)
        return QStringLiteral("//");
    return pathValue.left(end);
}

inline QString posixBasename(const QString &pathValue, const std::optional<QString> &suffix)
{
    int start = 0;
    int end = -1;
    bool matchedSlash = true;
    int i;

    if (suffix.has_value() && !suffix->isEmpty() && suffix->size() <= pathValue.size())
    {
        if (*suffix == pathValue)
            return QString();

        int extIdx = suffix->size() - 1;
        int firstNonSlashEnd = -1;
        for (i = pathValue.size() - 1; i >= 0; --i)
        {
            const int code = pathValue.at(i).unicode();
            if (code == CHAR_FORWARD_SLASH)
            {
                if (!matchedSlash)
                {
                    start = i + 1;
                    break;
                }
            }
            else
            {
                if (firstNonSlashEnd == -1)
                {
                    matchedSlash = false;
                    firstNonSlashEnd = i + 1;
                }
                if (extIdx >= 0)
                {
                    if (code == suffix->at(extIdx).unicode())
                    {
                        if (--extIdx == -1)
                            end = i;
                    }
                    else
                    {
                        extIdx = -1;
                        end = firstNonSlashEnd;
                    }
                }
            }
        }

        if (start == end)
            end = firstNonSlashEnd;
        else if (end == -1)
            end = pathValue.size();
        return pathValue.mid(start, end - start);
    }

    for (i = pathValue.size() - 1; i >= 0; --i)
    {
        if (pathValue.at(i).unicode() == CHAR_FORWARD_SLASH)
        {
            if (!matchedSlash)
            {
                start = i + 1;
                break;
            }
        }
        else if (end == -1)
        {
            matchedSlash = false;
            end = i + 1;
        }
    }

    if (end == -1)
        return QString();
    return pathValue.mid(start, end - start);
}

inline QString posixExtname(const QString &pathValue)
{
    int startDot = -1;
    int startPart = 0;
    int end = -1;
    bool matchedSlash = true;
    int preDotState = 0;

    for (int i = pathValue.size() - 1; i >= 0; --i)
    {
        const QChar ch = pathValue.at(i);
        if (ch == QLatin1Char('/'))
        {
            if (!matchedSlash)
            {
                startPart = i + 1;
                break;
            }
            continue;
        }
        if (end == -1)
        {
            matchedSlash = false;
            end = i + 1;
        }
        if (ch == QLatin1Char('.'))
        {
            if (startDot == -1)
                startDot = i;
            else if (preDotState != 1)
                preDotState = 1;
        }
        else if (startDot != -1)
        {
            preDotState = -1;
        }
    }

    if (startDot == -1 || end == -1 || preDotState == 0 ||
        (preDotState == 1 && startDot == end - 1 && startDot == startPart + 1))
    {
        return QString();
    }
    return pathValue.mid(startDot, end - startDot);
}

inline ParsedPath posixParse(const QString &pathValue)
{
    ParsedPath ret;
    if (pathValue.size() == 0)
        return ret;

    const bool isAbsolute = pathValue.at(0).unicode() == CHAR_FORWARD_SLASH;
    int from;
    if (isAbsolute)
    {
        ret.root = QStringLiteral("/");
        from = 1;
    }
    else
    {
        from = 0;
    }

    int startDot = -1;
    int startPart = 0;
    int end = -1;
    bool matchedSlash = true;
    int i = pathValue.size() - 1;
    int preDotState = 0;

    for (; i >= from; --i)
    {
        const int code = pathValue.at(i).unicode();
        if (code == CHAR_FORWARD_SLASH)
        {
            if (!matchedSlash)
            {
                startPart = i + 1;
                break;
            }
            continue;
        }
        if (end == -1)
        {
            matchedSlash = false;
            end = i + 1;
        }
        if (code == CHAR_DOT)
        {
            if (startDot == -1)
                startDot = i;
            else if (preDotState != 1)
                preDotState = 1;
        }
        else if (startDot != -1)
        {
            preDotState = -1;
        }
    }

    if (end != -1)
    {
        const int nameStart = startPart == 0 && isAbsolute ? 1 : startPart;
        if (startDot == -1 || preDotState == 0 ||
            (preDotState == 1 && startDot == end - 1 && startDot == startPart + 1))
        {
            ret.base = ret.name = pathValue.mid(nameStart, end - nameStart);
        }
        else
        {
            ret.name = pathValue.mid(nameStart, startDot - nameStart);
            ret.base = pathValue.mid(nameStart, end - nameStart);
            ret.ext = pathValue.mid(startDot, end - startDot);
        }
    }

    if (startPart > 0)
        ret.dir = pathValue.left(startPart - 1);
    else if (isAbsolute)
        ret.dir = QStringLiteral("/");

    return ret;
}

} // namespace Detail

// 对位 path.ts:1150 posix。
inline IPath posix = [] {
    IPath result;
    result.normalize = [](const QString &pathValue) { return Detail::posixNormalize(pathValue); };
    result.isAbsolute = [](const QString &pathValue) { return Detail::posixIsAbsolute(pathValue); };
    result.join = [](const std::vector<QString> &paths) { return Detail::posixJoin(paths); };
    result.resolve = [](const std::vector<QString> &pathSegments) { return Detail::posixResolve(pathSegments); };
    result.relative = [](const QString &from, const QString &to) { return Detail::posixRelative(from, to); };
    result.dirname = [](const QString &pathValue) { return Detail::posixDirname(pathValue); };
    result.basename = [](const QString &pathValue, const std::optional<QString> &suffix) {
        return Detail::posixBasename(pathValue, suffix);
    };
    result.extname = [](const QString &pathValue) { return Detail::posixExtname(pathValue); };
    result.format = [](const ParsedPath &pathObject) { return _format(QStringLiteral("/"), pathObject); };
    result.parse = [](const QString &pathValue) { return Detail::posixParse(pathValue); };
    result.toNamespacedPath = [](const QString &pathValue) { return pathValue; }; // posix 下原样返回
    result.sep = QStringLiteral("/");
    result.delimiter = QStringLiteral(":");
    result.win32 = nullptr;
    result.posix = nullptr;

    // 对位 path.ts:1574 posix.win32 = win32.win32 = win32; posix.posix = win32.posix = posix。
    win32.win32 = &win32;
    win32.posix = &posix;
    result.win32 = &win32;
    result.posix = &posix;
    return result;
}();

// 对位 path.ts:1577-1589 平台分派导出：按 win32 / posix 二选一。
// 基准是常量绑定，C++ 以平台常量选择实现，调用面为自由函数。
inline QString normalize(const QString &pathValue)
{
    return (platform::isWindows ? win32.normalize : posix.normalize)(pathValue);
}

inline bool isAbsolute(const QString &pathValue)
{
    return (platform::isWindows ? win32.isAbsolute : posix.isAbsolute)(pathValue);
}

inline QString join(const std::vector<QString> &paths)
{
    return (platform::isWindows ? win32.join : posix.join)(paths);
}

inline QString resolve(const std::vector<QString> &pathSegments)
{
    return (platform::isWindows ? win32.resolve : posix.resolve)(pathSegments);
}

inline QString relative(const QString &from, const QString &to)
{
    return (platform::isWindows ? win32.relative : posix.relative)(from, to);
}

inline QString dirname(const QString &pathValue)
{
    return (platform::isWindows ? win32.dirname : posix.dirname)(pathValue);
}

inline QString basename(const QString &pathValue, const std::optional<QString> &suffix = std::nullopt)
{
    return (platform::isWindows ? win32.basename : posix.basename)(pathValue, suffix);
}

inline QString extname(const QString &pathValue)
{
    return (platform::isWindows ? win32.extname : posix.extname)(pathValue);
}

inline QString format(const ParsedPath &pathObject)
{
    return (platform::isWindows ? win32.format : posix.format)(pathObject);
}

inline ParsedPath parse(const QString &pathValue)
{
    return (platform::isWindows ? win32.parse : posix.parse)(pathValue);
}

inline QString toNamespacedPath(const QString &pathValue)
{
    return (platform::isWindows ? win32.toNamespacedPath : posix.toNamespacedPath)(pathValue);
}

// 对位 path.ts:1588 sep / :1589 delimiter：平台路径分隔符与路径列表分隔符。
inline const QString sep = platform::isWindows ? QStringLiteral("\\") : QStringLiteral("/");
inline const QString delimiter = platform::isWindows ? QStringLiteral(";") : QStringLiteral(":");

} // namespace path
} // namespace nextpilot::plotscope::foundation

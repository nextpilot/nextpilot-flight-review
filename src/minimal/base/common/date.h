#pragma once

// 对位 VSCode `src/vs/base/common/date.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `getExpirationTime`（:23）、`isExpired`（:30）、`getRemainingTimeInSeconds`（:37）、
// `fromNow`（:50）、`fromNowByDay`（:189）、`getDurationString`（:224）、`toLocalISOString`（:257）
// 与 `safeIntl`（:266）。
//
// 语言映射：
//   - `number | Date` → 毫秒时间戳 `double`（基准内部一律折算成 `getTime()`）；`Date.now()` →
//     `QDateTime::currentMSecsSinceEpoch()`；`new Date()` 的本地零点语义 → `QDateTime` 的本地时间运算。
//   - `localize(key, 'Text {0} …', value)` 无本地化资源层，按仓库惯例取英文原文并以 `QString::arg` 填充。
//   - `number | undefined` → `std::optional`；`Math.round` → `qRound`，`Math.ceil` → `qCeil`。
//   - `safeIntl` 的 `Intl.DateTimeFormat` / `Intl.Collator` / `Intl.Segmenter` / `Intl.Locale` /
//     `Intl.NumberFormat` 依赖 ECMA-402 国际化运行时：Qt 只有 `QLocale`（格式化）与 `QCollator`（排序），
//     没有与 `Intl.Segmenter` / `Intl.Locale` 对应的分段器与语言标签解析器，故该对象整体不承载，
//     使用方按 `QLocale` / `QCollator` 直接取用。

#include "base/common/lazy.h"
#include "base/common/platform.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QTime>

#include <cmath>
#include <optional>

namespace nextpilot::plotscope::base {

namespace {

// 对位 date.ts:9-14 的时间单位常量（秒）。
constexpr int minute = 60;
constexpr int hour = minute * 60;
constexpr int day = hour * 24;
constexpr int week = day * 7;
constexpr int month = day * 30;
constexpr int year = day * 365;

} // namespace

// 对位 date.ts:20 getExpirationTime(expiresIn, now)：把相对寿命（秒）折算成绝对过期时间。
inline std::optional<double> getExpirationTime(const std::optional<double> &expiresIn,
                                               double now = static_cast<double>(QDateTime::currentMSecsSinceEpoch()))
{
    if (!expiresIn)
    {
        return std::nullopt;
    }
    return now + *expiresIn * 1000;
}

// 对位 date.ts:27 isExpired(expiresAt, now)：已知过期时间是否已过。
inline bool isExpired(const std::optional<double> &expiresAt,
                      double now = static_cast<double>(QDateTime::currentMSecsSinceEpoch()))
{
    return expiresAt.has_value() && *expiresAt <= now;
}

// 对位 date.ts:34 getRemainingTimeInSeconds(expiresAt, now)：向上取整的剩余整秒，非正数即 undefined。
inline std::optional<int>
getRemainingTimeInSeconds(const std::optional<double> &expiresAt,
                          double now = static_cast<double>(QDateTime::currentMSecsSinceEpoch()))
{
    if (!expiresAt)
    {
        return std::nullopt;
    }
    const int remaining = static_cast<int>(std::ceil((*expiresAt - now) / 1000));
    return remaining > 0 ? std::optional<int>(remaining) : std::nullopt;
}

// 对位 date.ts:50 fromNow(date, appendAgoLabel?, useFullTimeWords?, disallowNow?)：本地化的相对时间差。
inline QString fromNow(double date, bool appendAgoLabel = false, bool useFullTimeWords = false,
                       bool disallowNow = false);

// 对位 date.ts:50 fromNow 的定义。
inline QString fromNow(double date, bool appendAgoLabel, bool useFullTimeWords, bool disallowNow)
{
    // 单复数 + 是否带 ago + 是否用全词：基准在各分支里内联同一套四选一，C++ 收成局部 lambda（不新增具名函数）。
    const auto label = [](int value, bool appendAgoLabel, bool useFullTimeWords, const QString &singularAgoFull,
                          const QString &pluralAgoFull, const QString &singularAgo, const QString &pluralAgo,
                          const QString &singularFull, const QString &pluralFull, const QString &singular,
                          const QString &plural) {
        if (appendAgoLabel)
        {
            if (value == 1)
            {
                return (useFullTimeWords ? singularAgoFull : singularAgo).arg(value);
            }
            return (useFullTimeWords ? pluralAgoFull : pluralAgo).arg(value);
        }
        if (value == 1)
        {
            return (useFullTimeWords ? singularFull : singular).arg(value);
        }
        return (useFullTimeWords ? pluralFull : plural).arg(value);
    };

    const double seconds = qRound((static_cast<double>(QDateTime::currentMSecsSinceEpoch()) - date) / 1000);
    if (seconds < -30)
    {
        return QStringLiteral("in %1").arg(
            fromNow(static_cast<double>(QDateTime::currentMSecsSinceEpoch()) + seconds * 1000, false, useFullTimeWords,
                    disallowNow));
    }

    if (!disallowNow && seconds < 30)
    {
        return QStringLiteral("now");
    }

    if (seconds < minute)
    {
        return label(static_cast<int>(seconds), appendAgoLabel, useFullTimeWords, QStringLiteral("%1 second ago"),
                     QStringLiteral("%1 seconds ago"), QStringLiteral("%1 sec ago"), QStringLiteral("%1 secs ago"),
                     QStringLiteral("%1 second"), QStringLiteral("%1 seconds"), QStringLiteral("%1 sec"),
                     QStringLiteral("%1 secs"));
    }

    if (seconds < hour)
    {
        const int value = qRound(seconds / minute);
        return label(value, appendAgoLabel, useFullTimeWords, QStringLiteral("%1 minute ago"),
                     QStringLiteral("%1 minutes ago"), QStringLiteral("%1 min ago"), QStringLiteral("%1 mins ago"),
                     QStringLiteral("%1 minute"), QStringLiteral("%1 minutes"), QStringLiteral("%1 min"),
                     QStringLiteral("%1 mins"));
    }

    if (seconds < day)
    {
        const int value = qRound(seconds / hour);
        return label(value, appendAgoLabel, useFullTimeWords, QStringLiteral("%1 hour ago"),
                     QStringLiteral("%1 hours ago"), QStringLiteral("%1 hr ago"), QStringLiteral("%1 hrs ago"),
                     QStringLiteral("%1 hour"), QStringLiteral("%1 hours"), QStringLiteral("%1 hr"),
                     QStringLiteral("%1 hrs"));
    }

    if (seconds < week)
    {
        const int value = qRound(seconds / day);
        if (appendAgoLabel)
        {
            return value == 1 ? QStringLiteral("%1 day ago").arg(value) : QStringLiteral("%1 days ago").arg(value);
        }
        return value == 1 ? QStringLiteral("%1 day").arg(value) : QStringLiteral("%1 days").arg(value);
    }

    if (seconds < month)
    {
        const int value = qRound(seconds / week);
        return label(value, appendAgoLabel, useFullTimeWords, QStringLiteral("%1 week ago"),
                     QStringLiteral("%1 weeks ago"), QStringLiteral("%1 wk ago"), QStringLiteral("%1 wks ago"),
                     QStringLiteral("%1 week"), QStringLiteral("%1 weeks"), QStringLiteral("%1 wk"),
                     QStringLiteral("%1 wks"));
    }

    if (seconds < year)
    {
        const int value = qRound(seconds / month);
        return label(value, appendAgoLabel, useFullTimeWords, QStringLiteral("%1 month ago"),
                     QStringLiteral("%1 months ago"), QStringLiteral("%1 mo ago"), QStringLiteral("%1 mos ago"),
                     QStringLiteral("%1 month"), QStringLiteral("%1 months"), QStringLiteral("%1 mo"),
                     QStringLiteral("%1 mos"));
    }

    const int value = qRound(seconds / year);
    return label(value, appendAgoLabel, useFullTimeWords, QStringLiteral("%1 year ago"), QStringLiteral("%1 years ago"),
                 QStringLiteral("%1 yr ago"), QStringLiteral("%1 yrs ago"), QStringLiteral("%1 year"),
                 QStringLiteral("%1 years"), QStringLiteral("%1 yr"), QStringLiteral("%1 yrs"));
}

// 对位 date.ts:233 fromNowByDay(date, appendAgoLabel?, useFullTimeWords?)：先按“今天/昨天”判定。
inline QString fromNowByDay(double date, bool appendAgoLabel = false, bool useFullTimeWords = false)
{
    const QDateTime todayMidnight(QDate::currentDate(), QTime(0, 0));
    const QDateTime yesterdayMidnight = todayMidnight.addDays(-1);

    if (date > static_cast<double>(todayMidnight.toMSecsSinceEpoch()))
    {
        return QStringLiteral("Today");
    }

    if (date > static_cast<double>(yesterdayMidnight.toMSecsSinceEpoch()))
    {
        return QStringLiteral("Yesterday");
    }

    return fromNow(date, appendAgoLabel, useFullTimeWords);
}

// 对位 date.ts:260 getDurationString(ms, useFullTimeWords?)：可读时长（有损精度，如 "40ms" / "3.04s"）。
inline QString getDurationString(double ms, bool useFullTimeWords = false)
{
    const double seconds = std::abs(ms / 1000);
    if (seconds < 1)
    {
        return useFullTimeWords ? QStringLiteral("%1 milliseconds").arg(ms) : QStringLiteral("%1ms").arg(ms);
    }
    if (seconds < minute)
    {
        return useFullTimeWords ? QStringLiteral("%1 seconds").arg(qRound(ms) / 1000.0)
                                : QStringLiteral("%1s").arg(qRound(ms) / 1000.0);
    }
    if (seconds < hour)
    {
        return useFullTimeWords ? QStringLiteral("%1 minutes").arg(qRound(ms / (1000 * minute)))
                                : QStringLiteral("%1 mins").arg(qRound(ms / (1000 * minute)));
    }
    if (seconds < day)
    {
        return useFullTimeWords ? QStringLiteral("%1 hours").arg(qRound(ms / (1000 * hour)))
                                : QStringLiteral("%1 hrs").arg(qRound(ms / (1000 * hour)));
    }
    return QStringLiteral("%1 days").arg(qRound(ms / (1000 * day)));
}

// 对位 date.ts:285 toLocalISOString(date)：本地时间的 ISO 形态（保留 3 位毫秒，带 Z 后缀与基准一致）。
inline QString toLocalISOString(const QDateTime &date)
{
    const auto pad = [](int value, int width) {
        return QString::number(value).rightJustified(width, QLatin1Char('0'));
    };
    return QString::number(date.date().year()) + QLatin1Char('-') + pad(date.date().month(), 2) + QLatin1Char('-') +
           pad(date.date().day(), 2) + QLatin1Char('T') + pad(date.time().hour(), 2) + QLatin1Char(':') +
           pad(date.time().minute(), 2) + QLatin1Char(':') + pad(date.time().second(), 2) + QLatin1Char('.') +
           QString::number(date.time().msec() / 1000.0, 'f', 3).mid(2, 3) + QLatin1Char('Z');
}

} // namespace nextpilot::plotscope::base

// 对位基准 1.148.0 src/vs/editor/common/core/edits/stringEdit.ts（逐字移植，方法面全量）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/strings.h"

#include "editor/common/core/edits/edit.h"
#include "editor/common/core/ranges/offsetRange.h"
#include "editor/common/core/text/abstractText.h"

#include <QString>
#include <QRegularExpression>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 ISerializedStringReplacement / AnnotatedStringEdit 前向声明：基准引用先于定义。
struct ISerializedStringReplacement;
template <typename T> class AnnotatedStringEdit;
template <typename T> class AnnotatedStringReplacement;

// 对位 IEditData<T>（stringEdit.ts:493）：可拼接数据的接口（装饰注解需实现）。
// clang-format off
template <typename T>
class IEditData
// clang-format on
{
public:
    virtual ~IEditData() = default;
    // 对位 join(other): T | undefined（:494）：拼adjacent 数据，不可拼返回 nullopt。
    virtual std::optional<T> join(const T &other) const = 0;
};

// 对位 BaseStringEdit<T, TEdit>（stringEdit.ts:13）extends BaseEdit → CRTP 两层承载。
// 载体差异：非模板成员引用 StringEdit/StringReplacement（基准后置定义）→
// 函数体集中定义在文件尾（类内保留声明），与基准同序。
// clang-format off
template <typename TReplacement, typename Derived>
class BaseStringEdit : public BaseEdit<TReplacement, Derived>
// clang-format on
{
public:
    using Base = BaseEdit<TReplacement, Derived>;
    using Base::_createNew;
    using Base::Base;
    using Base::normalize;
    using Base::replacements;

    // 对位 get TReplacement（stringEdit.ts:14）：属性化类型探针，C++ 不承载（静态类型无意义）。

    // 对位 static composeOrUndefined<T extends BaseStringEdit>(edits)（stringEdit.ts:18）。
    // 载体差异：TS 泛型顶层静态 → C++ 以模板静态成员承载，空序列返回 nullopt（基准 undefined）。
    template <typename TEditT> static std::optional<TEditT> composeOrUndefinedT(const std::vector<TEditT> &edits)
    {
        if (edits.empty())
        {
            return std::nullopt;
        }
        TEditT result = edits[0];
        for (size_t i = 1; i < edits.size(); i++)
        {
            result = result.compose(edits[i]);
        }
        return result;
    }

    /**
     * 对位 static trySwap(e1, e2)（stringEdit.ts:34）：
     * r := trySwap(e1, e2); e1.compose(e2) === r.e1.compose(r.e2)
     */
    static std::optional<std::pair<StringEdit, StringEdit>> trySwap(const BaseStringEdit &e1, const BaseStringEdit &e2);

    // 对位 apply(base)（stringEdit.ts:50）。
    QString apply(const QString &base) const
    {
        QString resultText;
        int pos = 0;
        for (const TReplacement &edit : replacements)
        {
            resultText += base.mid(pos, edit.replaceRange.start - pos);
            resultText += edit.newText;
            pos = edit.replaceRange.endExclusive;
        }
        resultText += base.mid(pos);
        return resultText;
    }

    /**
     * 对位 inverseOnSlice(getOriginalSlice)（stringEdit.ts:66）：Creates an edit that reverts this edit.
     */
    StringEdit inverseOnSlice(const std::function<QString(int start, int endEx)> &getOriginalSlice) const;

    /**
     * 对位 inverse(original)（stringEdit.ts:82）：Creates an edit that reverts this edit.
     */
    StringEdit inverse(const QString &original) const;

    // 对位 rebaseSkipConflicting(base)（stringEdit.ts:86）。
    StringEdit rebaseSkipConflicting(const StringEdit &base) const;

    // 对位 tryRebase(base)（stringEdit.ts:90）。
    std::optional<StringEdit> tryRebase(const StringEdit &base) const;

    // 对位 private _tryRebase(base, noOverlap)（stringEdit.ts:94）。
    std::optional<StringEdit> _tryRebase(const StringEdit &base, bool noOverlap) const;

    // 对位 toJson()（stringEdit.ts:140）。
    std::vector<ISerializedStringReplacement> toJson() const
    {
        std::vector<ISerializedStringReplacement> data;
        for (const TReplacement &e : replacements)
        {
            data.push_back(e.toJson());
        }
        return data;
    }

    // 对位 isNeutralOn(text)（stringEdit.ts:144）。
    bool isNeutralOn(const QString &text) const
    {
        for (const TReplacement &e : replacements)
        {
            if (!e.isNeutralOn(text))
            {
                return false;
            }
        }
        return true;
    }

    // 对位 removeCommonSuffixPrefix(originalText)（stringEdit.ts:148）。
    StringEdit removeCommonSuffixPrefix(const QString &originalText) const;

    // 对位 normalizeEOL(eol)（stringEdit.ts:159）。
    StringEdit normalizeEOL(const QString &eol) const;

    /**
     * 对位 normalizeOnSource(source)（stringEdit.ts:166）：
     * If `e1.apply(source) === e2.apply(source)`, then `e1.normalizeOnSource(source).equals(e2.normalizeOnSource(source))`.
     */
    StringEdit normalizeOnSource(const QString &source) const;

    // 对位 removeCommonSuffixAndPrefix(source)（stringEdit.ts:177）。
    Derived removeCommonSuffixAndPrefix(const QString &source) const
    {
        std::vector<TReplacement> mapped;
        for (const TReplacement &e : replacements)
        {
            mapped.push_back(e.removeCommonSuffixAndPrefix(source));
        }
        return _createNew(mapped).normalize();
    }

    // 对位 applyOnText(docContents)（stringEdit.ts:181）。
    StringText applyOnText(const StringText &docContents) const { return StringText(apply(docContents.value())); }

    // 对位 mapData<TData extends IEditData<TData>>(f)（stringEdit.ts:185）。
    template <typename TData, typename F> AnnotatedStringEdit<TData> mapData(F f) const
    {
        std::vector<AnnotatedStringReplacement<TData>> mapped;
        for (const TReplacement &e : replacements)
        {
            mapped.push_back(AnnotatedStringReplacement<TData>(e.replaceRange, e.newText, f(e)));
        }
        return AnnotatedStringEdit<TData>(mapped);
    }

private:
    // 对位 areConcurrentInserts（stringEdit.ts:603）：两个空区间（插入）在同一位置的并发冲突。
    static bool areConcurrentInserts(const OffsetRange &r1, const OffsetRange &r2)
    {
        return r1.isEmpty() && r2.isEmpty() && r1.start == r2.start;
    }

    // 对位 isInsertStrictlyInsideRange（stringEdit.ts:611）：空区间（插入）严格在 range 内部。
    static bool isInsertStrictlyInsideRange(const OffsetRange &insert, const OffsetRange &range)
    {
        return insert.isEmpty() && range.start < insert.start && insert.start < range.endExclusive;
    }
};

// 对位 BaseStringReplacement<T>（stringEdit.ts:197）extends BaseReplacement → CRTP 两层承载。
// 载体差异：非模板成员引用 StringEdit/StringReplacement → 函数体集中在文件尾定义。
// clang-format off
template <typename TSelf>
class BaseStringReplacement : public BaseReplacement<TSelf>
// clang-format on
{
public:
    using Base = BaseReplacement<TSelf>;
    using Base::Base;
    using Base::replaceRange;

    // 对位 constructor(range, newText)（stringEdit.ts:198）。
    BaseStringReplacement(const OffsetRange &range, const QString &newText) : Base(range), newText(newText) {}

    QString newText;

    // 对位 getNewLength()（stringEdit.ts:205）。
    int getNewLengthImpl() const { return static_cast<int>(newText.size()); }

    // 对位 override toString()（stringEdit.ts:207）。
    QString toQString() const { return QStringLiteral("%1 -> \"%2\"").arg(replaceRange.toString()).arg(newText); }

    // 对位 replace(str)（stringEdit.ts:211）。
    QString replace(const QString &str) const
    {
        return str.mid(0, replaceRange.start) + newText + str.mid(replaceRange.endExclusive);
    }

    /**
     * 对位 isNeutralOn(text)（stringEdit.ts:218）：Checks if the edit would produce no changes.
     */
    bool isNeutralOn(const QString &text) const
    {
        return newText == text.mid(replaceRange.start, replaceRange.endExclusive - replaceRange.start);
    }

    // 对位 removeCommonSuffixPrefix(originalText)（stringEdit.ts:222）。
    StringReplacement removeCommonSuffixPrefix(const QString &originalText) const;

    // 对位 normalizeEOL(eol)（stringEdit.ts:241）。
    StringReplacement normalizeEOL(const QString &eol) const;

    // 对位 removeCommonSuffixAndPrefix(source)（stringEdit.ts:246）。
    TSelf removeCommonSuffixAndPrefix(const QString &source) const
    {
        return removeCommonPrefix(source).removeCommonSuffix(source);
    }

    // 对位 removeCommonPrefix(source)（stringEdit.ts:250）。
    TSelf removeCommonPrefix(const QString &source) const
    {
        const QString oldText = replaceRange.substring(source);

        const int prefixLen = foundation::strings::commonPrefixLength(oldText, newText);
        if (prefixLen == 0)
        {
            return *static_cast<const TSelf *>(this);
        }

        return static_cast<const TSelf *>(this)->sliceImpl(replaceRange.deltaStart(prefixLen),
                                                           OffsetRange(prefixLen, static_cast<int>(newText.size())));
    }

    // 对位 removeCommonSuffix(source)（stringEdit.ts:261）。
    TSelf removeCommonSuffix(const QString &source) const
    {
        const QString oldText = replaceRange.substring(source);

        const int suffixLen = foundation::strings::commonSuffixLength(oldText, newText);
        if (suffixLen == 0)
        {
            return *static_cast<const TSelf *>(this);
        }
        return static_cast<const TSelf *>(this)->sliceImpl(
            replaceRange.deltaEnd(-suffixLen), OffsetRange(0, static_cast<int>(newText.size()) - suffixLen));
    }

    // 对位 toEdit()（stringEdit.ts:271）。
    StringEdit toEdit() const;

    // 对位 toJson()（stringEdit.ts:275）。载体差异：ISerializedStringReplacement 后置完整，定义在文件尾。
    ISerializedStringReplacement toJson() const;
};

/**
 * 对位 ISerializedStringReplacement（stringEdit.ts:387）：Warning: serialization type!
 */
struct ISerializedStringReplacement
{
    QString txt;
    int pos = 0;
    int len = 0;
};

// 对位 ISerializedStringEdit（stringEdit.ts:382）：ISerializedStringReplacement[]。
using ISerializedStringEdit = std::vector<ISerializedStringReplacement>;

// 对位 StringReplacement（stringEdit.ts:393）。
// 载体差异：基准 StringEdit（:289）先于 StringReplacement（:393）定义，
// C++ 因 StringEdit 类内方法体引用 StringReplacement 的完整类型而把本类前移。
class StringReplacement : public BaseStringReplacement<StringReplacement>
{
public:
    using Self = StringReplacement;
    using Base = BaseStringReplacement<Self>;
    using Base::Base;
    // 对位成员 replace(str)（stringEdit.ts:211）与静态 replace(range, text)（stringEdit.ts:398）
    // 同名重载共存：显式引入基类成员，避免派生类静态版遮蔽。
    using Base::replace;

    // 对位 static insert(offset, text)（stringEdit.ts:394）。
    static StringReplacement insert(int offset, const QString &text)
    {
        return StringReplacement(OffsetRange::emptyAt(offset), text);
    }

    // 对位 static replace(range, text)（stringEdit.ts:398）。
    static StringReplacement replace(const OffsetRange &range, const QString &text)
    {
        return StringReplacement(range, text);
    }

    // 对位 static delete(range)（stringEdit.ts:402）。
    static StringReplacement delete_(const OffsetRange &range) { return StringReplacement(range, QString()); }

    // 对位 static fromJson(data)（stringEdit.ts:406）。
    static StringReplacement fromJson(const ISerializedStringReplacement &data)
    {
        return StringReplacement(OffsetRange::ofStartAndLength(data.pos, data.len), data.txt);
    }

    // 对位 override equals(other)（stringEdit.ts:410）。
    bool equalsImpl(const Self &other) const
    {
        return replaceRange.equals(other.replaceRange) && newText == other.newText;
    }

    // 对位 override tryJoinTouching(other)（stringEdit.ts:414）。
    std::optional<Self> tryJoinTouchingImpl(const Self &other) const
    {
        return Self(replaceRange.joinRightTouching(other.replaceRange), newText + other.newText);
    }

    // 对位 override slice(range, rangeInReplacement)（stringEdit.ts:418）。
    Self sliceImpl(const OffsetRange &range, const std::optional<OffsetRange> &rangeInReplacement = std::nullopt) const
    {
        return Self(range, rangeInReplacement ? rangeInReplacement->substring(newText) : newText);
    }
};

/**
 * 对位 StringEdit（stringEdit.ts:289）：Represents a set of replacements to a string.
 * All these replacements are applied at once.
 */
class StringEdit : public BaseStringEdit<StringReplacement, StringEdit>
{
public:
    using Base = BaseStringEdit<StringReplacement, StringEdit>;
    using Base::Base;
    using Base::compose;

    /**
     * 对位 static parse(toStringValue)（stringEdit.ts:294）：
     * Parses an edit from its string representation.
     * E.g. [[2, 12) -> "fgh", [14, 20) -> "qrst", [22, 22) -> "de\n"]
     */
    static StringEdit parse(const QString &toStringValue)
    {
        std::vector<StringReplacement> replacements;
        // 对位基准正则 /\[(\d+),\s*(\d+)\)\s*->\s*"([^"]*)"/g。
        static const QRegularExpression regex(QStringLiteral("\\[(\\d+),\\s*(\\d+)\\)\\s*->\\s*\"([^\"]*)\""));
        auto it = regex.globalMatch(toStringValue);
        while (it.hasNext())
        {
            const QRegularExpressionMatch match = it.next();
            const int start = match.captured(1).toInt();
            const int endEx = match.captured(2).toInt();
            QString text = match.captured(3);
            text.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
            text.replace(QStringLiteral("\\r"), QStringLiteral("\r"));
            text.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
            replacements.push_back(StringReplacement(OffsetRange(start, endEx), text));
        }

        return StringEdit(replacements);
    }

    // 对位 static readonly empty（stringEdit.ts:309）。
    static StringEdit empty() { return StringEdit(std::vector<StringReplacement>{}); }

    // 对位 static create(replacements)（stringEdit.ts:311）。
    static StringEdit create(const std::vector<StringReplacement> &replacements) { return StringEdit(replacements); }

    // 对位 static single(replacement)（stringEdit.ts:315）。
    static StringEdit single(const StringReplacement &replacement) { return StringEdit({replacement}); }

    // 对位 static replace(range, replacement)（stringEdit.ts:319）。
    static StringEdit replace(const OffsetRange &range, const QString &replacement)
    {
        return StringEdit({StringReplacement(range, replacement)});
    }

    // 对位 static insert(offset, replacement)（stringEdit.ts:323）。
    static StringEdit insert(int offset, const QString &replacement)
    {
        return StringEdit({StringReplacement(OffsetRange::emptyAt(offset), replacement)});
    }

    // 对位 static delete(range)（stringEdit.ts:327）。
    static StringEdit delete_(const OffsetRange &range) { return StringEdit({StringReplacement(range, QString())}); }

    // 对位 static fromJson(data)（stringEdit.ts:331）。
    static StringEdit fromJson(const ISerializedStringEdit &data)
    {
        std::vector<StringReplacement> replacements;
        for (const ISerializedStringReplacement &item : data)
        {
            replacements.push_back(StringReplacement::fromJson(item));
        }
        return StringEdit(replacements);
    }

    // 对位 static compose(edits)（stringEdit.ts:335）。
    static StringEdit compose(const std::vector<StringEdit> &edits)
    {
        if (edits.empty())
        {
            return StringEdit::empty();
        }
        StringEdit result = edits[0];
        for (size_t i = 1; i < edits.size(); i++)
        {
            result = result.compose(edits[i]);
        }
        return result;
    }

    /**
     * 对位 static composeSequentialReplacements(replacements)（stringEdit.ts:350）：
     * The replacements are applied in order!
     * Equals `StringEdit.compose(replacements.map(r => r.toEdit()))`, but is much more performant.
     */
    static StringEdit composeSequentialReplacements(const std::vector<StringReplacement> &replacements)
    {
        StringEdit edit = StringEdit::empty();
        std::vector<StringReplacement> curEditReplacements; // These are reverse sorted

        for (const StringReplacement &r : replacements)
        {
            const bool hasLast = !curEditReplacements.empty();
            if (!hasLast || r.replaceRange.isBefore(curEditReplacements.back().replaceRange))
            {
                // Detect subsequences of reverse sorted replacements
                curEditReplacements.push_back(r);
            }
            else
            {
                // Once the subsequence is broken, compose the current replacements and look for a new subsequence.
                std::reverse(curEditReplacements.begin(), curEditReplacements.end());
                edit = edit.compose(StringEdit::create(curEditReplacements));
                curEditReplacements = {r};
            }
        }

        std::reverse(curEditReplacements.begin(), curEditReplacements.end());
        edit = edit.compose(StringEdit::create(curEditReplacements));
        return edit;
    }

    // 对位 constructor(replacements)（stringEdit.ts:370）。
    explicit StringEdit(const std::vector<StringReplacement> &replacements) : Base(replacements) {}

    // 对位 override _createNew(replacements)（stringEdit.ts:374）。
    StringEdit _createNewImpl(const std::vector<StringReplacement> &replacements) const
    {
        return StringEdit(replacements);
    }
};

/**
 * 对位 AnnotatedStringEdit<T extends IEditData<T>>（stringEdit.ts:507）：
 * Represents a set of replacements to a string. All these replacements are applied at once.
 */
template <typename T>
class AnnotatedStringEdit : public BaseStringEdit<AnnotatedStringReplacement<T>, AnnotatedStringEdit<T>>
{
public:
    using Base = BaseStringEdit<AnnotatedStringReplacement<T>, AnnotatedStringEdit<T>>;
    using Base::Base;

    // 对位 static readonly empty（stringEdit.ts:508）。
    static AnnotatedStringEdit<T> empty()
    {
        return AnnotatedStringEdit<T>(std::vector<AnnotatedStringReplacement<T>>{});
    }

    // 对位 static create<T>(replacements)（stringEdit.ts:510）。
    static AnnotatedStringEdit<T> create(const std::vector<AnnotatedStringReplacement<T>> &replacements)
    {
        return AnnotatedStringEdit<T>(replacements);
    }

    // 对位 static single<T>(replacement)（stringEdit.ts:514）。
    static AnnotatedStringEdit<T> single(const AnnotatedStringReplacement<T> &replacement)
    {
        return AnnotatedStringEdit<T>({replacement});
    }

    // 对位 static replace<T>(range, replacement, data)（stringEdit.ts:518）。
    static AnnotatedStringEdit<T> replace(const OffsetRange &range, const QString &replacement, const T &data)
    {
        return AnnotatedStringEdit<T>({AnnotatedStringReplacement<T>(range, replacement, data)});
    }

    // 对位 static insert<T>(offset, replacement, data)（stringEdit.ts:522）。
    static AnnotatedStringEdit<T> insert(int offset, const QString &replacement, const T &data)
    {
        return AnnotatedStringEdit<T>({AnnotatedStringReplacement<T>(OffsetRange::emptyAt(offset), replacement, data)});
    }

    // 对位 static delete<T>(range, data)（stringEdit.ts:526）。
    static AnnotatedStringEdit<T> delete_(const OffsetRange &range, const T &data)
    {
        return AnnotatedStringEdit<T>({AnnotatedStringReplacement<T>(range, QString(), data)});
    }

    // 对位 static compose<T>(edits)（stringEdit.ts:530）。
    static AnnotatedStringEdit<T> compose(const std::vector<AnnotatedStringEdit<T>> &edits)
    {
        if (edits.empty())
        {
            return AnnotatedStringEdit<T>::empty();
        }
        AnnotatedStringEdit<T> result = edits[0];
        for (size_t i = 1; i < edits.size(); i++)
        {
            result = result.compose(edits[i]);
        }
        return result;
    }

    // 对位 constructor(replacements)（stringEdit.ts:541）。
    explicit AnnotatedStringEdit(const std::vector<AnnotatedStringReplacement<T>> &replacements) : Base(replacements) {}

    // 对位 override _createNew(replacements)（stringEdit.ts:545）。
    AnnotatedStringEdit<T> _createNewImpl(const std::vector<AnnotatedStringReplacement<T>> &replacements) const
    {
        return AnnotatedStringEdit<T>(replacements);
    }

    // 对位 toStringEdit(filter)（stringEdit.ts:549）。
    StringEdit toStringEdit(const std::function<bool(const AnnotatedStringReplacement<T> &)> &filter = nullptr) const
    {
        std::vector<StringReplacement> newReplacements;
        for (const AnnotatedStringReplacement<T> &r : this->replacements)
        {
            if (!filter || filter(r))
            {
                newReplacements.push_back(StringReplacement(r.replaceRange, r.newText));
            }
        }
        return StringEdit(newReplacements);
    }
};

// 对位 AnnotatedStringReplacement<T extends IEditData<T>>（stringEdit.ts:560）。
// clang-format off
template <typename T>
class AnnotatedStringReplacement : public BaseStringReplacement<AnnotatedStringReplacement<T>>
// clang-format on
{
public:
    using Self = AnnotatedStringReplacement<T>;
    using Base = BaseStringReplacement<Self>;
    using Base::Base;
    using Base::newText;
    using Base::replaceRange;

    // 对位 static insert<T>(offset, text, data)（stringEdit.ts:561）。
    static Self insert(int offset, const QString &text, const T &data)
    {
        return Self(OffsetRange::emptyAt(offset), text, data);
    }

    // 对位 static replace<T>(range, text, data)（stringEdit.ts:565）。
    static Self replace(const OffsetRange &range, const QString &text, const T &data)
    {
        return Self(range, text, data);
    }

    // 对位 static delete<T>(range, data)（stringEdit.ts:569）。
    static Self delete_(const OffsetRange &range, const T &data) { return Self(range, QString(), data); }

    // 对位 constructor(range, newText, data)（stringEdit.ts:573）。
    AnnotatedStringReplacement(const OffsetRange &range, const QString &newText, const T &data)
        : Base(range, newText), data(data)
    {
    }

    T data;

    // 对位 override equals(other)（stringEdit.ts:581）：data 按 === 语义（值相等比较）。
    bool equalsImpl(const Self &other) const
    {
        return replaceRange.equals(other.replaceRange) && newText == other.newText && data == other.data;
    }

    // 对位 tryJoinTouching(other)（stringEdit.ts:585）。
    std::optional<Self> tryJoinTouchingImpl(const Self &other) const
    {
        const std::optional<T> joined = data.join(other.data);
        if (!joined)
        {
            return std::nullopt;
        }
        return Self(replaceRange.joinRightTouching(other.replaceRange), newText + other.newText, *joined);
    }

    // 对位 slice(range, rangeInReplacement)（stringEdit.ts:593）。
    Self sliceImpl(const OffsetRange &range, const std::optional<OffsetRange> &rangeInReplacement = std::nullopt) const
    {
        return Self(range, rangeInReplacement ? rangeInReplacement->substring(newText) : newText, data);
    }
};

// ─── BaseStringEdit/BaseStringReplacement 成员函数定义（载体差异后置区） ───
// 基准中这些方法引用的 StringEdit/StringReplacement 在上方才完整，
// 函数体集中在此定义（类内保留声明，签名与基准逐字一致）。

// 对位 static trySwap(e1, e2)（stringEdit.ts:34）。
template <typename TReplacement, typename Derived>
std::optional<std::pair<StringEdit, StringEdit>>
BaseStringEdit<TReplacement, Derived>::trySwap(const BaseStringEdit &e1, const BaseStringEdit &e2)
{
    // TODO make this more efficient
    const StringEdit e1Inv = e1.inverseOnSlice(
        [](int start, int endEx) { return QString(static_cast<qsizetype>(endEx - start), QLatin1Char(' ')); });

    const std::optional<StringEdit> e1_ = e2.tryRebase(e1Inv);
    if (!e1_)
    {
        return std::nullopt;
    }
    const std::optional<StringEdit> e2_ = e1.tryRebase(*e1_);
    if (!e2_)
    {
        return std::nullopt;
    }

    return std::make_pair(*e1_, *e2_);
}

// 对位 inverseOnSlice(getOriginalSlice)（stringEdit.ts:66）。
template <typename TReplacement, typename Derived>
StringEdit BaseStringEdit<TReplacement, Derived>::inverseOnSlice(
    const std::function<QString(int start, int endEx)> &getOriginalSlice) const
{
    std::vector<StringReplacement> edits;
    int offset = 0;
    for (const TReplacement &e : replacements)
    {
        edits.push_back(StringReplacement::replace(
            OffsetRange::ofStartAndLength(e.replaceRange.start + offset, static_cast<int>(e.newText.size())),
            getOriginalSlice(e.replaceRange.start, e.replaceRange.endExclusive)));
        offset += static_cast<int>(e.newText.size()) - e.replaceRange.length();
    }
    return StringEdit(edits);
}

// 对位 inverse(original)（stringEdit.ts:82）。
template <typename TReplacement, typename Derived>
StringEdit BaseStringEdit<TReplacement, Derived>::inverse(const QString &original) const
{
    return inverseOnSlice([&original](int start, int endEx) { return original.mid(start, endEx - start); });
}

// 对位 rebaseSkipConflicting(base)（stringEdit.ts:86）。
template <typename TReplacement, typename Derived>
StringEdit BaseStringEdit<TReplacement, Derived>::rebaseSkipConflicting(const StringEdit &base) const
{
    return *_tryRebase(base, false);
}

// 对位 tryRebase(base)（stringEdit.ts:90）。
template <typename TReplacement, typename Derived>
std::optional<StringEdit> BaseStringEdit<TReplacement, Derived>::tryRebase(const StringEdit &base) const
{
    return _tryRebase(base, true);
}

// 对位 private _tryRebase(base, noOverlap)（stringEdit.ts:94）。
template <typename TReplacement, typename Derived>
std::optional<StringEdit> BaseStringEdit<TReplacement, Derived>::_tryRebase(const StringEdit &base,
                                                                            bool noOverlap) const
{
    std::vector<StringReplacement> newEdits;

    int baseIdx = 0;
    int ourIdx = 0;
    int offset = 0;

    while (ourIdx < static_cast<int>(replacements.size()) || baseIdx < static_cast<int>(base.replacements.size()))
    {
        // take the edit that starts first
        const StringReplacement *baseEdit = baseIdx < static_cast<int>(base.replacements.size())
                                                ? &base.replacements[static_cast<size_t>(baseIdx)]
                                                : nullptr;
        const TReplacement *ourEdit =
            ourIdx < static_cast<int>(replacements.size()) ? &replacements[static_cast<size_t>(ourIdx)] : nullptr;

        if (!ourEdit)
        {
            // We processed all our edits
            break;
        }
        else if (!baseEdit)
        {
            // no more edits from base
            const OffsetRange transformedRange = ourEdit->replaceRange.delta(offset);
            newEdits.push_back(StringReplacement(transformedRange, ourEdit->newText));
            ourIdx++;
        }
        else if (ourEdit->replaceRange.intersects(baseEdit->replaceRange) ||
                 areConcurrentInserts(ourEdit->replaceRange, baseEdit->replaceRange) ||
                 isInsertStrictlyInsideRange(ourEdit->replaceRange, baseEdit->replaceRange) ||
                 isInsertStrictlyInsideRange(baseEdit->replaceRange, ourEdit->replaceRange))
        {
            ourIdx++; // Don't take our edit, as it is conflicting -> skip
            if (noOverlap)
            {
                return std::nullopt;
            }
        }
        else if (ourEdit->replaceRange.start < baseEdit->replaceRange.start ||
                 (ourEdit->replaceRange.isEmpty() && ourEdit->replaceRange.start == baseEdit->replaceRange.start))
        {
            // Our edit starts first, or is an insert at the start of base's range
            const OffsetRange transformedRange = ourEdit->replaceRange.delta(offset);
            // Check if the transformed edit would violate the sorted/disjoint invariant
            newEdits.push_back(StringReplacement(transformedRange, ourEdit->newText));
            ourIdx++;
        }
        else
        {
            baseIdx++;
            offset += static_cast<int>(baseEdit->newText.size()) - baseEdit->replaceRange.length();
        }
    }

    return StringEdit(newEdits);
}

// 对位 removeCommonSuffixPrefix(originalText)（stringEdit.ts:148）。
template <typename TReplacement, typename Derived>
StringEdit BaseStringEdit<TReplacement, Derived>::removeCommonSuffixPrefix(const QString &originalText) const
{
    std::vector<StringReplacement> edits;
    for (const TReplacement &e : replacements)
    {
        const StringReplacement edit = e.removeCommonSuffixPrefix(originalText);
        if (!edit.isEmpty())
        {
            edits.push_back(edit);
        }
    }
    return StringEdit(edits);
}

// 对位 normalizeEOL(eol)（stringEdit.ts:159）。
template <typename TReplacement, typename Derived>
StringEdit BaseStringEdit<TReplacement, Derived>::normalizeEOL(const QString &eol) const
{
    std::vector<StringReplacement> edits;
    for (const TReplacement &edit : replacements)
    {
        edits.push_back(edit.normalizeEOL(eol));
    }
    return StringEdit(edits);
}

// 对位 normalizeOnSource(source)（stringEdit.ts:166）。
template <typename TReplacement, typename Derived>
StringEdit BaseStringEdit<TReplacement, Derived>::normalizeOnSource(const QString &source) const
{
    const QString result = apply(source);

    const StringReplacement edit =
        StringReplacement::replace(OffsetRange::ofLength(static_cast<int>(source.size())), result);
    const StringReplacement e = edit.removeCommonSuffixAndPrefix(source);
    if (e.isEmpty())
    {
        return StringEdit::empty();
    }
    return e.toEdit();
}

// 对位 removeCommonSuffixPrefix(originalText)（stringEdit.ts:222）。
template <typename TSelf>
StringReplacement BaseStringReplacement<TSelf>::removeCommonSuffixPrefix(const QString &originalText) const
{
    const QString oldText = originalText.mid(replaceRange.start, replaceRange.endExclusive - replaceRange.start);

    const int prefixLen = foundation::strings::commonPrefixLength(oldText, newText);
    const int suffixLen =
        std::min({static_cast<int>(oldText.size()) - prefixLen, static_cast<int>(newText.size()) - prefixLen,
                  foundation::strings::commonSuffixLength(oldText, newText)});

    const OffsetRange replaceRangeNew(replaceRange.start + prefixLen, replaceRange.endExclusive - suffixLen);
    const QString newNewText = newText.mid(prefixLen, newText.size() - suffixLen - prefixLen);

    return StringReplacement(replaceRangeNew, newNewText);
}

// 对位 normalizeEOL(eol)（stringEdit.ts:241）。
template <typename TSelf> StringReplacement BaseStringReplacement<TSelf>::normalizeEOL(const QString &eol) const
{
    // 载体差异：基准 newText.replace(/\r\n|\n/g, eol) 是左最长匹配（CRLF 优先整体替换）。
    // 两步 QString::replace 不等价（已有 CRLF 的 \n 会被二次替换），故单遍扫描对位正则语义。
    QString newNewText;
    newNewText.reserve(newText.size() + 8);
    const int n = newText.size();
    int i = 0;
    while (i < n)
    {
        if (i + 1 < n && newText[i] == u'\r' && newText[i + 1] == u'\n')
        {
            newNewText += eol;
            i += 2;
        }
        else if (newText[i] == u'\n')
        {
            newNewText += eol;
            i += 1;
        }
        else
        {
            newNewText += newText[i];
            i += 1;
        }
    }
    return StringReplacement(replaceRange, newNewText);
}

// 对位 toEdit()（stringEdit.ts:271）。
template <typename TSelf> StringEdit BaseStringReplacement<TSelf>::toEdit() const
{
    return StringEdit({*static_cast<const TSelf *>(this)});
}

// 对位 toJson()（stringEdit.ts:275）。
template <typename TSelf> ISerializedStringReplacement BaseStringReplacement<TSelf>::toJson() const
{
    ISerializedStringReplacement data;
    data.txt = newText;
    data.pos = replaceRange.start;
    data.len = replaceRange.length();
    return data;
}

// 对位 applyEditsToRanges(sortedRanges, edit)（stringEdit.ts:423）。
// treat edits as deletion of the replace range and then as insertion that extends the first range
inline std::vector<OffsetRange> applyEditsToRanges(std::vector<OffsetRange> sortedRanges, const StringEdit &edit)
{
    std::vector<OffsetRange> result;

    int offset = 0;

    for (const StringReplacement &e : edit.replacements)
    {
        while (true)
        {
            // ranges before the current edit
            if (sortedRanges.empty() || sortedRanges.front().endExclusive >= e.replaceRange.start)
            {
                break;
            }
            const OffsetRange r = sortedRanges.front();
            sortedRanges.erase(sortedRanges.begin());
            result.push_back(r.delta(offset));
        }

        std::vector<OffsetRange> intersecting;
        while (true)
        {
            if (sortedRanges.empty() || !sortedRanges.front().intersectsOrTouches(e.replaceRange))
            {
                break;
            }
            intersecting.push_back(sortedRanges.front());
            sortedRanges.erase(sortedRanges.begin());
        }

        for (int i = static_cast<int>(intersecting.size()) - 1; i >= 0; i--)
        {
            OffsetRange r = intersecting[static_cast<size_t>(i)];

            const int overlap = r.intersect(e.replaceRange)->length();
            r = r.deltaEnd(-overlap + (i == 0 ? static_cast<int>(e.newText.size()) : 0));

            const int rangeAheadOfReplaceRange = r.start - e.replaceRange.start;
            if (rangeAheadOfReplaceRange > 0)
            {
                r = r.delta(-rangeAheadOfReplaceRange);
            }

            if (i != 0)
            {
                r = r.delta(static_cast<int>(e.newText.size()));
            }

            // We already took our offset into account.
            // Because we add r back to the queue (which then adds offset again),
            // we have to remove it here.
            r = r.delta(-(static_cast<int>(e.newText.size()) - e.replaceRange.length()));

            sortedRanges.insert(sortedRanges.begin(), r);
        }

        offset += static_cast<int>(e.newText.size()) - e.replaceRange.length();
    }

    while (true)
    {
        if (sortedRanges.empty())
        {
            break;
        }
        const OffsetRange r = sortedRanges.front();
        sortedRanges.erase(sortedRanges.begin());
        result.push_back(r.delta(offset));
    }

    return result;
}

/**
 * 对位 IEditData<T>（stringEdit.ts:493）：Represents data associated to a single edit,
 * which survives certain edit operations. C++ 承载：结构契约（T 需提供
 * std::optional<T> join(const T&) const），由使用处以 duck-typing 满足。
 */

// 对位 VoidEditData（stringEdit.ts:497）。
class VoidEditData
{
public:
    // 对位 join(other)（stringEdit.ts:498）。
    std::optional<VoidEditData> join(const VoidEditData & /*other*/) const { return *this; }

    bool operator==(const VoidEditData & /*other*/) const { return true; }
};

} // namespace nextpilot::plotscope::editor::core

#pragma once

// 对位 VSCode `src/vs/base/common/hierarchicalKind.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`HierarchicalKind`（hierarchicalKind.ts:6-31）。
//
// 承载差异（如实标注）：基准 `constructor(public readonly value: string)` 把 `value` 作为
// 公开只读字段；C++ 用 `const QString value` 成员承载，读写语义一致（构造后不可变）。

#include <QString>
#include <QStringList>

#include <utility>

namespace nextpilot::plotscope::base {

// hierarchicalKind.ts:6 `export class HierarchicalKind`
class HierarchicalKind
{
public:
    // hierarchicalKind.ts:7 `public static readonly sep = '.'`
    inline static const QString sep = QStringLiteral(".");

    // hierarchicalKind.ts:9 `public static readonly None = new HierarchicalKind('@@none@@')`
    static const HierarchicalKind None;

    // hierarchicalKind.ts:10 `public static readonly Empty = new HierarchicalKind('')`
    static const HierarchicalKind Empty;

    const QString value;

    explicit HierarchicalKind(QString value) : value(std::move(value)) {}

    // hierarchicalKind.ts:16 `public equals(other: HierarchicalKind): boolean`
    bool equals(const HierarchicalKind &other) const { return value == other.value; }

    // hierarchicalKind.ts:20 `public contains(other: HierarchicalKind): boolean`
    bool contains(const HierarchicalKind &other) const
    {
        return equals(other) || value.isEmpty() || other.value.startsWith(value + sep);
    }

    // hierarchicalKind.ts:24 `public intersects(other: HierarchicalKind): boolean`
    bool intersects(const HierarchicalKind &other) const { return contains(other) || other.contains(*this); }

    // hierarchicalKind.ts:28 `public append(...parts: string[]): HierarchicalKind`
    HierarchicalKind append(const QStringList &parts) const
    {
        QStringList joined;
        if (!value.isEmpty())
        {
            joined.append(value);
        }
        joined.append(parts);
        return HierarchicalKind(joined.join(sep));
    }
};

// hierarchicalKind.ts:9-10 的两个静态实例：类内只能声明，类外定义以承载基类内自引用的初始化。
inline const HierarchicalKind HierarchicalKind::None{QStringLiteral("@@none@@")};
inline const HierarchicalKind HierarchicalKind::Empty{QString()};

} // namespace nextpilot::plotscope::base

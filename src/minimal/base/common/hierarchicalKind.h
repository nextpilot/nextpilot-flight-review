#pragma once

// 对位 VSCode `src/vs/base/common/hierarchicalKind.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`HierarchicalKind`（hierarchicalKind.ts:6-31）。
//
// 承载差异（如实标注）：基准 `constructor(public readonly value: string)` 把 `value` 作为
// 公开只读字段。C++ 以「公开字段 + 无 setter + 业务只读」承载该 readonly 语义；value 不
// 加 const，因 TS 的 readonly 仅是编译期约束，运行时对象可被整体替换，且基准
// `readonly HierarchicalKind[]` / `HierarchicalKind` 可选字段在 C++ 侧由
// QList<std::optional> 值语义容器承载，元素类型必须可拷贝/移动赋值——const 成员会删除
// 赋值运算符使容器（detach/relocate）编译失败。去掉 const 只放宽物理可赋值性，不改变
// 「业务只读」的对外契约。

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

    QString value; // 对位 readonly value：公开字段 + 无 setter + 业务只读（详见文件头承载差异）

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

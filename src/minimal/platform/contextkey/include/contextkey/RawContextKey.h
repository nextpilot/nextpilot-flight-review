#pragma once

// 上下文键的声明式载体（对位 VSCode `platform/contextkey/common/contextkey.ts` 的
// `RawContextKey<T>`）。
//
// VSCode 没有全局键表：每个键由**使用它的 owner** 自己声明一份 `RawContextKey`，
// 键名与默认值就地可见，随后 set/get/reset 都走同一个键服务。本类照此形状：
//   - 构造时给出键名与默认值（默认值只用于未写入时读回，不写进服务）；
//   - `setValue` / `getValue` / `reset` 都对传入的 `ContextKeyService` 操作，
//     owner 决定写在哪个作用域（VSCode 里是拿自己的 scoped 服务）。
//
// 键名仍是点号命名空间（`<域>.<对象>`），但"必须登记在唯一表"那种校验不再有——
// 与 VSCode 一致：键的合法性由声明点保证，而不是运行期查表。

#include <QString>
#include <QVariant>

#include <utility>

#include "contextkey/ContextKeyService.h"

namespace nextpilot::plotscope::commands {

template <typename T> class RawContextKey
{
public:
    RawContextKey(QString key, T defaultValue) : m_key(std::move(key)), m_defaultValue(std::move(defaultValue)) {}

    const QString &key() const { return m_key; }

    // 未写入时返回默认值（VSCode 的 `get()` 同样带默认值语义）。
    T getValue(const ContextKeyService &service) const
    {
        const QVariant value = service.getValue(m_key);
        return value.isValid() ? value.value<T>() : m_defaultValue;
    }

    void setValue(ContextKeyService &service, const T &value) const
    {
        service.set(ContextKeyScope::Global, m_key, QVariant::fromValue(value));
    }

    void setValue(ContextKeyService &service, ContextKeyScope scope, const T &value) const
    {
        service.set(scope, m_key, QVariant::fromValue(value));
    }

    // 清除本键（回到默认值）。
    void reset(ContextKeyService &service, ContextKeyScope scope = ContextKeyScope::Global) const
    {
        service.reset(scope, m_key);
    }

private:
    QString m_key;
    T m_defaultValue;
};

} // namespace nextpilot::plotscope::commands

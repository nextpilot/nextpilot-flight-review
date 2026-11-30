#pragma once

// VSCode `ServiceIdentifier<T>` 的 C++ 对位：类型化服务标识。
//
// 标识名只用于诊断与容器键；取服务时同时校验 `ServiceTypeTag<T>`，避免把
// 同名字符串误当另一类型取用。标识本身不拥有服务实例。

#include <QString>

#include <typeinfo>

namespace nextpilot::plotscope::instantiation {

// 服务类型 → 规范 typeTag。默认用 RTTI 名；各服务接口可在自己的头文件里做
// 全特化给出稳定可读 tag（如 "vscode.workspace"）。
template <class T> struct ServiceTypeTag
{
    static QString value() { return QString::fromLatin1(typeid(T).name()); }
};

template <class T> class ServiceIdentifier
{
public:
    constexpr explicit ServiceIdentifier(const char *name) : m_name(name) {}

    QString name() const { return QString::fromLatin1(m_name); }
    QString typeTag() const { return ServiceTypeTag<T>::value(); }
    const char *rawName() const { return m_name; }

    bool operator==(const ServiceIdentifier &other) const { return QString::compare(name(), other.name()) == 0; }
    bool operator!=(const ServiceIdentifier &other) const { return !(*this == other); }

private:
    const char *m_name;
};

} // namespace nextpilot::plotscope::instantiation

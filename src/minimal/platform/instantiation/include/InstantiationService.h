#pragma once

// 服务实例化与发现（对标 VSCode platform/instantiation）。
//
// 语义（IKXUTD A1b 施工卡 §1.1，冻结，不得发挥）：
//   - registerSingleton(id, instance, owner, version, typeTag)：同 id 二次注册 →
//     失败 + 诊断，绝不覆盖前者；只存裸指针，不拥有、不析构。
//   - unregisterOwner(owner)：按 owner 整批撤；依赖倒序（后注册的先撤）。
//   - getServiceUnchecked(id)：历史 locator，未命中返回 nullptr。
//   - getService<T>(id)：历史 locator，typeTag 不符 → nullptr + 诊断。
//     生产消费面（工作台/装配层）已改用类型化 `accessor()`；旧入口只保留给
//     `src/contrib` 与测试兼容，不再作为公共取服务入口。
//   - ids()：当前已登记的全部 id（升序）。
//
// VSCode 对位面（A0-M6e）：
//   - `createInstance(descriptor)`：按 `SyncDescriptor` 造新实例，调用方持有。
//   - `createChild(collection)`：子作用域先查子项、未命中再查父项。
//   - `invokeFunction(fn)`：只交类型化 `ServicesAccessor`，不向调用方暴露字符串 locator。
//
// 纯 Qt Core，无 QObject、无上层依赖，headless 与 GUI 共用。instance 的生命周期
// 由注册方（装配层）拥有，本服务只持有指针——避免了跨 DLL 的析构所有权问题。

#include "IInstantiationService.h"

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

#include <memory>
#include <typeinfo>

namespace nextpilot::plotscope::instantiation {

class InstantiationService final : public IInstantiationService
{
public:
    struct Entry
    {
        void *instance = nullptr;
        QString owner;
        int version = 0;
        QString typeTag;
        int seq = 0; // 注册序号，用于 unregisterOwner 倒序撤
        std::shared_ptr<const IDescriptor> descriptor;
        bool ownsInstance = false; // child 由 descriptor 造出的实例由本容器释放
    };

    InstantiationService() = default;
    explicit InstantiationService(InstantiationService *parent);
    // 释放 child 由 descriptor 造出的实例；registerSingleton 的外部实例不析构。
    ~InstantiationService() override;
    InstantiationService(const InstantiationService &) = delete;
    InstantiationService &operator=(const InstantiationService &) = delete;

    // 同 id 重复注册返回 false，并把诊断追加到 diagnostics()。不覆盖原条目。
    void registerSingleton(const QString &id, void *instance, const QString &owner, int version,
                           const QString &typeTag);

    // 按 owner 整批撤；依赖倒序（注册序号大的先撤）。每次撤的 id 记入 removedLog()。
    void unregisterOwner(const QString &owner);

    // 单条撤（装配层重配时用）。命中返回 true。
    bool unregister(const QString &id);

    // 装配层专用：未命中返回 nullptr。不做 typeTag 校验。
    void *getServiceUnchecked(const QString &id) const;

    // 类型安全取用：未命中或 typeTag 不符返回 nullptr 并写诊断。
    template <class T> T *getService(const QString &id) const
    {
        const Entry *e = findEntryForRead(id);
        if (!e)
        {
            appendDiagnostic(QStringLiteral("getService: missing id '%1'").arg(id));
            return nullptr;
        }
        const QString expected = ServiceTypeTag<T>::value();
        if (e->typeTag != expected)
        {
            appendDiagnostic(QStringLiteral("getService: typeTag mismatch for '%1' (got '%2', "
                                            "expected '%3')")
                                 .arg(id, e->typeTag, expected));
            return nullptr;
        }
        return static_cast<T *>(e->instance);
    }

    ServicesAccessor accessor() const override;
    void *createInstanceRaw(const IDescriptor &descriptor) override;
    std::unique_ptr<IInstantiationService> createChild(const ServiceCollection &services) override;

    // 当前作用域与父作用域可见的全部 id（去重升序）。
    QStringList ids() const;
    QStringList idsByOwner(const QString &owner) const;

    // 注册失败 / 取用失败的诊断记录（含重复 id 拒绝、typeTag 不符）。
    QStringList diagnostics() const;
    // 按撤序记录的 id（供诊断/测试验证"依赖倒序"）。
    QStringList removedLog() const { return m_removedLog; }

    int size() const { return m_entries.size(); }
    bool isEmpty() const { return m_entries.isEmpty(); }
    void clear();

private:
    // 查找可见条目；命中 delayed descriptor 且尚未实例化时按需 createRaw。
    Entry *findEntryForRead(const QString &id) const;
    void releaseOwned(Entry &entry) const;
    void appendDiagnostic(const QString &msg) const; // 可变成员，const 可取用

    mutable QMap<QString, Entry> m_entries;
    int m_seq = 0;
    InstantiationService *m_parent = nullptr;
    mutable QStringList m_diagnostics;
    QStringList m_removedLog;
};

} // namespace nextpilot::plotscope::instantiation

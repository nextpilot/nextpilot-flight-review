#pragma once

// 对位 VSCode 1.148.0 vs/workbench/browser/editor.ts:24-162 的 EditorPane 契约：
// IEditorPaneDescriptor / IEditorPaneRegistry / EditorPaneDescriptor.create / registerEditorPane。
//
// 形态差异（如实登记）：基准的 EditorPane 是带 IEditorGroup 构造参数的类，经 IInstantiationService
// 延迟实例化；本仓编辑器视图是 QWidget，descriptor 持一个创建工厂（std::function），等价于基准
// 的 SyncDescriptor<ctor>。getViewState/setViewState 是基准 EditorPane 的真实契约；本仓以 QVariantMap
// 承载 view state（TS object → QVariantMap 的语言差异），由 registry 按 typeId 缓存，使页签关闭再开
// 可恢复（对位基准编辑器 viewState 在工作区存储）。
//
// 本注册表与 CustomTextEditorProvider（editorInput.h）是**两张独立的表**：基准用
// IEditorPaneRegistry 把 EditorPane 与 customEditor 分开，本仓据此把设置页迁到 EditorPane 面，
// customEditor 表（md 预览等）保持不变（IL2GJ3 §④-G）。

#include "base/common/lifecycle.h"
#include "workbench/common/editor/editorInput.h"

#include <QHash>
#include <QVariantMap>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>

class QWidget;

namespace nextpilot::plotscope::workbench {

// 对位基准 EditorPane（workbench/browser/editor.ts 的 getViewState/setViewState/getId 契约）：
// 页签身份与视图状态。本仓以 QVariantMap 承载 viewState（TS object 的语言差异）。
class IEditorPane
{
public:
    virtual ~IEditorPane() = default;
    virtual QString getId() const = 0;
    virtual QVariantMap getViewState() const { return {}; }
    virtual void setViewState(const QVariantMap &) {}
};

// 对位基准 IEditorPaneDescriptor（editor.ts:26）：typeId + name 的轻量描述。
struct IEditorPaneDescriptor
{
    virtual ~IEditorPaneDescriptor() = default;
    virtual QString typeId() const = 0;
    virtual QString name() const = 0;
    // 是否描述该 pane（对位 EditorPaneDescriptor.describes：getId() === typeId）。
    virtual bool describes(const QString &paneId) const = 0;
    // 创建视图（对位基准 descriptor.instantiate(instantiationService, group)，本仓以工厂 + 打开上下文承载）。
    virtual QWidget *instantiate(QWidget *parent, const IResourceEditorInput &ref) const = 0;
    // 带 typed input 的创建（对位基准 setInput(editor)：pane 从 input.resolve() 取模型）。
    // 默认回退到两参版本，兼容不关心 input 的 pane（以及历史测试工厂）。
    virtual QWidget *instantiate(QWidget *parent, const IResourceEditorInput &ref, const EditorInputPtr &) const
    {
        return instantiate(parent, ref);
    }
};

// 对位基准 EditorPaneDescriptor（editor.ts:51-87）：延迟创建的轻量 descriptor。
// create<T>(typeId, name) 工厂对位基准 EditorPaneDescriptor.create(ctor, typeId, name)。
class EditorPaneDescriptor final : public IEditorPaneDescriptor
{
public:
    // 工厂携带打开上下文（对位基准 instantiate 的 group + input；本仓以 IResourceEditorInput + typed input 承载）。
    // 第三参 input 对位基准 setInput(editor)：pane 从 input.resolve() 取真实模型。
    using Factory =
        std::function<QWidget *(QWidget *parent, const IResourceEditorInput &ref, const EditorInputPtr &input)>;

    static std::shared_ptr<EditorPaneDescriptor> create(const QString &typeId, const QString &name, Factory factory)
    {
        // 私有构造：用 new 而非 make_shared（后者在 std 内部构造，无法访问私有 ctor）。
        return std::shared_ptr<EditorPaneDescriptor>(new EditorPaneDescriptor(typeId, name, std::move(factory)));
    }

    // 两参工厂兼容重载：不关心 typed input 的 pane（含历史测试工厂）忽略第三参。
    using SimpleFactory = std::function<QWidget *(QWidget *parent, const IResourceEditorInput &ref)>;
    static std::shared_ptr<EditorPaneDescriptor> create(const QString &typeId, const QString &name,
                                                        SimpleFactory factory)
    {
        return create(typeId, name,
                      [factory = std::move(factory)](QWidget *parent, const IResourceEditorInput &ref,
                                                     const EditorInputPtr &) { return factory(parent, ref); });
    }

    QString typeId() const override { return m_typeId; }
    QString name() const override { return m_name; }
    bool describes(const QString &paneId) const override { return paneId == m_typeId; }

    QWidget *instantiate(QWidget *parent, const IResourceEditorInput &ref) const override
    {
        return instantiate(parent, ref, nullptr);
    }
    QWidget *instantiate(QWidget *parent, const IResourceEditorInput &ref, const EditorInputPtr &input) const override
    {
        return m_factory ? m_factory(parent, ref, input) : nullptr;
    }

private:
    EditorPaneDescriptor(QString typeId, QString name, Factory factory)
        : m_typeId(std::move(typeId)), m_name(std::move(name)), m_factory(std::move(factory))
    {
    }

    QString m_typeId;
    QString m_name;
    Factory m_factory;
};

// 对位基准 IEditorPaneRegistry（editor.ts:28-45）：注册/查询 EditorPane。
class IEditorPaneRegistry
{
public:
    virtual ~IEditorPaneRegistry() = default;
    virtual std::unique_ptr<base::IDisposable>
    registerEditorPane(const std::shared_ptr<IEditorPaneDescriptor> &descriptor, const QStringList &editorInputs) = 0;
    virtual std::shared_ptr<IEditorPaneDescriptor> getEditorPaneByType(const QString &typeId) const = 0;
    // 对位基准 IEditorPaneRegistry.getEditorPane(editor: EditorInput)：按输入反查 pane descriptor。
    // 基准以 SyncDescriptor.ctor 的构造器身份反查；本仓以 EditorInput.typeId 字符串承载同一语义。
    virtual std::shared_ptr<IEditorPaneDescriptor> getEditorPane(const EditorInputPtr &input) const = 0;
    virtual QList<std::shared_ptr<IEditorPaneDescriptor>> getEditorPanes() const = 0;
    virtual bool hasEditorPane(const QString &typeId) const = 0;
    // viewState 缓存（对位基准编辑器 viewState 工作区存储）：页签关闭再开可恢复。
    virtual void setViewState(const QString &typeId, const QVariantMap &state) = 0;
    virtual QVariantMap viewState(const QString &typeId) const = 0;
};

// 对位基准 EditorPaneRegistry（editor.ts:89-153）：descriptor → 输入 typeId 列表的注册表。
// 单例对位本仓 HistoryService/ConfigurationRegistry 的 instance() 形态（详见文件头形态差异）。
class EditorPaneRegistry final : public IEditorPaneRegistry
{
public:
    static EditorPaneRegistry &instance();

    std::unique_ptr<base::IDisposable> registerEditorPane(const std::shared_ptr<IEditorPaneDescriptor> &descriptor,
                                                          const QStringList &editorInputs) override;
    std::shared_ptr<IEditorPaneDescriptor> getEditorPaneByType(const QString &typeId) const override;
    std::shared_ptr<IEditorPaneDescriptor> getEditorPane(const EditorInputPtr &input) const override;
    QList<std::shared_ptr<IEditorPaneDescriptor>> getEditorPanes() const override;
    bool hasEditorPane(const QString &typeId) const override;
    void setViewState(const QString &typeId, const QVariantMap &state) override;
    QVariantMap viewState(const QString &typeId) const override;

    // 仅供测试：清空注册表（对位基准 Registry 测试的 beforeEach 复位）。
    void clearForTest();

private:
    EditorPaneRegistry() = default;

    struct Entry
    {
        std::shared_ptr<IEditorPaneDescriptor> descriptor;
        QStringList editorInputs;
    };
    QList<Entry> m_entries;
    QHash<QString, QVariantMap> m_viewStates;
};

} // namespace nextpilot::plotscope::workbench

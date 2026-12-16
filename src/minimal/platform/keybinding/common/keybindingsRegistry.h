#pragma once

// 键位：默认键位 + 用户覆盖 + 冲突检测。纯数据，无 Widgets（QKeySequence 属 QtGui）。
// 对位 VSCode platform/keybinding/common/keybindingsRegistry.ts 的 IKeybindingsRegistry 契约。
// C++ 承载差异：基准 IKeybindingRule.primary 是 keycode，本仓用 QString 承载键位串；
// 基准静态注册表，本仓为实例对象（语言差异）。

#include "base/common/lifecycle.h" // IDisposable（registerKeybindingRule 撤销句柄）

#include <QHash>
#include <QVariant>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <optional>

namespace nextpilot::plotscope::commands {

struct KeybindingConflict
{
    QString sequence;
    QStringList commandIds;
};

// 对位基准 IKeybindingItem（keybindingsRegistry.ts:14）：C++ 承载字段。
struct KeybindingItem
{
    QString commandId; // 对位 id
    QString sequence;  // 对位 primary/secondary（QString 承载 keycode）
    QString when;      // 对位 when（ContextKeyExpression → 字符串）
    bool isBuiltin = true;
};

// 对位基准 IKeybindingRule（keybindingsRegistry.ts:44）：C++ 承载字段。
struct IKeybindingRule
{
    QString commandId;     // 对位 id（命令 id）
    QString primary;       // 对位 primary（keycode → 字符串）
    QStringList secondary; // 对位 secondary（keycode[] → 字符串列表，如 F1）
    QString when;          // 对位 when
    int weight = 0;        // 对位 weight（排序权重）
};

// 默认键位 + 用户覆盖。一个 sequence 可以是单键（Ctrl+B），
// 也可以是两段 chord（Ctrl+K, Ctrl+P）。空覆盖串表示恢复默认。
class KeybindingsRegistry
{
public:
    // 对位基准 registerKeybindingRule(rule): IDisposable。返回句柄 dispose 即撤销本次注册。
    std::unique_ptr<base::IDisposable> registerKeybindingRule(const IKeybindingRule &rule);

    // 便捷重载：本仓 descriptor 的 (id, sequence, when) 三元组（语言差异承载）。
    std::unique_ptr<base::IDisposable> registerKeybindingRule(const QString &commandId, const QString &sequence,
                                                              const QString &when = QString());

    // 对位基准 secondary 键位：同一命令的次键位（如 F1），primary 之外的并列绑定。
    void registerSecondary(const QString &commandId, const QString &sequence);
    QStringList secondariesFor(const QString &commandId) const { return m_secondaries.value(commandId); }

    // 对位基准 getDefaultKeybindings(): IKeybindingItem[]。
    QList<KeybindingItem> getDefaultKeybindings() const;

    bool setOverride(const QString &commandId, const QString &sequence);
    bool clearOverride(const QString &commandId);
    bool hasOverride(const QString &commandId) const;
    QHash<QString, QString> overrides() const { return m_overrides; }
    void setOverrides(const QHash<QString, QString> &overrides);

    QString sequenceFor(const QString &commandId) const;
    QString defaultSequenceFor(const QString &commandId) const { return m_defaults.value(commandId); }
    // 快捷键的 when 表达式（VSCode IKeybindingItem.when）：只存串，求值归命令层。
    QString whenFor(const QString &commandId) const { return m_when.value(commandId); }
    QHash<QString, QString> bindings() const;
    QStringList commandIds() const;

    QList<KeybindingConflict> conflicts() const;

    // 规范化后的展示串；无效键位返回空串。
    static QString normalize(const QString &sequence);
    static bool isChord(const QString &sequence);
    static QStringList chordSteps(const QString &sequence);

private:
    QHash<QString, QString> m_defaults;
    QHash<QString, QStringList> m_secondaries;
    QHash<QString, QString> m_overrides;
    QHash<QString, QString> m_when;
};

// === 以下逐项对位 keybindingsRegistry.ts 具名契约 ===
// keycode → int、ContextKeyExpression → QString、ICommandHandler → std::function 承载。

// 对位基准 :27 IKeybindings。
struct IKeybindings
{
    std::optional<int> primary;
    std::optional<QList<int>> secondary;
    struct Platform
    {
        int primary;
        std::optional<QList<int>> secondary;
    };
    std::optional<Platform> win;
    std::optional<Platform> linux;
    std::optional<Platform> mac;
};

// 对位基准 :14 IKeybindingItem。
struct IKeybindingItem
{
    std::optional<int> keybinding; // Keybinding | null
    std::optional<QString> command;
    QVariant commandArgs;
    QString when; // ContextKeyExpression
    int weight1 = 0;
    int weight2 = 0;
    std::optional<QString> extensionId;
    bool isBuiltinExtension = false;
    std::optional<bool> systemWide;
};

// 对位基准 :60 IExtensionKeybindingRule。
struct IExtensionKeybindingRule
{
    std::optional<int> keybinding;
    QString id;
    QVariant args;
    int weight = 0;
    QString when;
    std::optional<QString> extensionId;
    std::optional<bool> isBuiltinExtension;
};

// 对位基准 :70 KeybindingWeight（const enum）。
enum class KeybindingWeight
{
    EditorCore = 0,
    EditorContrib = 100,
    WorkbenchContrib = 200,
    SessionsContrib = 250,
    BuiltinExtension = 300,
    ExternalExtension = 400
};

// 对位基准 :79 ICommandAndKeybindingRule extends IKeybindingRule。
// 基类用本仓 IKeybindingRule 承载（字段名简化，语义对位）。
struct ICommandAndKeybindingRule : IKeybindingRule
{
    std::function<void()> handler; // ICommandHandler<Args>
    QVariant metadata;
};

// 对位基准 :87 IKeybindingAlias。
struct IKeybindingAlias
{
    QString command;
    QString source;
    QString when;
};

// 对位基准 :100 IKeybindingsRegistry。
struct IKeybindingsRegistry
{
    virtual ~IKeybindingsRegistry() = default;
    using Handle = std::unique_ptr<base::IDisposable>;
    virtual Handle registerKeybindingRule(const IKeybindingRule &rule) = 0;
    virtual void setExtensionKeybindings(const QList<IExtensionKeybindingRule> &rules) = 0;
    virtual Handle registerCommandAndKeybindingRule(const ICommandAndKeybindingRule &rule) = 0;
    virtual Handle registerKeybindingAlias(const IKeybindingAlias &alias) = 0;
    virtual QList<IKeybindingItem> getDefaultKeybindings() const = 0;
    virtual QList<IKeybindingItem> getDefaultKeybindingsForOS(int os) const = 0;
    virtual QList<IKeybindingAlias> getKeybindingAliases() const = 0;
};

// 对位基准 :113 KeybindingsRegistryImpl implements IKeybindingsRegistry。
// 本仓 KeybindingsRegistry 是实例承载；此处以组合方式提供接口实现面。
class KeybindingsRegistryImpl : public IKeybindingsRegistry
{
public:
    Handle registerKeybindingRule(const IKeybindingRule &rule) override { return m_inner.registerKeybindingRule(rule); }
    void setExtensionKeybindings(const QList<IExtensionKeybindingRule> &rules) override { m_extensionRules = rules; }
    Handle registerCommandAndKeybindingRule(const ICommandAndKeybindingRule &rule) override
    {
        return m_inner.registerKeybindingRule(static_cast<const IKeybindingRule &>(rule));
    }
    Handle registerKeybindingAlias(const IKeybindingAlias &alias) override
    {
        m_aliases.append(alias);
        return {};
    }
    QList<IKeybindingItem> getDefaultKeybindings() const override
    {
        QList<IKeybindingItem> out;
        for (const auto &item : m_inner.getDefaultKeybindings())
        {
            IKeybindingItem converted;
            converted.command = item.commandId;
            converted.when = item.when;
            converted.isBuiltinExtension = item.isBuiltin;
            out.append(converted);
        }
        return out;
    }
    QList<IKeybindingItem> getDefaultKeybindingsForOS(int) const override { return getDefaultKeybindings(); }
    QList<IKeybindingAlias> getKeybindingAliases() const override { return m_aliases; }

private:
    KeybindingsRegistry m_inner;
    QList<IExtensionKeybindingRule> m_extensionRules;
    QList<IKeybindingAlias> m_aliases;
};

} // namespace nextpilot::plotscope::commands

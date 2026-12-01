#pragma once

#include "CommandPalette.h"

#include <functional>

namespace nextpilot::plotscope::workbench {

// 快速访问 provider（对位 VSCode `IQuickAccessProvider`）：同一面板按输入前缀分派数据源。
// - prefix()      ：触发前缀，如 ">"（命令）、":"（行号）；default provider 返回空串。
// - placeholder() ：切换到该模式时输入框的提示文案。
// - provide()     ：按去前缀后的 query 实时产出候选，面板负责打分排序。
//
// 面板持 provider 裸指针，所有权归注册方（Workbench），不随面板析构。
class QuickAccessProvider
{
public:
    virtual ~QuickAccessProvider() = default;

    virtual QString prefix() const = 0;
    virtual QString placeholder() const = 0;
    virtual QList<CommandPalette::Item> provide(const QString &query) = 0;
};

// lambda 适配器：让工作台用闭包注册 default / > / : 三个 provider，
// 不必为每种模式造一个子类。对位 VSCode 各 contrib 注册自己的 provider 实例。
class LambdaQuickAccessProvider final : public QuickAccessProvider
{
public:
    LambdaQuickAccessProvider(QString prefix, QString placeholder,
                              std::function<QList<CommandPalette::Item>(const QString &)> provider)
        : m_prefix(std::move(prefix)), m_placeholder(std::move(placeholder)), m_provider(std::move(provider))
    {
    }

    QString prefix() const override { return m_prefix; }
    QString placeholder() const override { return m_placeholder; }
    QList<CommandPalette::Item> provide(const QString &query) override
    {
        return m_provider ? m_provider(query) : QList<CommandPalette::Item>();
    }

private:
    QString m_prefix;
    QString m_placeholder;
    std::function<QList<CommandPalette::Item>(const QString &)> m_provider;
};

} // namespace nextpilot::plotscope::workbench

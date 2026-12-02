#pragma once

// VSCode `ICommandService` 对位：命令的注册、执行与元数据都在 platform/commands，
// 不再由 workbench 的 ICommands 反向定义（platform 不认识 workbench）。
//
// 命令 = handler（`CommandsRegistry`）+ 展示元数据（同 id 空间）；元数据只描述
// 标题/分类/图标/when/shortcut，供菜单、命令面板、快捷键编辑器读取。

#include "base/common/Result.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include <functional>

namespace nextpilot::plotscope::commands {

using CommandHandler = std::function<nextpilot::plotscope::foundation::Result<QVariant>(const QVariantMap &args)>;

// VSCode `ICommandHandlerDescription`：命令的展示元数据（不是菜单项）。
struct CommandMetadata
{
    QString id;
    QString title;
    QString category;
    QString icon;
    QString when;
    QString shortcut;
    QString provider;
    bool checkable = false; // 切换态按钮（网格/边框/图例/工具模式）
    bool large = false;     // 显式主入口（Ribbon 大按钮）
    QString galleryGroup;   // 非空则进图库，按组名聚合
    std::function<QString()> disabledReason;
};

class ICommandService
{
public:
    virtual ~ICommandService() = default;

    // 返回 false 表示 id 已被占用（先到者为准），调用方据此决定是否覆盖/报错。
    virtual bool registerCommand(const QString &id, CommandHandler handler) = 0;
    virtual bool unregisterCommand(const QString &id) = 0;
    virtual nextpilot::plotscope::foundation::Result<QVariant> executeCommand(const QString &id,
                                                                              const QVariantMap &args) = 0;

    virtual bool addCommandMetadata(const CommandMetadata &metadata) = 0;
    virtual int removeCommandMetadata(const QString &owner) = 0;
    // 返回值指向注册表内部存储，仅在下次 add/removeCommandMetadata 前有效；勿长期持有。
    virtual const CommandMetadata *getCommandMetadata(const QString &id) const = 0;
    virtual QList<CommandMetadata> commandMetadata() const = 0;
};

} // namespace nextpilot::plotscope::commands

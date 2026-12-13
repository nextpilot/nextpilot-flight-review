#pragma once

// 对位 VSCode workbench/services/workingCopy/common/workingCopyService.ts（IWorkingCopyService
// 契约 + WorkingCopyService 实现）与 common/workingCopy.ts（IWorkingCopy / IWorkingCopyIdentifier）。
//
// 职责：统一登记"可编辑的工作副本"（本仓=打开的编辑器输入），跟踪脏态，转发事件。
// 备份服务（WorkingCopyBackupService）据此在内容变化时落盘、保存后丢弃备份。
// C++ 承载：Promise → 同步返回；Event → Qt signal；IDisposable → std::unique_ptr<base::IDisposable>；
// URI → QString。方法名逐字对齐基准。
// 基准：vs/workbench/services/workingCopy/common/workingCopyService.ts:25/149-350；
//       vs/workbench/services/workingCopy/common/workingCopy.ts:85/115。

#include "base/common/lifecycle.h"
#include "workbench/services/workingCopy/common/workingCopyBackupService.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>
#include <memory>
#include <optional>

namespace nextpilot::plotscope::workbench {

// 对位基准 SaveReason（workbench/common/editor.ts:713）：保存原因。
// 逐字对齐基准枚举值 1-4（EXPLICIT 用户显式、AUTO 定时自动、FOCUS_CHANGE 焦点切换、WINDOW_CHANGE 窗口切换）。
enum class SaveReason
{
    Explicit = 1,
    Auto = 2,
    FocusChange = 3,
    WindowChange = 4
};

// 对位基准 SaveSource（editor.ts:736 SaveSource = string）：保存请求来源。
using SaveSource = QString;

// 对位基准 IWorkingCopySaveEvent（workingCopy.ts:103）：onDidSave 事件载荷。
struct IWorkingCopySaveEvent
{
    std::optional<SaveReason> reason;
    std::optional<SaveSource> source;
};

// 对位基准 IWorkingCopy（workingCopy.ts:115）：可编辑工作副本的最小契约。
// 本仓由打开编辑器的 EditorInput 适配而来（适配层在工作台装配处注入）。
class IWorkingCopy
{
public:
    virtual ~IWorkingCopy() = default;
    virtual IWorkingCopyIdentifier identifier() const = 0; // typeId + resource
    virtual QString name() const = 0;
    virtual bool isDirty() const = 0;
    virtual bool isModified() const { return isDirty(); }
    // 供备份落盘取内容：返回当前未保存内容（对位基准 workingCopy.backup() 的 content）。
    virtual QByteArray backupContent() const = 0;
    // 崩溃恢复回填：把 resolve 出的备份内容写回工作副本并标脏。
    // C++ 承载形式差异：基准由 working copy 自己的 resolve() 经 backupService 读回；
    // 本仓由 tracker 读出后同步注入（无 Promise），功能结果一致（内容恢复 + 脏态呈现）。
    virtual bool applyBackupContent(const QByteArray &content)
    {
        Q_UNUSED(content);
        return false;
    }
    // 对位基准 workingCopy.onDidSave（workingCopy.ts:159）：基准是事件而非可调用方法。
    // C++ 承载为保存成功后由保存链路调 WorkingCopyService::notifySaved(wc, event) 统一 fire
    // didSave（同 notifyChanged 范式）；不在 IWorkingCopy 上放可覆写的 notifySaved 方法
    // （无调用方与覆写方）。
};

// 对位基准 IWorkingCopyService（workingCopyService.ts:25）+ WorkingCopyService 实现。
// 进程级单例，注册表以 (resource,typeId) 去重（同基准 mapResourceToWorkingCopies）。
class WorkingCopyService : public QObject
{
    Q_OBJECT
public:
    static WorkingCopyService &instance();

    // 对位基准 registerWorkingCopy（:183）：同 resource+typeId 重复登记拒绝（返回 nullptr）。
    // 成功返回 IDisposable 撤销登记（对位基准 toDisposable 触发 onDidUnregister）。
    std::unique_ptr<base::IDisposable> registerWorkingCopy(IWorkingCopy *workingCopy);

    // 对位基准 onDidRegister/onDidUnregister/onDidChangeDirty/onDidChangeContent/onDidSave。
Q_SIGNALS:
    void didRegister(IWorkingCopy *workingCopy);
    void didUnregister(IWorkingCopy *workingCopy);
    void didChangeDirty(IWorkingCopy *workingCopy);
    void didChangeContent(IWorkingCopy *workingCopy);
    // 对位基准 onDidSave: Event<IWorkingCopySaveEvent>（workingCopyService.ts:55/169/203）。
    void didSave(IWorkingCopy *workingCopy, const IWorkingCopySaveEvent &event);

public:
    // 对位基准 dirtyCount/dirtyWorkingCopies/hasDirty/workingCopies（:320-344）。
    int dirtyCount() const;
    QVector<IWorkingCopy *> dirtyWorkingCopies() const;
    bool hasDirty() const;
    QVector<IWorkingCopy *> workingCopies() const;

    // 对位基准 isDirty(resource, typeId?)（:97）。
    bool isDirty(const QString &resource, const QString &typeId = QString()) const;

    // 对位基准 has/get/getAll（:106/130/136）。
    bool has(const IWorkingCopyIdentifier &identifier) const;
    bool has(const QString &resource) const;
    IWorkingCopy *get(const IWorkingCopyIdentifier &identifier) const;
    QVector<IWorkingCopy *> getAll(const QString &resource) const;

    // 供适配层在内容/脏态变化时驱动事件（对位基准 workingCopy 的 onDidChangeContent/onDidChangeDirty）。
    void notifyChanged(IWorkingCopy *workingCopy);
    // 供保存链路在保存成功后驱动 didSave（对位基准 service 转发 workingCopy.onDidSave）。
    void notifySaved(IWorkingCopy *workingCopy, const IWorkingCopySaveEvent &event = {});

private:
    WorkingCopyService();
    void unregisterWorkingCopy(IWorkingCopy *workingCopy);

    QVector<IWorkingCopy *> m_workingCopies;
    QHash<QString, QVector<IWorkingCopy *>> m_byResource;
};

} // namespace nextpilot::plotscope::workbench

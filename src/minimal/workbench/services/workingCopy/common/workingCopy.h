#pragma once

// 对位 VSCode `vs/workbench/services/workingCopy/common/workingCopy.ts`（1.148.0）的 C++ 契约面：
// IWorkingCopyIdentifier（:85）/ IWorkingCopySaveEvent（:103）/ IWorkingCopy（:115）。
// 本文件只承载"可编辑工作副本"的身份与保存事件契约；登记表与备份落盘分别在
// workingCopyService.h / workingCopyBackup.h（基准同名文件各自承载）。
//
// C++ 承载差异（合法例外）：URI → QString；Event<T> → 回调/Qt 信号（实现侧）；
//   Promise → 同步返回。

#include "workbench/common/editor.h" // SaveReason / SaveSource 归位基准 editor.ts

#include <QByteArray>
#include <QString>

#include <optional>

namespace nextpilot::plotscope::workbench {

// 对位基准 IWorkingCopyIdentifier（workingCopy.ts:85）：typeId + resource 唯一确定一个 working copy。
struct IWorkingCopyIdentifier
{
    QString typeId;
    QString resource;
    bool operator==(const IWorkingCopyIdentifier &other) const
    {
        return typeId == other.typeId && resource == other.resource;
    }
};

// 对位基准 IWorkingCopySaveEvent（workingCopy.ts:103）：onDidSave 事件载荷。
struct IWorkingCopySaveEvent
{
    std::optional<SaveReason> reason;
    std::optional<SaveSource> source;
};

// 对位基准 IWorkingCopy（workingCopy.ts:127）：可编辑工作副本的最小契约。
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

} // namespace nextpilot::plotscope::workbench

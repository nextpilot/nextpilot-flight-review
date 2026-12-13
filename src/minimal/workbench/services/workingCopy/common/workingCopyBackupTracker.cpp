#include "workingCopyBackupTracker.h"

#include "workbench/common/editor.h" // DEFAULT_EDITOR_ASSOCIATION（默认编辑器 id）
#include "workbench/services/editor/common/editorService.h"
#include "workbench/services/workingCopy/common/workingCopyBackupService.h"

namespace nextpilot::plotscope::workbench {

WorkingCopyBackupTracker &WorkingCopyBackupTracker::instance()
{
    static WorkingCopyBackupTracker tracker;
    return tracker;
}

WorkingCopyBackupTracker::WorkingCopyBackupTracker()
{
    // 对位基准 registerListeners：合并到一个防抖定时器，避免逐键写盘（对位
    // scheduleBackup 的 delayed 分支 + cancelPendingBackupOperation）。
    m_backupTimer.setSingleShot(true);
    connect(&m_backupTimer, &QTimer::timeout, this, [this]() {
        const QSet<IWorkingCopy *> snapshot = m_pending;
        // 对位基准 flushBackup 后 doClearPendingBackupOperation：flush 完即清 pending，
        // 避免已落盘的副本继续留在集合里、下次到点对已释放指针调用 isDirty()（UAF）。
        m_pending.clear();
        for (IWorkingCopy *wc : snapshot)
            flushBackup(wc);
    });
}

void WorkingCopyBackupTracker::setEditorService(IEditorService *editor) { m_editor = editor; }

void WorkingCopyBackupTracker::setWorkingCopyService(WorkingCopyService *workingCopies)
{
    if (m_workingCopies == workingCopies)
        return;
    // 对位基准 registerListeners 的 onDidChangeDirty / onDidChangeContent 订阅。
    if (m_workingCopies)
    {
        disconnect(m_workingCopies, &WorkingCopyService::didRegister, this, nullptr);
        disconnect(m_workingCopies, &WorkingCopyService::didUnregister, this, nullptr);
        disconnect(m_workingCopies, &WorkingCopyService::didChangeDirty, this, nullptr);
        disconnect(m_workingCopies, &WorkingCopyService::didChangeContent, this, nullptr);
        disconnect(m_workingCopies, &WorkingCopyService::didSave, this, nullptr);
    }
    m_workingCopies = workingCopies;
    if (m_workingCopies)
    {
        connect(m_workingCopies, &WorkingCopyService::didUnregister, this, &WorkingCopyBackupTracker::onDidUnregister);
        connect(m_workingCopies, &WorkingCopyService::didChangeDirty, this,
                &WorkingCopyBackupTracker::onDidChangeDirty);
        connect(m_workingCopies, &WorkingCopyService::didChangeContent, this,
                &WorkingCopyBackupTracker::onDidChangeContent);
        connect(m_workingCopies, &WorkingCopyService::didSave, this, &WorkingCopyBackupTracker::onDidSave);
    }
}

void WorkingCopyBackupTracker::setBackupDelay(int msec) { m_backupDelay = msec; }

void WorkingCopyBackupTracker::onDidUnregister(IWorkingCopy *workingCopy)
{
    // 对位基准 onDidUnregister：工作副本注销（编辑器关闭/输入丢弃）时无条件撤销 pending，
    // 杜绝 m_pending 持有已释放的裸指针。备份是否保留由调用方（保存/显式丢弃）决定，
    // 这里只摘 pending，不 discardBackup——注销时副本可能仍是脏的（崩溃恢复前关闭）。
    if (!workingCopy)
        return;
    m_pending.remove(workingCopy);
    if (m_pending.isEmpty())
        m_backupTimer.stop();
}

void WorkingCopyBackupTracker::onDidChangeContent(IWorkingCopy *workingCopy)
{
    // 对位基准 onDidChangeContent：内容变化对脏副本调度备份。
    if (workingCopy && workingCopy->isDirty())
        scheduleBackup(workingCopy);
}

void WorkingCopyBackupTracker::onDidChangeDirty(IWorkingCopy *workingCopy)
{
    // 对位基准 onDidChangeDirty：脏 → scheduleBackup；干净 → discardBackup。
    if (!workingCopy)
        return;
    const IWorkingCopyIdentifier id = workingCopy->identifier();
    // 对位基准 onDidUnregister：已注销的副本撤销备份，绝不再调度（避免悬空指针）。
    const bool stillRegistered = m_workingCopies ? m_workingCopies->has(id) : true;
    if (workingCopy->isDirty() && stillRegistered)
    {
        scheduleBackup(workingCopy);
    }
    else
    {
        m_pending.remove(workingCopy);
        WorkingCopyBackupService::instance().discardBackup(id);
        if (m_pending.isEmpty())
            m_backupTimer.stop();
    }
}

void WorkingCopyBackupTracker::onDidSave(IWorkingCopy *workingCopy, const IWorkingCopySaveEvent &event)
{
    Q_UNUSED(event);
    if (!workingCopy)
        return;
    // 对位基准 onDidSave：保存成功 → 撤销待写备份并丢弃已落备份。
    // 真实价值：防抖窗口内（如 1000ms）用户保存，定时器到点本会把旧内容写回备份，
    // 这里先从 pending 摘除，杜绝该竞态。reason/source 留给消费者，本 tracker 不区分。
    const IWorkingCopyIdentifier id = workingCopy->identifier();
    m_pending.remove(workingCopy);
    WorkingCopyBackupService::instance().discardBackup(id);
    if (m_pending.isEmpty())
        m_backupTimer.stop();
}

void WorkingCopyBackupTracker::scheduleBackup(IWorkingCopy *workingCopy)
{
    // 对位基准 scheduleBackup：延迟创建备份（打字时不频繁写盘），同一副本去重。
    m_pending.insert(workingCopy);
    m_backupTimer.start(m_backupDelay);
}

void WorkingCopyBackupTracker::flushBackup(IWorkingCopy *workingCopy)
{
    if (!workingCopy || !workingCopy->isDirty())
        return;
    const IWorkingCopyIdentifier id = workingCopy->identifier();
    WorkingCopyBackupService::instance().backup(id, workingCopy->backupContent());
}

void WorkingCopyBackupTracker::joinBackups()
{
    // 对位基准 onWillShutdown → joinBackups()：停表并同步冲刷全部 pending，确保落盘。
    m_backupTimer.stop();
    const QSet<IWorkingCopy *> snapshot = m_pending;
    for (IWorkingCopy *wc : snapshot)
        flushBackup(wc);
    m_pending.clear();
}

int WorkingCopyBackupTracker::restoreBackups()
{
    // 对位基准 resolveBackupsToRestore + restoreBackups：枚举备份 → 重建编辑器 → resolve 回填。
    auto &backup = WorkingCopyBackupService::instance();
    const QVector<IWorkingCopyIdentifier> backups = backup.getBackups();
    int restored = 0;
    for (const IWorkingCopyIdentifier &id : backups)
    {
        IResourceEditorInput ref;
        ref.resource = id.resource;
        // 备份 identifier 的 typeId 即编辑器 viewType（默认编辑器归位后为
        // DEFAULT_EDITOR_ASSOCIATION.id）；恢复时按它定位/重建编辑器（对位基准 handler.handles）。
        // 持久化 id 变更：空 typeId 兜底 + 旧值 editor.scintilla 读时映射到默认 id（不写回备份），
        // 与 editorResolverService 的关联迁移对称，避免旧备份恢复断链。
        QString viewType = id.typeId.isEmpty() ? QString::fromLatin1(DEFAULT_EDITOR_ASSOCIATION.id) : id.typeId;
        if (viewType == QLatin1String("editor.scintilla"))
            viewType = QString::fromLatin1(DEFAULT_EDITOR_ASSOCIATION.id);

        // 对位基准 handler.isOpen：备份资源已有打开的编辑器则直接复用，否则 createEditor+openEditors。
        IWorkingCopy *wc = m_editor ? m_editor->workingCopyFor(ref) : nullptr;
        if (!wc && m_editor)
        {
            QWidget *view = m_editor->openEditor(viewType, ref);
            if (view)
                wc = m_editor->workingCopyFor(ref);
        }
        if (!wc)
            continue; // 无对应编辑器类型（如备份来自不参与恢复的输入），跳过。

        // 对位基准 editor.resolve()：resolve 备份内容并回填模型，标脏呈现未保存态。
        IResolvedWorkingCopyBackup resolved;
        if (!backup.resolve(id, resolved))
            continue;
        if (wc->applyBackupContent(resolved.value))
            ++restored;
    }
    return restored;
}

} // namespace nextpilot::plotscope::workbench

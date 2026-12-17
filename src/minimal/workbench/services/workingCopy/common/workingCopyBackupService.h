#pragma once

// 对位 VSCode workbench/services/workingCopy/common/workingCopyBackup.ts（IWorkingCopyBackupService
// 契约）与 common/workingCopyBackupService.ts（WorkingCopyBackupService 落盘实现）。
//
// 崩溃恢复：把脏 working copy 的内容写到 <userDataDir>/User/Backups/<workspaceId>/<scheme>/<hash>，
// 下次启动可枚举/读取并恢复。基准文件格式为 preamble（resource + ' ' + JSON{meta,typeId} + '\n'）
// 后接原始内容；C++ 以 QByteArray 承载 VSBuffer，同步返回承载 Promise，Event → Qt signal。
// IWorkingCopyIdentifier（typeId + resource）以 QString 承载 URI（本仓语言差异，见 editorInput.h）。
// 基准：vs/workbench/services/workingCopy/common/workingCopyBackup.ts:37；
//       vs/workbench/services/workingCopy/common/workingCopyBackupService.ts:225-342/411-530/645-675。

#include "workbench/services/workingCopy/common/workingCopy.h" // IWorkingCopyIdentifier

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QVector>

#include <functional>

namespace nextpilot::plotscope::workbench {

// IWorkingCopyIdentifier 归位基准 workingCopy.ts（同目录 workingCopy.h），本文件 include 转发。

// 对位基准 IResolvedWorkingCopyBackup（workingCopyBackup.ts:15）：解析后的备份 = value + meta。
struct IResolvedWorkingCopyBackup
{
    QByteArray value;
    QByteArray meta; // 对位 JSON meta（含 typeId），C++ 以原始 JSON 字节承载
};

// 可注入的备份目录解析回调（对位基准构造注入 environmentService.userRoamingDataHome +
// contextService.getWorkspace().id）。装配期注入，避免备份服务反向依赖 environment/workspace 层。
using BackupHomeProvider = std::function<QString()>;

// 对位基准 IWorkingCopyBackupService（workingCopyBackup.ts:37）+ WorkingCopyBackupService 实现。
// 进程级单例 instance()（同 search/history/debug 惯例），由 workbench 装配期注入备份根目录。
class WorkingCopyBackupService : public QObject
{
    Q_OBJECT
public:
    static WorkingCopyBackupService &instance();

    // 装配期注入（对位基准构造器 userRoamingDataHome + workspace.id 拼出 backupWorkspaceHome）。
    void setBackupHomeProvider(BackupHomeProvider provider);

    // 对位基准 hasBackupSync（workingCopyBackup.ts:47）：同步查是否存在指定备份。
    // versionId/meta 在 C++ 无对应承载（备份文件内容即版本），保留默认参数对齐调用形态。
    bool hasBackupSync(const IWorkingCopyIdentifier &identifier, int versionId = -1) const;

    // 对位基准 getBackups（:57）：枚举当前工作区全部备份标识符。
    QVector<IWorkingCopyIdentifier> getBackups() const;

    // 对位基准 resolve（:64）：读取备份内容；不存在或文件损坏返回 false。
    bool resolve(const IWorkingCopyIdentifier &identifier, IResolvedWorkingCopyBackup &out) const;

    // 对位基准 backup（:70）：写入备份。content 为 UTF-8/原始字节；preamble 由本服务生成。
    // 返回 false 表示写失败（基准 Promise reject）。
    bool backup(const IWorkingCopyIdentifier &identifier, const QByteArray &content, int versionId = -1);

    // 对位基准 discardBackup（:76）：丢弃单个备份。
    bool discardBackup(const IWorkingCopyIdentifier &identifier);

    // 对位基准 discardBackups（:83）：丢弃全部备份；except 非空时保留这些标识符。
    bool discardBackups(const QVector<IWorkingCopyIdentifier> &except = {});

    // 备份根目录（<backupHome>/Backups/<workspaceId>）；测试可注入临时目录。
    QString backupWorkspaceHome() const;

private:
    WorkingCopyBackupService();
    // 对位基准 toBackupResource（workingCopyBackupService.ts:562）：<home>/<scheme>/<hash>。
    QString backupFilePath(const IWorkingCopyIdentifier &identifier) const;
    // 对位基准 hashIdentifier（:645）：typeId 参与哈希，file scheme 用 fsPath。
    static QString hashIdentifier(const IWorkingCopyIdentifier &identifier);
    // 对位基准 createPreamble（:341）：resource + ' ' + JSON{meta,typeId} + '\n'。
    static QByteArray createPreamble(const IWorkingCopyIdentifier &identifier);

    BackupHomeProvider m_backupHomeProvider;
};

} // namespace nextpilot::plotscope::workbench

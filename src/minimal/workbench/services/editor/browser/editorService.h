#pragma once

// 编辑器服务（VSCode 对位 workbench 侧 `EditorService`）：声明读回 + createEditor
// 转发 + 中央区页签摆放（摆放经 `Layout`），复用的 widget 簿记在本类内部。

#include "workbench/services/editor/common/editorService.h"
#include "workbench/services/editor/common/editorResolverService.h"

#include "workbench/common/editor/editorInput.h"

#include <QHash>
#include <QList>
#include <QPointer>

#include <memory>

class QMainWindow;
class QWidget;

namespace nextpilot::plotscope {
namespace notification {
class INotificationService;
}
namespace storage {
class IStorageService;
}
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::workbench {

class EditorPart;
class Layout;

class EditorService final : public nextpilot::plotscope::workbench::IEditorService
{
public:
    EditorService(nextpilot::plotscope::workbench::IEditorResolverService &resolver, Layout *layout, EditorPart *editor,
                  QMainWindow *window, nextpilot::plotscope::notification::INotificationService *notifier = nullptr,
                  nextpilot::plotscope::storage::IStorageService *storage = nullptr);

    QList<nextpilot::plotscope::workbench::IWebviewEditor> customEditors() const override;
    QString editorViewTypeFor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const override;
    nextpilot::plotscope::workbench::CustomTextEditorProvider *providerFor(const QString &viewType) const override;
    QWidget *openEditor(const QString &viewType,
                        const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    QWidget *openEditor(const nextpilot::plotscope::workbench::EditorInputPtr &input) override;
    bool refForView(QWidget *view, QString *viewType,
                    nextpilot::plotscope::workbench::IResourceEditorInput *ref) const override;
    QList<nextpilot::plotscope::workbench::OpenedEditor> openedEditors() const override;
    workbench::IWorkingCopy *
    workingCopyFor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const override;
    bool save(const nextpilot::plotscope::workbench::EditorInputPtr &input) override;
    nextpilot::plotscope::workbench::EditorInputPtr
    saveAs(const nextpilot::plotscope::workbench::EditorInputPtr &input,
           const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;

private:
    // 清掉已经不在任何组的视图（销毁或被关掉都算）；资源所有视图都关掉后一并丢弃共享输入，
    // 下次打开重新读盘/重建模型。
    void pruneViews(const QString &refKey);
    // 视图是否还在某个组里开着。页签关掉后控件未必销毁（中央区可能只隐藏），只能现查。
    bool viewIsOpen(QWidget *view) const;

    QString titleFor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, const QString &viewType) const;

    // 对位基准 doHandleConflictingDefaults（browser:960-996）：打开后若资源有多个默认候选、
    // 且用户尚未就当前编辑器做过选择，弹 warning prompt（Configure Default / Keep X），
    // 并把当前候选写入存储表示"已选过"；X 关闭同样写存储。
    void handleConflictingDefault(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                  const QString &viewType);

private:
    nextpilot::plotscope::workbench::IEditorResolverService &m_resolver;
    Layout *m_layout = nullptr;
    EditorPart *m_editor = nullptr;                                                 // 借用
    QMainWindow *m_window = nullptr;                                                // 借用
    nextpilot::plotscope::notification::INotificationService *m_notifier = nullptr; // 借用，可空
    nextpilot::plotscope::storage::IStorageService *m_storage = nullptr;            // 借用，可空

    // 资源键（viewType + resource + mime）→ 共享输入；provider 不支持共享时为空。
    QHash<QString, std::shared_ptr<nextpilot::plotscope::workbench::EditorInput>> m_inputByRef;
    // 资源键 → 已打开的视图（同一资源可能在多个组各一份）；视图被关后 QPointer 失效。
    QHash<QString, QList<QPointer<QWidget>>> m_viewsByRef;
};

} // namespace nextpilot::plotscope::workbench

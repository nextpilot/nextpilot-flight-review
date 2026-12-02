#pragma once

// 编辑器服务（VSCode 对位 workbench 侧 `EditorService`）：声明读回 + createEditor
// 转发 + 中央区页签摆放（摆放经 `Layout`），复用的 widget 簿记在本类内部。

#include "IEditorService.h"

#include "workbench/common/editor/IEditorInput.h"

#include <QHash>
#include <QList>
#include <QPointer>

#include <memory>

class QMainWindow;
class QWidget;

namespace nextpilot::plotscope::workbench {
class ViewRegistry;
}

namespace nextpilot::plotscope::workbench {

class EditorPart;
class Layout;

class EditorService final : public nextpilot::plotscope::workbench::IEditorService
{
public:
    EditorService(nextpilot::plotscope::workbench::ViewRegistry &views, Layout *layout, EditorPart *editor,
                  QMainWindow *window);

    QList<nextpilot::plotscope::workbench::ContributedCustomEditor> customEditors() const override;
    QString editorViewTypeFor(const nextpilot::plotscope::workbench::ResourceRef &ref) const override;
    nextpilot::plotscope::workbench::IEditorProvider *providerFor(const QString &viewType) const override;
    QWidget *openEditor(const QString &viewType, const nextpilot::plotscope::workbench::ResourceRef &ref) override;

private:
    // 清掉已经不在任何组的视图（销毁或被关掉都算）；资源所有视图都关掉后一并丢弃共享输入，
    // 下次打开重新读盘/重建模型。
    void pruneViews(const QString &refKey);
    // 视图是否还在某个组里开着。页签关掉后控件未必销毁（中央区可能只隐藏），只能现查。
    bool viewIsOpen(QWidget *view) const;

    QString titleFor(const nextpilot::plotscope::workbench::ResourceRef &ref, const QString &viewType) const;

private:
    nextpilot::plotscope::workbench::ViewRegistry &m_views;
    Layout *m_layout = nullptr;
    EditorPart *m_editor = nullptr;  // 借用
    QMainWindow *m_window = nullptr; // 借用

    // 资源键（viewType + uri + mime）→ 共享输入；provider 不支持共享时为空。
    QHash<QString, std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput>> m_inputByRef;
    // 资源键 → 已打开的视图（同一资源可能在多个组各一份）；视图被关后 QPointer 失效。
    QHash<QString, QList<QPointer<QWidget>>> m_viewsByRef;
};

} // namespace nextpilot::plotscope::workbench

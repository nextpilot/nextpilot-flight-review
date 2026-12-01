#pragma once

#include "workbench/common/editor/ResourceRef.h"

#include <QPlainTextEdit>

#include <functional>

namespace nextpilot::plotscope::workbench::files {

// 内置文本编辑器页面。对位 VSCode `workbench/contrib/files/browser/editor/textEditor`：
// 可编辑、打开即载入、Ctrl+S 保存同一文件、修改即脏。
// 视图只负责页面；推荐/回退/诊断由 FileExplorerView 走工作台编辑器链路。
class TextEditorWidget final : public QPlainTextEdit
{
public:
    explicit TextEditorWidget(const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent = nullptr);

    QString filePath() const { return m_path; }
    bool isDirty() const { return m_dirty; }
    bool load();
    bool save();
    void setDirtyCallback(std::function<void(bool)> callback);

private:
    void markDirtyFromEdit();
    void showUnavailable(const QString &message);

    QString m_path;
    bool m_dirty = false;
    bool m_loading = false;
    std::function<void(bool)> m_dirtyCallback;
};

} // namespace nextpilot::plotscope::workbench::files

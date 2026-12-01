#pragma once

#include "AbstractTextEditor.h"

#include "workbench/common/editor/ResourceRef.h"

#include <functional>

namespace nextpilot::plotscope::workbench::files {

// 文本文件编辑器页面。对位 VSCode `TextFileEditor`
// （`vs/workbench/contrib/files/browser/editors/textFileEditor.ts`）：
// 可编辑、打开即载入、Ctrl+S 保存同一文件、修改即脏。
// 继承 AbstractTextEditor，只在其上补文件语义；视图能力全在基类。
// 推荐/回退/诊断由 FileExplorerView 走工作台编辑器链路。
class TextFileEditor final : public AbstractTextEditor
{
public:
    explicit TextFileEditor(const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent = nullptr,
                            IThemeService *theme = nullptr);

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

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
    nextpilot::plotscope::workbench::ResourceRef resourceRef() const { return m_ref; }
    bool isDirty() const { return m_dirty; }
    bool load();
    bool save();
    void setDirtyCallback(std::function<void(bool)> callback);
    // 落盘后回调：provider 据此把共享模型与同资源的其它视图一起清脏（保存的唯一通知口）。
    void setSavedCallback(std::function<void()> callback);

    // 由共享模型重置本视图（不动脏态归属，也不触发编辑回调）。
    void applyModelText(const QString &text);
    // 保存完成后的静默清脏（不改内容、不回调）。
    void markSaved();
    // 模型不可用（文件不存在/过大/读失败）时展示只读提示。
    void applyUnavailable(const QString &message);
    // 模型脏态同步到本视图（只改呈现，不回调）。
    void setModelDirty(bool dirty);

private:
    void markDirtyFromEdit();
    void showUnavailable(const QString &message);

    nextpilot::plotscope::workbench::ResourceRef m_ref;
    QString m_path;
    bool m_dirty = false;
    bool m_loading = false;
    std::function<void(bool)> m_dirtyCallback;
    std::function<void()> m_savedCallback;
};

} // namespace nextpilot::plotscope::workbench::files

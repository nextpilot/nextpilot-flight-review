#pragma once

#include "workbench/common/editor/IEditorProvider.h"

#include <QHash>
#include <QPointer>

#include <functional>

namespace nextpilot::plotscope::workbench {
class IThemeService;
}

namespace nextpilot::plotscope::workbench::files {

class TextFileEditor;

// 内置文本编辑器 provider。对位 VSCode 内置 text editor：声明由
// `workbench.editor.text` 提供，运行层只负责页面工厂、保存与脏状态。
class TextEditorProvider final : public nextpilot::plotscope::workbench::IEditorProvider
{
public:
    explicit TextEditorProvider(nextpilot::plotscope::workbench::IThemeService *theme = nullptr);
    ~TextEditorProvider() override;

    bool canOpen(const nextpilot::plotscope::workbench::ResourceRef &ref) const override;
    QWidget *createEditor(const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent) override;
    bool save(const nextpilot::plotscope::workbench::ResourceRef &ref) override;
    bool isDirty() const override;
    void setDirtyCallback(std::function<void(bool)> callback) override;
    bool readonly() const override { return false; }

    // 文本/Markdown/JSON/XML/YAML 等可读文本类型；二进制不接。
    static bool isTextMime(const QString &mime);

private:
    void wireDirtyCallback(TextFileEditor *editor);

    nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    QHash<QString, QPointer<TextFileEditor>> m_widgets;
    std::function<void(bool)> m_dirtyCallback;
};

} // namespace nextpilot::plotscope::workbench::files

#pragma once

#include "workbench/common/editor/IEditorProvider.h"

#include <QHash>
#include <QTimer>
#include <QList>
#include <QPointer>

#include <functional>
#include <memory>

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
    std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput>
    createInput(const nextpilot::plotscope::workbench::ResourceRef &ref) override;
    QWidget *createView(const std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput> &input,
                        const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent) override;
    bool save(const nextpilot::plotscope::workbench::ResourceRef &ref) override;
    bool isDirty() const override;
    void setDirtyCallback(std::function<void(bool)> callback) override;
    bool readonly() const override { return false; }

    // 文本/Markdown/JSON/XML/YAML 等可读文本类型；二进制不接。
    static bool isTextMime(const QString &mime);

private:
    class TextFileInput;
    void wireDirtyCallback(TextFileEditor *editor);
    void syncViews(TextFileEditor *source);
    // 把待同步的视图对齐到共享模型（防抖到点或需要立刻生效时调用）。
    void flushSync();
    // 清掉已销毁的视图；某资源的最后一个视图也没了就释放它的共享输入，下次打开重新读盘。
    void pruneWidgets(const QString &key, bool releaseInput);
    void emitDirty();
    TextFileInput *inputFor(const nextpilot::plotscope::workbench::ResourceRef &ref);

    nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    // 资源键（uri + mime）→ 共享模型；不支持共享的 provider 不产生输入。
    QHash<QString, std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput>> m_inputs;
    // 资源键 → 该资源的全部视图；同一资源可能在多个组各一份。
    QHash<QString, QList<QPointer<TextFileEditor>>> m_widgets;
    std::function<void(bool)> m_dirtyCallback;
    bool m_syncing = false;
    // 跨视图同步防抖：连续输入只同步一次，避免逐键 O(N) 拷贝卡 UI 线程。
    QTimer m_syncTimer;
    QString m_pendingKey;
    QPointer<TextFileEditor> m_pendingSource;
};

} // namespace nextpilot::plotscope::workbench::files

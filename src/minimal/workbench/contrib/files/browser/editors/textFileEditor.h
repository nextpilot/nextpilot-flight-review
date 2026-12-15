#pragma once

#include "workbench/common/editor/editorInput.h"

#include <QHash>
#include <QPoint>
#include <QPointer>
#include <QTimer>

#include <functional>

namespace nextpilot::plotscope::workbench {
class ILanguageService;
class IThemeService;
class IStatusbarService;
class IDebugService;
class IConfigurationService;
} // namespace nextpilot::plotscope::workbench
namespace nextpilot::plotscope::files {
class IFileService;
} // namespace nextpilot::plotscope::files
namespace nextpilot::plotscope::quickinput {
class IQuickInputService;
} // namespace nextpilot::plotscope::quickinput
namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
} // namespace nextpilot::plotscope::scintillaeditor

namespace nextpilot::plotscope::workbench::files {

// 内置文本编辑器（对位 VSCode workbench/contrib/files/browser/editors/textFileEditor.ts 的
// TextFileEditor）：本仓以 Scintilla 顶替 Monaco，故只承载「文本编辑器」身份与 provider 契约，
// 渲染控件在 editor/browser/widget/scintilla（对位基准 editor/browser/widget）。
// 契约形状对齐基准：provider 只负责创建（canOpen/createInput/createView），
// 保存与脏态下沉到 ScintillaEditorInput（对位 VSCode EditorInput.save/isDirty/onDidChangeDirty）。
// 语言归属由 ILanguageService 判定：本类只问"该资源是什么 languageId"。
using ::nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;

class TextFileEditor final : public ::nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    explicit TextFileEditor(::nextpilot::plotscope::workbench::IThemeService *theme,
                            ::nextpilot::plotscope::workbench::IStatusbarService *statusbar = nullptr,
                            ::nextpilot::plotscope::workbench::IDebugService *debug = nullptr,
                            ::nextpilot::plotscope::files::IFileService *fileService = nullptr,
                            ::nextpilot::plotscope::workbench::ILanguageService *languages = nullptr,
                            ::nextpilot::plotscope::workbench::IConfigurationService *configuration = nullptr,
                            std::function<void(const QPoint &screenPos)> contextMenuHandler = {},
                            ::nextpilot::plotscope::quickinput::IQuickInputService *quickInput = nullptr);

    bool canOpen(const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref) const override;
    QWidget *createEditor(const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;
    std::shared_ptr<::nextpilot::plotscope::workbench::EditorInput>
    createInput(const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    QWidget *createView(const std::shared_ptr<::nextpilot::plotscope::workbench::EditorInput> &input,
                        const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;
    bool save(const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool saveAs(const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool isDirty() const override;
    void setDirtyCallback(std::function<void(bool)> callback) override;
    // 对位基准 IWorkingCopyEditorHandler / WorkingCopyBackupTracker.restoreBackups 的读回面：
    // 按资源返回该 provider 已打开、可参与崩溃恢复的工作副本（本仓即共享 ScintillaEditorInput）。
    ::nextpilot::plotscope::workbench::IWorkingCopy *
    workingCopyFor(const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;

private:
    class ScintillaEditorInput;
    ScintillaEditorInput *inputFor(const ::nextpilot::plotscope::workbench::IResourceEditorInput &ref);
    void wireDirtyCallback(ScintillaEditorWidget *editor);
    // 跨视图同步（对位基准 TextFileWorkingCopy，仓内 §同文档多视图写死 150ms 防抖）：
    // 模型随编辑即时更新，视图间对齐防抖到点执行，保留其它视图选区与 undo 栈。
    void syncViews(ScintillaEditorWidget *source);
    void flushSync();
    void emitDirty();
    // 崩溃恢复回填：把备份内容单向写到该资源的全部视图并呈现未保存态（不回灌模型）。
    void applyBackupToViews(const QString &key, const QByteArray &content);

    ::nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    ::nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
    ::nextpilot::plotscope::workbench::IDebugService *m_debug = nullptr;
    // platform IFileService：文本读盘经它；空时回退本地 QFile（独立测试构造）。
    ::nextpilot::plotscope::files::IFileService *m_fileService = nullptr;
    // 语言判定面（对位 VSCode ILanguageService）；空时只认 MIME 兜底，不猜后缀。
    ::nextpilot::plotscope::workbench::ILanguageService *m_languages = nullptr;
    // 配置服务（对位 VSCode IConfigurationService）：读 editor.minimap.* 传给 widget。
    ::nextpilot::plotscope::workbench::IConfigurationService *m_configuration = nullptr;
    // 编辑区右键落点（对位 VSCode editor.onContextMenu → EditorContext）：createView 下发各 widget。
    std::function<void(const QPoint &screenPos)> m_contextMenuHandler;
    // quickAccess 服务（对位 VSCode breadcrumbs.useQuickPick=true 走 quickAccess）：createView 注入 handler。
    ::nextpilot::plotscope::quickinput::IQuickInputService *m_quickInput = nullptr;
    // 资源键（resource + mime）→ 共享输入 + 视图（同资源多组视图共用一份模型）。
    QHash<QString, std::shared_ptr<::nextpilot::plotscope::workbench::EditorInput>> m_inputs;
    QHash<QString, QList<QPointer<ScintillaEditorWidget>>> m_widgets;
    std::function<void(bool)> m_dirtyCallback;
    bool m_syncing = false;
    QTimer m_syncTimer;
    QString m_pendingKey;
    QPointer<ScintillaEditorWidget> m_pendingSource;
};

} // namespace nextpilot::plotscope::workbench::files

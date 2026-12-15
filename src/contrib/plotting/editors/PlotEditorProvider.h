#pragma once

#include "workbench/common/editor/editorInput.h"
#include "PlotEditorWidget.h" // DataProvider 嵌套类型
#include "base/common/asyncReference.h"
#include "editor/common/services/resolverService.h"

#include <QHash>
#include <QJsonObject>
#include <QPointer>
#include <QVector>

#include <memory>
#include <vector>

namespace nextpilot::plotscope::workbench {
class IThemeService;
}
namespace nextpilot::plotscope::editor {
class ITextModelService;
}

namespace nextpilot::plotscope::plot {

class PlotEditorWidget;

// 绘图文档输入：对位基准 CustomEditorInput（vs/workbench/contrib/customEditor/browser/customEditorInput.ts）
// 与它承载的 ICustomEditorModel，只取本仓需要的四语义：资源身份 / 脏态 / 保存 / 另存为。
// 文档 JSON 由 PlotEditorWidget 内存持有，输入只管"这份文档现在对应哪个资源"，
// 因此保存语义委托给已绑定的视图；视图未绑（输入刚建、视图未到）时视为不可保存。
class PlotDocumentInput final : public nextpilot::plotscope::workbench::EditorInput
{
public:
    PlotDocumentInput(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                      std::function<void(bool)> dirtyCallback);

    void bindEditor(PlotEditorWidget *editor) { m_editor = editor; }

    nextpilot::plotscope::workbench::IResourceEditorInput resource() const override { return m_ref; }
    bool isDirty() const override;
    void setDirtyCallback(std::function<void(bool)> callback) override { m_dirtyCallback = std::move(callback); }
    nextpilot::plotscope::workbench::EditorInputCapabilities capabilities() const override;
    bool save() override;
    nextpilot::plotscope::workbench::EditorInputPtr
    saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;

private:
    nextpilot::plotscope::workbench::IResourceEditorInput m_ref;
    QPointer<PlotEditorWidget> m_editor;
    std::function<void(bool)> m_dirtyCallback;
};

// 绘图页作为 customEditor provider：契约形状对齐 EditorProvider / ProtocolEditorProvider。
// 只接管 *.psplot，保存/脏标记/另存/只读四语义由 widget 实现。
class PlotEditorProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    explicit PlotEditorProvider(nextpilot::plotscope::workbench::IThemeService *theme);

    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const override;
    std::shared_ptr<nextpilot::plotscope::workbench::EditorInput>
    createInput(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;
    QWidget *createView(const std::shared_ptr<nextpilot::plotscope::workbench::EditorInput> &input,
                        const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;
    bool save(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool isDirty() const override;
    bool readonly() const override;
    void setDirtyCallback(std::function<void(bool)> callback) override;

    // Ribbon 命令作用于当前激活的绘图页：widget 获焦时回调记录。
    PlotEditorWidget *activeEditor() const { return m_activeEditor.data(); }
    // 游标时间上报（供状态栏项显示）；每个新建 editor 都挂上该回调。
    void setCursorTimeCallback(std::function<void(double)> callback) { m_cursorTimeCallback = std::move(callback); }
    // 数据注入点：宿主按 datasetOrigin + table.column 提供通道；每个新建 editor 都挂上。
    void setDataProvider(PlotEditorWidget::DataProvider provider) { m_dataProvider = std::move(provider); }
    // VSCode 契约注入：ITextModelService 把 dataset 通道虚拟文档解析成 ITextModel，
    // provider 由此构造 DataProvider；绘图页不认识 dataset 门面。
    void setTextModelService(nextpilot::plotscope::editor::ITextModelService *service) { m_textModelService = service; }
    // 右键菜单注入（全 UI 统一机制）：经 IContextMenuService 弹 ContextView 菜单。
    void setContextMenuHandler(std::function<void(const QPoint &, std::vector<base::IAction>)> handler)
    {
        m_contextMenuHandler = std::move(handler);
    }

    // 未落盘文档（untitled:）的初始内容：openEditor 之前按资源登记，createEditor
    // 取用一次后即从表里删除。对位 VSCode 新建 customEditor 时先给模型内容再开编辑器。
    void setInitialDocument(const QString &resource, const QJsonObject &document)
    {
        m_initialDocuments.insert(resource, document);
    }

    // provider 持有的借条 + 事件退订句柄（未解析时不能让借条析构）。
    struct HeldReference
    {
        std::shared_ptr<nextpilot::plotscope::base::IReference<nextpilot::plotscope::editor::IResolvedTextEditorModel>>
            reference;
        std::unique_ptr<nextpilot::plotscope::base::IDisposable> resolveSubscription;
        std::unique_ptr<nextpilot::plotscope::base::IDisposable> rejectSubscription;
    };

private:
    nextpilot::plotscope::workbench::IThemeService *m_theme = nullptr;
    QHash<QString, QPointer<PlotEditorWidget>> m_editors;
    QPointer<PlotEditorWidget> m_activeEditor;
    std::function<void(bool)> m_dirtyCallback;
    std::function<void(double)> m_cursorTimeCallback;
    PlotEditorWidget::DataProvider m_dataProvider;
    QHash<QString, QJsonObject> m_initialDocuments;
    nextpilot::plotscope::editor::ITextModelService *m_textModelService = nullptr;
    std::function<void(const QPoint &, std::vector<base::IAction>)> m_contextMenuHandler;
    // 未解析的借条由 provider 持有，避免 resolveSamples 返回后借条析构=取消等待。
    std::vector<HeldReference> m_modelReferences;
};

} // namespace nextpilot::plotscope::plot

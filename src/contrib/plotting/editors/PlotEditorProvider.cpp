#include "PlotEditorProvider.h"

#include "PlotEditorWidget.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"
#include "editor/common/services/resolverService.h"

#include <QPointer>
#include <QStringList>
#include <vector>
#include <QTimer>

namespace nextpilot::plotscope::plot {

namespace {

// untitled 资源（新建未落盘的文档）判定：本仓 resource 是裸 QString，磁盘文件是路径，
// 未命名文档用 scheme 形式承载（对位基准 Schemas.untitled = "untitled"）。
bool isUntitledResource(const QString &resource)
{
    return resource.startsWith(QStringLiteral("untitled:")) || resource.startsWith(QStringLiteral("untitled://"));
}

// dataset 通道经 ITextModelService 解析成虚拟文本文档；snapshot 的 read() 是
// "x,min,max" CSV 投影。绘图侧只认 VSCode 契约，不 include 任何 dataset 头文件。
void appendSnapshot(const editor::ITextSnapshot *snapshot, PlotEditorWidget::ChannelData &out)
{
    if (!snapshot)
        return;
    const QStringList lines = snapshot->read().split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (int i = 1; i < lines.size(); ++i)
    {
        const QStringList cells = lines.at(i).split(QLatin1Char(','));
        if (cells.size() < 3)
            continue;
        bool okX = false;
        bool okMin = false;
        bool okMax = false;
        const double x = cells.at(0).toDouble(&okX);
        const double lo = cells.at(1).toDouble(&okMin);
        const double hi = cells.at(2).toDouble(&okMax);
        if (!okX || !okMin || !okMax)
            continue;
        out.time.append(x);
        out.value.append((lo + hi) * 0.5);
    }
}

PlotEditorWidget::DataProvider makeTextModelDataProvider(editor::ITextModelService *service,
                                                         std::vector<PlotEditorProvider::HeldReference> *references,
                                                         QPointer<PlotEditorWidget> widget)
{
    if (!service || !references)
        return {};
    return [service, references, widget](const QString &origin, const QString &table, const QString &column) {
        PlotEditorWidget::ChannelData out;
        foundation::URI uri;
        if (origin.startsWith(QStringLiteral("file:")) || origin.startsWith(QStringLiteral("stream:")) ||
            origin.startsWith(QStringLiteral("serial:")))
            uri = foundation::URI::parse(origin + QStringLiteral("?table=") + table + QStringLiteral("&column=") +
                                         column);
        else
            uri =
                foundation::URI(QStringLiteral("dataset"), {}, QStringLiteral("/%1/%2/%3").arg(origin, table, column));

        auto ticket = service->createModelReference(uri);
        if (editor::IResolvedTextEditorModel *model = ticket->object())
        {
            // 数据已在内存：Promise 已 settle，直接读快照。
            appendSnapshot(model->createSnapshot().get(), out);
            return out;
        }

        // 资源还没打开：provider 持有借条（否则析构=取消等待），下一轮事件循环重渲染。
        PlotEditorProvider::HeldReference held;
        held.reference = std::shared_ptr<base::IReference<editor::IResolvedTextEditorModel>>(ticket.release());
        held.resolveSubscription = held.reference->onDidResolve()(
            [widget](const base::AsyncResolvedEvent<editor::IResolvedTextEditorModel> &) {
                if (!widget.isNull())
                    QTimer::singleShot(0, widget.data(), [widget] {
                        if (widget)
                            widget->reloadDocument();
                    });
            });
        // 错误终态：借条 onDidReject 的生产订阅者。用 ITextModelService 的
        // createSyntheticDocument 把失败原因包成内存诊断文档，经 ITextSnapshot 读回
        // （Promise 的错误路径也走契约，绘图侧仍不认识 dataset 头文件）。
        held.rejectSubscription = held.reference->onDidReject()([service, widget](const QString &reason) {
            if (widget.isNull() || !service)
                return;
            QString message = reason;
            auto diagnostic = service->createSyntheticDocument(reason, QStringLiteral("plaintext"));
            if (diagnostic)
            {
                if (editor::IResolvedTextEditorModel *model = diagnostic->object())
                    if (std::unique_ptr<editor::ITextSnapshot> snapshot = model->createSnapshot())
                        message = snapshot->read();
            }
            QTimer::singleShot(0, widget.data(), [widget, message] {
                if (widget)
                    widget->setLoadError(message);
            });
        });
        references->push_back(std::move(held));
        return out;
    };
}

} // namespace

PlotEditorProvider::PlotEditorProvider(nextpilot::plotscope::workbench::IThemeService *theme) : m_theme(theme) {}

PlotDocumentInput::PlotDocumentInput(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                     std::function<void(bool)> dirtyCallback)
    : m_ref(ref), m_dirtyCallback(std::move(dirtyCallback))
{
}

bool PlotDocumentInput::isDirty() const { return m_editor && m_editor->dirty(); }

nextpilot::plotscope::workbench::EditorInputCapabilities PlotDocumentInput::capabilities() const
{
    // 对位基准 customEditorInput.ts：未落盘资源带 Untitled 能力位，工作台的保存命令据此
    // 走"另存为"（AbstractTextResourceEditorInput.doSave 里 untitled 分支）。
    if (isUntitledResource(m_ref.resource))
        return nextpilot::plotscope::workbench::EditorInputCapabilities::Untitled;
    return nextpilot::plotscope::workbench::EditorInputCapabilities::None;
}

bool PlotDocumentInput::save()
{
    // 保存语义归视图（文档 JSON 在视图里）：写回当前资源。untitled 资源没有落盘位置，
    // 视图侧会拒绝（PlotEditorWidget::writeTo 守卫），保存命令因此改为走另存为。
    if (!m_editor)
        return false;
    const bool saved = m_editor->save();
    if (saved && m_dirtyCallback)
        m_dirtyCallback(false);
    return saved;
}

nextpilot::plotscope::workbench::EditorInputPtr
PlotDocumentInput::saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    // 对位基准 ICustomEditorModel.saveCustomDocumentAs + EditorInput.saveAs：写到新目标后
    // 返回新资源身份的输入，由 EditorService 替换旧页签。
    if (!m_editor || ref.resource.isEmpty())
        return nullptr;
    if (!m_editor->saveAs(ref))
        return nullptr;
    auto result = std::make_shared<PlotDocumentInput>(ref, m_dirtyCallback);
    result->bindEditor(m_editor);
    if (m_dirtyCallback)
        m_dirtyCallback(false);
    return result;
}

bool PlotEditorProvider::canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const
{
    return ref.resource.endsWith(QStringLiteral(".psplot"), Qt::CaseInsensitive);
}

std::shared_ptr<nextpilot::plotscope::workbench::EditorInput>
PlotEditorProvider::createInput(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    // 对位基准 CustomEditorProvider.createEditorInput：每个资源一份输入（模型句柄），
    // 由 EditorService 按资源身份去重后交给 createView；视图到达时再由 createView 绑定。
    auto input = std::make_shared<PlotDocumentInput>(ref, m_dirtyCallback);
    if (auto *editor = m_editors.value(ref.resource).data())
        input->bindEditor(editor);
    return input;
}

QWidget *PlotEditorProvider::createView(const std::shared_ptr<nextpilot::plotscope::workbench::EditorInput> &input,
                                        const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                        QWidget *parent)
{
    QWidget *view = createEditor(ref, parent);
    auto *plotView = qobject_cast<PlotEditorWidget *>(view);
    auto *document = dynamic_cast<PlotDocumentInput *>(input.get());
    if (plotView && document)
        document->bindEditor(plotView);
    return view;
}

QWidget *PlotEditorProvider::createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                          QWidget *parent)
{
    auto *editor = new PlotEditorWidget(m_theme, ref, parent);
    editor->setContextMenuHandler(m_contextMenuHandler);
    editor->setDirtyCallback([this](bool dirty) {
        if (m_dirtyCallback)
            m_dirtyCallback(dirty);
    });
    editor->setFocusCallback([this](PlotEditorWidget *focused) { m_activeEditor = focused; });
    editor->setCursorTimeCallback([this](double t) {
        if (m_cursorTimeCallback)
            m_cursorTimeCallback(t);
    });
    if (m_dataProvider)
        editor->setDataProvider(m_dataProvider);
    else if (auto provider = makeTextModelDataProvider(m_textModelService, &m_modelReferences, editor))
        editor->setDataProvider(std::move(provider));
    // 未落盘文档（untitled:）没有磁盘内容可读：这里把先前登记的初始文档交给视图，
    // 取用一次即删，避免同一资源名下次被旧内容污染。
    if (m_initialDocuments.contains(ref.resource))
        editor->loadDocument(m_initialDocuments.take(ref.resource));
    m_editors.insert(ref.resource, editor);
    if (!m_activeEditor)
        m_activeEditor = editor; // 首个 editor 默认激活，Ribbon 命令不至于无对象
    return editor;
}

bool PlotEditorProvider::save(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    auto *editor = m_editors.value(ref.resource).data();
    return editor && editor->save();
}

bool PlotEditorProvider::saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    for (auto it = m_editors.begin(); it != m_editors.end(); ++it)
    {
        PlotEditorWidget *editor = it.value().data();
        if (!editor)
            continue;
        const QString oldKey = it.key();
        if (!editor->saveAs(ref))
            continue;
        if (ref.resource != oldKey)
        {
            m_editors.remove(oldKey);
            m_editors.insert(ref.resource, editor);
        }
        return true;
    }
    return false;
}

bool PlotEditorProvider::isDirty() const
{
    for (const auto &editor : m_editors)
        if (editor && editor->dirty())
            return true;
    return false;
}

bool PlotEditorProvider::readonly() const { return false; }

void PlotEditorProvider::setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }

} // namespace nextpilot::plotscope::plot

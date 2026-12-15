#include "stickyScrollController.h"

#include "stickyScrollProvider.h"
#include "editor/contrib/stickyScroll/browser/stickyScrollWidget.h"

#include "ScintillaEditorWidget.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/services/editor/common/codeEditor.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

using scintillaeditor::StickyScrollWidget;

StickyScrollController::StickyScrollController(scintillaeditor::ScintillaEditorWidget *editor,
                                               scintillaeditor::StickyScrollWidget *stickyScroll,
                                               editor::OutlineModelService *outlineService, QObject *parent)
    : QObject(parent), m_editor(editor), m_stickyScroll(stickyScroll), m_outlineService(outlineService)
{
}

StickyScrollController::~StickyScrollController()
{
    // 对位 Disposable：析构兜底走显式清理。
    dispose();
}

void StickyScrollController::dispose()
{
    // 对位 dispose（stickyScrollController.ts:45）与 _disposeFocusStickyScrollStore（:170）：
    // 清空 sticky 作用域条内容。幂等：首次调用完成清理后置空宿主引用，二次调用
    // （析构兜底 / Qt 子对象树删除）不再触碰编辑器。
    if (m_editor)
    {
        if (m_stickyScroll)
            m_stickyScroll->setLines({}, {}, {});
        m_editor = nullptr;
    }
}

void StickyScrollController::readConfiguration(workbench::IConfigurationService *configuration)
{
    bool enabled = true;
    int maxLines = 5;
    QString model = QStringLiteral("outlineModel");
    if (configuration)
    {
        const QJsonValue ev = configuration->getValue(QStringLiteral("editor.stickyScroll.enabled"));
        if (ev.isBool())
            enabled = ev.toBool();
        const QJsonValue mv = configuration->getValue(QStringLiteral("editor.stickyScroll.maxLineCount"));
        if (mv.isDouble() && mv.toInt() > 0)
            maxLines = mv.toInt();
        const QJsonValue dv = configuration->getValue(QStringLiteral("editor.stickyScroll.defaultModel"));
        if (dv.isString() &&
            (dv.toString() == QLatin1String("outlineModel") || dv.toString() == QLatin1String("foldingProviderModel")))
            model = dv.toString();
    }
    m_model = model;
    setEnabled(enabled, maxLines);
}

void StickyScrollController::setEnabled(bool enabled, int maxLineCount)
{
    m_enabled = enabled;
    m_maxLines = qMax(1, maxLineCount);
    if (!enabled)
    {
        if (m_stickyScroll)
            m_stickyScroll->setLines({}, {}, {});
        return;
    }
    onDidResize(0);
}

void StickyScrollController::setModel(const QString &model)
{
    if (model != QLatin1String("outlineModel") && model != QLatin1String("foldingProviderModel"))
        return;
    m_model = model;
    onDidResize(0);
}

void StickyScrollController::onDidResize(int topOffset)
{
    if (!m_enabled)
        return;
    const int lineCount = static_cast<int>(m_editor->send(SCI_GETLINECOUNT, 0, 0));
    if (lineCount <= 0)
        return;
    const int firstVisible = static_cast<int>(m_editor->send(SCI_GETFIRSTVISIBLELINE, 0, 0));
    QList<int> lines; // 统一为 1 基展示行号

    if (m_model == QLatin1String("foldingProviderModel"))
    {
        // 降级模型：读逐行折叠层级（对位基准 foldingProviderModel）。
        QVector<int> foldLevels;
        foldLevels.reserve(lineCount);
        for (int i = 0; i < lineCount; ++i)
            foldLevels.append(static_cast<int>(m_editor->send(SCI_GETFOLDLEVEL, static_cast<unsigned int>(i), 0)));
        const QVector<int> sticky = computeStickyFoldLines(foldLevels, firstVisible, m_maxLines);
        for (int line : sticky)
            lines.append(line + 1); // 0 基 → 1 基
    }
    else
    {
        // 默认 outlineModel（对位基准 StickyModelFromCandidateOutlineProvider）：复用 F3 的符号树。
        OutlineTarget target;
        target.uri = m_editor->modelUri();
        target.languageId = m_editor->languageId();
        target.source = m_editor->modelValue();
        OutlineModel *model = m_outlineService ? m_outlineService->getOrCreate(target) : nullptr;
        if (model)
        {
            const QVector<int> sticky = computeStickyOutlineLines(model->roots(), firstVisible + 1, m_maxLines);
            for (int line : sticky)
                lines.append(line); // 已是 1 基
        }
    }

    if (lines.isEmpty())
    {
        if (m_stickyScroll)
            m_stickyScroll->setLines({}, {}, {});
        return;
    }
    if (!m_stickyScroll)
        m_stickyScroll = new StickyScrollWidget(m_editor);
    // 面包屑在顶部固定占位，sticky 作用域条置于其下，两者不重叠。
    m_stickyScroll->setGeometry(0, topOffset, m_editor->width(), 20);
    QStringList texts;
    for (int oneBased : lines)
    {
        const int line = oneBased - 1; // 1 基 → 0 基
        const sptr_t len = m_editor->send(SCI_GETLINE, static_cast<unsigned int>(line), 0);
        QByteArray buf(static_cast<int>(len), Qt::Uninitialized);
        if (len > 0)
            m_editor->send(SCI_GETLINE, static_cast<unsigned int>(line), reinterpret_cast<sptr_t>(buf.data()));
        texts.append(QString::fromUtf8(buf.trimmed()));
    }
    m_stickyScroll->setLines(lines, texts, [this](int oneBasedLine) { m_editor->revealLine(oneBasedLine); });
}

} // namespace nextpilot::plotscope::editor

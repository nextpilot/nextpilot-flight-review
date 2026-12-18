#include "codelensController.h"

#include "editor/browser/editorBrowser.h"
#include "editor/browser/editorExtensions.h"

#include "editor/common/languages.h"
#include "editor/common/services/languageService.h"
#include "editor/contrib/codelens/browser/codelens.h"
#include "platform/configuration/common/configurationService.h"

namespace nextpilot::plotscope::editor {

CodeLensContribution::CodeLensContribution(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor), m_enabled(defaultCodeLensEnabled())
{
}

CodeLensContribution::~CodeLensContribution()
{
    // 对位 Disposable：析构兜底走显式清理。
    dispose();
}

void CodeLensContribution::clearZones()
{
    // 对位基准 _localDispose 的 zone 清理：经 changeViewZones 一次性 remove 本贡献投递的 zone，
    // 不碰承载层 annotation（contrib 只认契约）。
    if (m_editor && !m_zoneIds.isEmpty())
    {
        m_editor->changeViewZones([this](editor::IViewZoneChangeAccessor &accessor) {
            for (const QString &id : m_zoneIds)
                accessor.removeZone(id);
        });
    }
    m_zoneIds.clear();
}

void CodeLensContribution::dispose()
{
    // 对位 _localDispose（codelensController.ts:121）：清掉本贡献投递的全部 lens zone 与缓存。
    // 幂等：首次调用完成清理后置空宿主引用，二次调用不再触碰编辑器。
    if (m_editor)
    {
        clearZones();
        m_editor = nullptr;
    }
    m_codeLensesByLine.clear();
}

void CodeLensContribution::applyConfiguration(workbench::IConfigurationService *configuration)
{
    bool enabled = defaultCodeLensEnabled();
    if (configuration)
    {
        const QJsonValue ev = configuration->getValue(QStringLiteral("editor.codeLens"));
        if (ev.isBool())
            enabled = ev.toBool();
    }
    setEnabled(enabled);
}

void CodeLensContribution::setEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!enabled)
    {
        // 对位基准关闭 codeLens：清掉本贡献投递的所有 lens zone。
        clearZones();
        m_codeLensesByLine.clear();
        return;
    }
    onModelChange();
}

void CodeLensContribution::onModelChange()
{
    if (!m_enabled)
        return;
    // 数据源：真实 CodeLensProvider（本仓内置文档符号 provider），getCodeLensModel 逐字
    // 对位基准排序。无 provider 命中时 lens 为空——与 VSCode 核心无扩展时行为一致。
    OutlineTarget target;
    target.uri = m_editor->modelUri();
    target.languageId = m_editor->languageId();
    target.source = m_editor->modelValue();
    const CodeLensModel model = getCodeLensModel(CodeLensProviderRegistry::instance(), target);

    clearZones();
    m_codeLensesByLine.clear();
    if (model.isEmpty())
        return;
    // 按定义行（0 基）分组，同行的多条 lens 用两空格分隔（对位基准一行多 lens 横向排列）。
    for (const CodeLensItem &item : model.lenses)
    {
        const int line0 = qMax(0, item.symbol.range.startLineNumber - 1);
        m_codeLensesByLine[line0].append(item.symbol);
    }
    // 行数走契约 getLineCount。
    const int lineCount = m_editor->hasModel() ? m_editor->getModel()->getLineCount() : 0;
    // 对位基准：经 changeViewZones(callback) 批量投递 lens 让位区；domNode 以 QByteArray 装标题文本，
    // 承载层翻译成 annotation 行。contrib 只构造中性 IViewZone，不碰承载。
    m_editor->changeViewZones([this, lineCount](editor::IViewZoneChangeAccessor &accessor) {
        for (auto it = m_codeLensesByLine.constBegin(); it != m_codeLensesByLine.constEnd(); ++it)
        {
            const int line0 = it.key();
            if (line0 >= lineCount)
                continue;
            QStringList titles;
            for (const CodeLens &lens : it.value())
                titles.append(lens.command.title);
            editor::IViewZone zone;
            zone.afterLineNumber = line0 + 1; // IViewZone 1 基
            zone.domNode = QVariant::fromValue(titles.join(QStringLiteral("  ")).toUtf8());
            m_zoneIds.append(accessor.addZone(zone));
        }
    });
}

void CodeLensContribution::onTextAreaClick(int line0)
{
    if (!m_enabled)
        return;
    // Scintilla annotation 在代码行下方渲染；点击落在 lens 行本身或其上一行。两行都查。
    for (int candidate : {line0, line0 - 1})
    {
        auto it = m_codeLensesByLine.constFind(candidate);
        if (it == m_codeLensesByLine.constEnd() || it.value().isEmpty())
            continue;
        const CodeLens &lens = it.value().first();
        if (!lens.hasCommand || lens.command.arguments.isEmpty())
            return;
        // 内置 provider 的 arguments[1] 是符号定义行（1 基）；对位 lens command 的 reveal。
        bool ok = false;
        const int targetLine = lens.command.arguments.value(1).toInt(&ok);
        if (ok)
            m_editor->revealLine(targetLine);
        return;
    }
}

// 对位注册（codelensController.ts:463）：registerEditorContribution(CodeLensContribution.ID,
// CodeLensContribution, EditorContributionInstantiation.AfterFirstRender)。
namespace {
// 载体差异（见 editorExtensions.h）：TS 侧为模块顶层注册（import 副作用），C++ 侧以
// 静态初始化器承载；工厂 lambda 中的 new 不在静态初始化期执行，分配失败由实例化时正常传播。
const bool kCodeLensRegistered = [] { // NOLINT(bugprone-throwing-static-initialization)
    registerEditorContribution(
        CodeLensContribution::ID,
        [](editor::ICodeEditor *editor) { return new CodeLensContribution(editor, editor->getDomNode()); },
        EditorContributionInstantiation::AfterFirstRender);
    return true;
}();
} // namespace

} // namespace nextpilot::plotscope::editor

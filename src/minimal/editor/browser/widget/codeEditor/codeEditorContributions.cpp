#include "editor/browser/widget/codeEditor/codeEditorContributions.h"

#include <QTimer>

namespace nextpilot::plotscope::editor {

CodeEditorContributions::CodeEditorContributions(editor::ICodeEditor *editor) : m_editor(editor)
{
    // 对位 initialize（:41）：全部注册描述进 pending；Eager 立即实例化（:55）；
    // Eventually 至迟 5s（:75，基准 runWhenWindowIdle 5000 → 成员 QTimer 承载）。
    const std::vector<IEditorContributionDescription> contributions =
        EditorExtensionsRegistry::getEditorContributions();
    for (const IEditorContributionDescription &desc : contributions)
    {
        if (m_pending.contains(desc.id))
        {
            // 对位 initialize 的重复 id 报错（:46-49）；注册表已挡重复，此处为兜底断言。
            Q_ASSERT_X(false, "CodeEditorContributions",
                       qPrintable(QStringLiteral("Cannot have two contributions with the same id %1").arg(desc.id)));
            continue;
        }
        m_pending.insert(desc.id, desc);
    }
    instantiateSome(EditorContributionInstantiation::Eager);

    // 对位 runWhenWindowIdle(..., 5000)：单次定时器，句柄由本对象持有，
    // dispose 里 stop（对位 clearTimeout），成员析构即不再可能触发。
    m_eventuallyTimer.setSingleShot(true);
    m_eventuallyTimer.setInterval(5000);
    QObject::connect(&m_eventuallyTimer, &QTimer::timeout, &m_eventuallyTimer,
                     [this] { instantiateSome(EditorContributionInstantiation::Eventually); });
    m_eventuallyTimer.start();
}

void CodeEditorContributions::dispose()
{
    if (m_disposed)
        return;
    m_disposed = true;
    // 对位基准 dispose 里的 clearTimeout：Eventually 档不再延迟实例化。
    m_eventuallyTimer.stop();
    // 对位基类 Disposable dispose（贡献实例以编辑器为 Qt 父对象由父子树兜底；
    // 显式 dispose 走契约，保证订阅/装饰先于析构清理）。
    for (IEditorContribution *instance : m_instances)
        instance->dispose();
    m_instances.clear();
    m_pending.clear();
}

CodeEditorContributions::~CodeEditorContributions()
{
    if (m_disposed)
        return;
    // 使用方漏了显式 dispose（对位基准 CodeEditorWidget.dispose 由宿主调用）：
    // 此刻编辑器已进入析构，其 ICodeEditor 契约子对象的虚表已回退到抽象基类，
    // 实例 dispose 里的契约回调会落到纯虚槽（pure virtual method called）。
    // 故这里不驱动实例 dispose——漏清理由宿主显式 dispose 修掉。
    m_disposed = true;
    m_instances.clear();
    m_pending.clear();
}

void CodeEditorContributions::onAfterFirstRender()
{
    // 对位 :58-61：首次渲染后实例化 AfterFirstRender 档（重复调用无效果——pending 清空后即空转）。
    instantiateSome(EditorContributionInstantiation::AfterFirstRender);
}

void CodeEditorContributions::onBeforeInteractionEvent()
{
    // 对位 :107-111：用户交互前实例化 BeforeFirstInteraction 档。
    instantiateSome(EditorContributionInstantiation::BeforeFirstInteraction);
}

IEditorContribution *CodeEditorContributions::get(const QString &id)
{
    instantiateById(id); // 对位 _instantiateById（延迟策略在此强制实例化）
    return m_instances.value(id, nullptr);
}

void CodeEditorContributions::instantiateSome(EditorContributionInstantiation instantiation)
{
    // 对位 _findPendingContributionsByInstantiation（:126）+ 逐个创建。
    for (const IEditorContributionDescription &desc : m_pending)
    {
        if (desc.instantiation != instantiation)
            continue;
        instantiateById(desc.id);
    }
}

void CodeEditorContributions::instantiateById(const QString &id)
{
    const auto it = m_pending.constFind(id);
    if (it == m_pending.constEnd())
        return;
    const IEditorContributionDescription desc = it.value();
    m_pending.erase(it);
    m_instances.insert(desc.id, desc.ctor(m_editor));
}

} // namespace nextpilot::plotscope::editor

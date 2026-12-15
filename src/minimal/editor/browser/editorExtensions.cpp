#include "editor/browser/editorExtensions.h"

#include <QMutex>

namespace nextpilot::plotscope::editor {

namespace {
// 注册表为跨翻译单元共享的单例（各贡献 .cpp 静态初始化器并发到达），
// 用函数局部静态 + 互斥锁承载基准 `public static readonly INSTANCE` 的语义。
QMutex &registryMutex()
{
    static QMutex mutex;
    return mutex;
}
} // namespace

void registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                EditorContributionInstantiation instantiation)
{
    QMutexLocker locker(&registryMutex());
    EditorContributionRegistry::INSTANCE().registerEditorContribution(id, std::move(ctor), instantiation);
}

EditorContributionRegistry &EditorContributionRegistry::INSTANCE()
{
    static EditorContributionRegistry instance;
    return instance;
}

void EditorContributionRegistry::registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                                            EditorContributionInstantiation instantiation)
{
    // 基准 registry.push 语义：追加即可。同 id 重复注册说明两个翻译单元登记了同一贡献，
    // 属装配错误——保留首个，避免同一贡献被创建两份。
    for (const IEditorContributionDescription &d : m_editorContributions)
    {
        if (d.id == id)
            return;
    }
    m_editorContributions.push_back(IEditorContributionDescription{id, std::move(ctor), instantiation});
}

std::vector<IEditorContributionDescription> EditorContributionRegistry::getEditorContributions() const
{
    return m_editorContributions; // 基准为 slice(0) 副本，C++ 按值返回即副本
}

std::vector<IEditorContributionDescription>
EditorContributionRegistry::getSomeEditorContributions(const QStringList &ids) const
{
    std::vector<IEditorContributionDescription> out;
    for (const IEditorContributionDescription &d : m_editorContributions)
    {
        if (ids.contains(d.id))
            out.push_back(d);
    }
    return out;
}

} // namespace nextpilot::plotscope::editor

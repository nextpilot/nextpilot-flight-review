#include "platform/policy/common/filePolicyService.h"

#include "base/common/jsonc.h"

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include <set>
#include <stdexcept>
#include <utility>

namespace nextpilot::plotscope::policy {

namespace {

// 基准把 JSON 任意值直接塞进 PolicyValue；C++ 变体只承载标量，
// 其余类型（对象 / 数组 / null）当作没给这个键。
std::optional<PolicyValue> toPolicyValue(const QJsonValue &value)
{
    switch (value.type())
    {
        case QJsonValue::Bool: return PolicyValue{value.toBool()};
        case QJsonValue::Double: return PolicyValue{value.toDouble()};
        case QJsonValue::String: return PolicyValue{value.toString()};
        default: return std::nullopt;
    }
}

} // namespace

std::vector<base::PolicyName> keysDiff(const std::map<base::PolicyName, PolicyValue> &a,
                                       const std::map<base::PolicyName, PolicyValue> &b)
{
    std::vector<base::PolicyName> result;

    std::set<base::PolicyName> keys;
    for (const auto &entry : a)
    {
        keys.insert(entry.first);
    }
    for (const auto &entry : b)
    {
        keys.insert(entry.first);
    }

    for (const auto &key : keys)
    {
        const auto left = a.find(key);
        const auto right = b.find(key);
        const bool leftHas = left != a.end();
        const bool rightHas = right != b.end();
        // 基准比较的是值：两侧都没有算相同，只有一侧有算不同。
        if (leftHas != rightHas || (leftHas && !(left->second == right->second)))
        {
            result.push_back(key);
        }
    }

    return result;
}

FilePolicyService::FilePolicyService(foundation::URI file, files::IFileService &fileService,
                                     log::ILogService *logService)
    : m_file(std::move(file)), m_fileService(fileService), m_logService(logService)
{
    registerDisposable(m_fileService.watch(m_file).release());

    const foundation::URI watched = m_file;
    auto onDidChangePolicyFile = foundation::filterEvent<files::FileChangesEvent>(
        m_fileService.onDidFilesChange(),
        [watched](const files::FileChangesEvent &event) { return event.affects(watched); });
    registerDisposable(onDidChangePolicyFile([this](const files::FileChangesEvent &) { refresh(); }).release());
}

void FilePolicyService::refresh()
{
    const base::IStringDictionary<PolicyValue> policies = read();
    const std::vector<base::PolicyName> diff = keysDiff(m_policies, policies);
    m_policies = policies;

    if (!diff.empty())
    {
        _onDidChange.fire(diff);
    }
}

void FilePolicyService::_updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &) { refresh(); }

base::IStringDictionary<PolicyValue> FilePolicyService::read() const
{
    base::IStringDictionary<PolicyValue> policies;

    // 基准把 FILE_NOT_FOUND 当正常情况（策略文件没下发），只有其余错误才记日志。
    // IFileService::readFile 只回 bool，故先 resolve 区分"不存在"与"读失败"。
    files::IStat stat;
    if (!m_fileService.resolve(m_file, stat))
    {
        return policies;
    }

    QByteArray content;
    if (!m_fileService.readFile(m_file, content))
    {
        if (m_logService)
        {
            m_logService->error(QStringLiteral("[FilePolicyService] Failed to read policies"));
        }
        return policies;
    }

    try
    {
        const QJsonDocument document = base::parse(QString::fromUtf8(content));
        if (!document.isObject())
        {
            throw std::runtime_error("Policy file isn't a JSON object");
        }

        const QJsonObject raw = document.object();
        for (auto it = raw.constBegin(); it != raw.constEnd(); ++it)
        {
            const QString key = it.key();
            if (policyDefinitionsData.find(key) == policyDefinitionsData.end())
            {
                continue;
            }
            if (const std::optional<PolicyValue> value = toPolicyValue(it.value()))
            {
                policies[key] = *value;
            }
        }
    }
    catch (const std::exception &error)
    {
        if (m_logService)
        {
            m_logService->error(
                QStringLiteral("[FilePolicyService] Failed to read policies: %1").arg(QString::fromUtf8(error.what())));
        }
    }

    return policies;
}

} // namespace nextpilot::plotscope::policy

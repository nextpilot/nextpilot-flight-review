// 对位验收：platform/policy/common 的文件策略源与多源聚合。
// 覆盖 keysDiff 差异口径、FilePolicyService 的"只取已声明键 / 文件变化只报差异键 /
// 文件消失清空取值"，以及 MultiplexPolicyService 的定义扇出、多源取值与变化转发。
#include "platform/policy/common/filePolicyService.h"
#include "platform/policy/common/multiplexPolicyService.h"

#include <QByteArray>
#include <QString>

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::policy;

namespace {

// IFileService 的最小替身：内容与存在性由测试直接摆，文件变化由测试手动触发。
class FakeFileService final : public files::IFileService
{
public:
    bool exists = true;
    bool readOk = true;
    QByteArray content;

    std::unique_ptr<base::IDisposable> registerProvider(const QString &, files::IFileSystemProvider *) override
    {
        return base::toDisposable([] {});
    }
    files::IFileSystemProvider *getProvider(const QString &) const override { return nullptr; }
    bool hasProvider(const foundation::URI &) const override { return true; }
    bool hasCapability(const foundation::URI &, files::FileSystemProviderCapabilities) const override { return false; }
    bool canHandleResource(const foundation::URI &) const override { return true; }

    bool resolve(const foundation::URI &, files::IStat &out) const override
    {
        if (!exists)
        {
            return false;
        }
        out.type = files::FileType::File;
        return true;
    }

    bool readFile(const foundation::URI &, QByteArray &out) const override
    {
        if (!exists || !readOk)
        {
            return false;
        }
        out = content;
        return true;
    }

    foundation::Event<files::FileChangesEvent> onDidFilesChange() const override { return m_changes.event(); }

    std::unique_ptr<base::IDisposable> watch(const foundation::URI &, const files::IWatchOptions & = {}) override
    {
        ++watchCount;
        return base::toDisposable([] {});
    }

    void fireChange(const foundation::URI &resource)
    {
        m_changes.fire(files::FileChangesEvent({files::IFileChange{resource, files::FileChangeType::Updated, 0}}));
    }

    int watchCount = 0;

private:
    mutable foundation::Emitter<files::FileChangesEvent> m_changes;
};

// IPolicyService 的最小替身：定义与取值直接摆，变化由测试触发。
class StubPolicyService final : public AbstractPolicyService
{
public:
    void declare(const QString &name, const QString &type)
    {
        updatePolicyDefinitions({{name, PolicyDefinition{type, std::nullopt, std::nullopt, std::nullopt}}});
    }

    void setValue(const QString &name, PolicyValue value)
    {
        updatePolicyValue(name, value);
        _onDidChange.fire({name});
    }

protected:
    void _updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &) override {}
};

PolicyDefinition booleanDefinition()
{
    return PolicyDefinition{QStringLiteral("boolean"), std::nullopt, std::nullopt, std::nullopt};
}

} // namespace

TEST_SUITE("policy")
{
    TEST_CASE("keysDiff：只报取值不同的键，两侧都没有的键不算差异")
    {
        const std::map<base::PolicyName, PolicyValue> left{{"a", PolicyValue{true}}, {"b", PolicyValue{1.0}}};
        const std::map<base::PolicyName, PolicyValue> right{{"a", PolicyValue{true}}, {"b", PolicyValue{1.0}}};
        CHECK(keysDiff(left, right).empty());

        const std::vector<base::PolicyName> changed =
            keysDiff(left, {{"a", PolicyValue{false}}, {"b", PolicyValue{1.0}}});
        CHECK(changed == std::vector<base::PolicyName>{"a"});

        CHECK(keysDiff({}, left) == std::vector<base::PolicyName>{"a", "b"});
        CHECK(keysDiff(left, {}) == std::vector<base::PolicyName>{"a", "b"});
        CHECK(keysDiff({}, {}).empty());
    }

    TEST_CASE("FilePolicyService：只取已声明的键，未声明的忽略")
    {
        FakeFileService fileService;
        fileService.content = R"({"declared": true, "undeclared": false})";

        FilePolicyService service(foundation::URI::file(QStringLiteral("/tmp/policies.json")), fileService, nullptr);
        CHECK(fileService.watchCount == 1); // 构造即挂 watch

        service.updatePolicyDefinitions({{"declared", booleanDefinition()}});

        REQUIRE(service.getPolicyValue("declared").has_value());
        CHECK(std::get<bool>(*service.getPolicyValue("declared")));
        CHECK_FALSE(service.getPolicyValue("undeclared").has_value());
        CHECK(service.getPolicyValueSource("declared").value() == PolicyValueSource::Device);
    }

    TEST_CASE("FilePolicyService：文件变化只广播差异键")
    {
        FakeFileService fileService;
        fileService.content = R"({"a": true, "b": false})";

        const foundation::URI resource = foundation::URI::file(QStringLiteral("/tmp/policies.json"));
        FilePolicyService service(resource, fileService, nullptr);
        service.updatePolicyDefinitions({{"a", booleanDefinition()}, {"b", booleanDefinition()}});

        std::vector<std::vector<base::PolicyName>> events;
        auto subscription =
            service.onDidChange()([&events](const std::vector<base::PolicyName> &names) { events.push_back(names); });

        fileService.content = R"({"a": false, "b": false})";
        fileService.fireChange(resource);

        REQUIRE(events.size() == 1);
        CHECK(events.front() == std::vector<base::PolicyName>{"a"});
        CHECK_FALSE(std::get<bool>(*service.getPolicyValue("a")));

        // 内容未变时不发事件
        fileService.fireChange(resource);
        CHECK(events.size() == 1);

        // 文件消失：取值清空并按差异键广播
        fileService.exists = false;
        fileService.fireChange(resource);

        REQUIRE(events.size() == 2);
        CHECK(events.back() == (std::vector<base::PolicyName>{"a", "b"}));
        CHECK_FALSE(service.getPolicyValue("a").has_value());
    }

    TEST_CASE("FilePolicyService：读取失败按空表处理，取值被清空")
    {
        FakeFileService fileService;
        fileService.content = R"({"a": true})";

        FilePolicyService service(foundation::URI::file(QStringLiteral("/tmp/policies.json")), fileService, nullptr);
        service.updatePolicyDefinitions({{"a", booleanDefinition()}});
        REQUIRE(service.getPolicyValue("a").has_value());

        fileService.readOk = false;
        service.refresh();

        // 基准在读取失败时返回空表，随后整表替换，故取值被清空。
        CHECK_FALSE(service.getPolicyValue("a").has_value());
    }

    TEST_CASE("MultiplexPolicyService：定义扇出、多源取值后者覆盖、变化转发")
    {
        StubPolicyService first;
        StubPolicyService second;
        MultiplexPolicyService service({&first, &second}, nullptr);

        service.updatePolicyDefinitions(
            {{"a", booleanDefinition()}, {"b", booleanDefinition()}, {"c", booleanDefinition()}});

        // 定义扇出到每个源
        CHECK(first.policyDefinitions().count("a") == 1);
        CHECK(second.policyDefinitions().count("c") == 1);

        first.setValue("a", PolicyValue{true});
        second.setValue("a", PolicyValue{false});
        second.setValue("b", PolicyValue{true});

        std::vector<std::vector<base::PolicyName>> events;
        auto subscription =
            service.onDidChange()([&events](const std::vector<base::PolicyName> &names) { events.push_back(names); });

        second.setValue("c", PolicyValue{1.0});

        REQUIRE(events.size() == 1);
        CHECK(events.front() == std::vector<base::PolicyName>{"c"});

        // 同名键以后声明的源取值优先
        REQUIRE(service.getPolicyValue("a").has_value());
        CHECK_FALSE(std::get<bool>(*service.getPolicyValue("a")));
        REQUIRE(service.getPolicyValue("b").has_value());
        CHECK(std::get<bool>(*service.getPolicyValue("b")));
    }
}

// Workbench Contribution 迁移守卫：补回随老 AppContext / Toolbox 机制一起删除的
// 架构级覆盖（原 tests/test_architecture.cpp + tests/e2e/cmd-ext/test_cmd_ext.cpp
// 中仍适用于新机制的断言）。老用例依赖的 App/AppContext/Toolbox 已物理删除，
// 其领域覆盖分别迁到 test_dataset_contribution.cpp / test_workbench_extensions.cpp；
// 本文件只守迁移后不能丢的两条机制底线：
//   1. 数据中枢三张运行态表由服务独占持有、互不串味（旧注册树/通用容器已退役，改走契约）；
//   2. 命令重复 id 后注册优先、dispose 精确撤销（cmd-ext 卸载不得留残留）。

#include "doctest/doctest.h"

#include "DataEngineService.h"
#include "DatasetTable.h"
#include "platform/commands/common/commands.h"

#include <QString>

using namespace nextpilot::plotscope;

TEST_CASE("migration guard: DataEngineService 独占三张运行态表，全局注册树已退役")
{
    // 旧机制：三张表构造即挂进程级 registryTree()，全局可查——模块通过树互相认识。
    // 新契约：三张表是 DataEngineService 的独占成员，只能经 IDataEngineService 契约取用，
    // 不再有全局树入口。这里守"服务确实持有三张独立表、彼此不串味"。
    dataengine::ModelService models;
    dataengine::DataEngineService service(models);
    const auto dsId = models.createModel(dataengine::Dataset::create(QStringLiteral("g"), QStringLiteral("mem")));
    const int srcId = service.orchestrator().addSource(dataengine::DataSourceInfo{});
    service.derived().registerSeries(dataengine::DerivedSeries{});

    CHECK(models.getModel(dsId) != nullptr);
    CHECK(service.orchestrator().sourceCount() == 1);
    CHECK(service.orchestrator().sourceInfo(srcId) != nullptr);
    CHECK(service.derived().count() == 1);
    // 三张表各自独立：数据集表里查不到源 id（不同 key 空间，互不串味）。
    CHECK(models.getModel(static_cast<dataengine::DatasetId>(srcId)) == nullptr);
}

TEST_CASE("migration guard: 命令重复 id 后注册优先，dispose 精确撤销")
{
    auto &registry = commands::commandsRegistry();
    const QString id = QStringLiteral("migration.guard.ping");
    auto first = registry.registerCommand(id, [](const QVariantMap &) { return QVariant(1); });
    auto second = registry.registerCommand(id, [](const QVariantMap &) { return QVariant(2); });
    REQUIRE(first);
    REQUIRE(second);
    CHECK(registry.executeById(id, {}, nullptr).toInt() == 2);

    second->dispose();
    second->dispose(); // 幂等
    CHECK(registry.executeById(id, {}, nullptr).toInt() == 1);
    first->dispose();
    CHECK(registry.executeById(id, {}, nullptr).isValid() == false);
}

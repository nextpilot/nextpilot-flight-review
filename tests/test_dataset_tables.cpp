// 业务表领域能力验收（注册树与通用容器机制退役后口径，不依赖产品入口 App/AppContext）：
//   - 数据集表是纯 QObject + 自有 Qt 容器，由 DataEngineService 独占持有；
//   - 旧机制曾让它们继承 RegistryNode 挂到进程级 registryTree()（构造即上树、
//     全局可查）——已退役，模块之间改由 IDataEngineService 契约显式传递，不再互相认识；
//   - source 运行时状态已内联进 IngestOrchestrator，不再有独立容器类；
//   - 领域能力不变：CRUD / 稳定 id / 强类型 get() / 带 key 的增删信号。

#include "Dataset.h"
#include "DatasetTable.h"
#include "DataSource.h"

#include <QCoreApplication>
#include <QVariant>

#include <cstdio>

#include "doctest_compat.h"

using nextpilot::plotscope::dataengine::Dataset;
using nextpilot::plotscope::dataengine::DatasetTable;

TEST_CASE("dataset tables domain capabilities")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);

    // 真实业务表：纯 QObject + 自有表，不再有"门牌上树"。
    {
        DatasetTable datasets;

        // --- DatasetTable：add / 游标 / addWithStableId 先到者为准 / remove ---
        CHECK(datasets.count() == 0);
        const auto d1 = datasets.add(Dataset::create(QStringLiteral("ds-a"), QStringLiteral("mem")));
        const auto d2 = datasets.add(Dataset::create(QStringLiteral("ds-b"), QStringLiteral("mem")));
        CHECK(d2 > d1);
        CHECK(datasets.count() == 2);
        CHECK(datasets.keysAsStrings().contains(QString::number(d1)));
        CHECK(datasets.keysAsStrings().contains(QString::number(d2)));

        auto dup = datasets.addWithStableId(Dataset::create(QStringLiteral("dup"), QStringLiteral("mem")), d1);
        CHECK(!dup.ok()); // 已存在 → 拒
        auto stable = datasets.addWithStableId(Dataset::create(QStringLiteral("stable"), QStringLiteral("mem")), 42);
        CHECK(stable.ok() && stable.value() == 42);
        CHECK(datasets.add(Dataset::create(QStringLiteral("auto"), QStringLiteral("mem"))) == 43); // 游标跟上
        CHECK(datasets.remove(42));
        CHECK(datasets.get(42) == nullptr);

        // --- 强类型查表出口：get(id) 命中真实条目，非法 id 不猜 ---
        const Dataset *ds = datasets.get(d1);
        CHECK(ds != nullptr);
        CHECK(ds->name() == QStringLiteral("ds-a"));
        CHECK(datasets.get(9999) == nullptr);

        // --- onDidChange 信号带 id：增删各自发一条（对位 VSCode model 事件）---
        int added = 0, removed = 0;
        nextpilot::plotscope::dataengine::DatasetId lastId = -1;
        QObject::connect(&datasets, &DatasetTable::datasetAdded, [&](nextpilot::plotscope::dataengine::DatasetId id) {
            ++added;
            lastId = id;
        });
        QObject::connect(&datasets, &DatasetTable::datasetRemoved, [&](nextpilot::plotscope::dataengine::DatasetId id) {
            ++removed;
            lastId = id;
        });
        const auto d9 = datasets.add(Dataset::create(QStringLiteral("ds-9"), QStringLiteral("mem")));
        CHECK(added == 1);
        CHECK(lastId == d9);
        CHECK(datasets.remove(d9));
        CHECK(removed == 1);
        CHECK(lastId == d9);

        // 表清空后仍是有效对象（空表可继续用，不依赖"节点在树上"）。
        datasets.clear();
        CHECK(datasets.count() == 0);
        const auto dAfter = datasets.add(Dataset::create(QStringLiteral("after-clear"), QStringLiteral("mem")));
        CHECK(datasets.get(dAfter) != nullptr);
    }

    std::printf("OK ps_test_dataset_tables\n");
}

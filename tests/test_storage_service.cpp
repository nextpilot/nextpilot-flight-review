// A0-M7p：IStorageService 契约验收（VSCode platform/storage 对位）。
// 自检式（自带 main + CHECK），理由同 test_platform_services：clang-tidy 增量门禁在
// PS_BUILD_TESTS=OFF 下看不到 doctest include 路径。
#include "storage/StorageService.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QTemporaryDir>

#include <cstdio>
#include <cstdlib>

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            std::fprintf(stderr, "[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);                                     \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (0)

using namespace nextpilot::plotscope::storage;
using nextpilot::plotscope::instantiation::ServiceTypeTag;

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    CHECK(ServiceTypeTag<IStorageService>::value() == QStringLiteral("vscode.storage"));

    QTemporaryDir dir;
    CHECK(dir.isValid());

    // 1) 首次启动 isNew；写入 + flush 落盘
    {
        StorageService storage(dir.path());
        CHECK(storage.isNew(Application));
        CHECK(storage.isNew(Workspace));
        storage.store(QStringLiteral("window.state"),
                      QJsonObject{{QStringLiteral("windowGeometry"), QStringLiteral("abc")}}, Application);
        storage.store(QStringLiteral("workbench.layout"), QJsonObject{{QStringLiteral("layoutVersion"), 4}}, Workspace);
        CHECK(storage.getObject(QStringLiteral("window.state"), Application)
                  .value(QStringLiteral("windowGeometry"))
                  .toString() == QStringLiteral("abc"));
        storage.flush();
        CHECK(QFile::exists(QDir(dir.path()).filePath(QStringLiteral("state/application.json"))));
        CHECK(QFile::exists(QDir(dir.path()).filePath(QStringLiteral("state/workspace.json"))));
    }

    // 2) 跨实例读回（落盘生效）；isNew 变 false；两个作用域互不串
    {
        StorageService storage(dir.path());
        CHECK(!storage.isNew(Application));
        CHECK(storage.getObject(QStringLiteral("window.state"), Application)
                  .value(QStringLiteral("windowGeometry"))
                  .toString() == QStringLiteral("abc"));
        CHECK(storage.getObject(QStringLiteral("workbench.layout"), Workspace)
                  .value(QStringLiteral("layoutVersion"))
                  .toInt() == 4);
        CHECK(storage.getObject(QStringLiteral("workbench.layout"), Application).isEmpty());

        // 3) remove 只改内存，flush 后消失
        storage.remove(QStringLiteral("window.state"), Application);
        CHECK(storage.getObject(QStringLiteral("window.state"), Application).isEmpty());
        storage.flush();
    }
    {
        StorageService storage(dir.path());
        CHECK(storage.getObject(QStringLiteral("window.state"), Application).isEmpty());
    }

    // 4) 损坏文件按空存储启动：不崩、不阻断，下一次 flush 重写
    {
        QFile bad(QDir(dir.path()).filePath(QStringLiteral("state/workspace.json")));
        CHECK(bad.open(QIODevice::WriteOnly | QIODevice::Truncate));
        bad.write("{ not json");
        bad.close();

        StorageService storage(dir.path());
        CHECK(storage.getObject(QStringLiteral("workbench.layout"), Workspace).isEmpty());
        // 损坏文件读不出可用状态，等价于"本次没有历史存储"：isNew 应为真。
        CHECK(storage.isNew(Workspace));
        storage.store(QStringLiteral("k"), true, Workspace);
        CHECK(storage.getBoolean(QStringLiteral("k"), Workspace, false));
        storage.flush();
    }
    {
        StorageService storage(dir.path());
        CHECK(storage.getBoolean(QStringLiteral("k"), Workspace, false));
    }

    std::printf("[storage] ok\n");
    return 0;
}

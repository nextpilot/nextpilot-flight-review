// 数据文件只读查看器验收：
//   1. 声明面按 1:1 契约：候选后缀取格式声明索引、priority = option，不抢 csv 的默认打开；
//   2. 真实 CSV 打开后表格非空，列数 = schema 列数 + 时间列；
//   3. 同路径多页共用一份解析结果，页签全关后缓存归零；
//   4. 只读：provider readonly + 表格禁编辑；
//   5. 打不开时给可见错误页（不再借 canOpen 静默让位）。

#include "doctest/doctest.h"

#include "DataFileViewerContribution.h"
#include "DataFileViewerProvider.h"
#include "DataTableModel.h"
#include "ParserCatalog.h"
#include "platform/instantiation/common/instantiationService.h"
#include "workbench/services/editor/browser/editorResolverService.h"

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QTableView>
#include <QTemporaryDir>

#include <memory>

namespace {

using namespace nextpilot::plotscope;

QApplication &app()
{
    static int argc = 1;
    static char arg0[] = "ps_test_data_file_viewer";
    static char *argv[] = {arg0, nullptr};
    // 堆分配且不析构：函数内 static 会把析构推迟到 exit()，那时 Qt 全局对象
    // 已先销毁，QApplication 析构会撞悬空子对象 SEGFAULT。进程退出由 OS 回收。
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

QString fixture(const QString &name) { return QString::fromUtf8(PS_TEST_FIXTURE_DIR) + QLatin1Char('/') + name; }

workbench::IResourceEditorInput makeRef(const QString &resource)
{
    workbench::IResourceEditorInput ref;
    ref.resource = resource;
    ref.mime = QStringLiteral("text/plain");
    ref.label = QFileInfo(resource).fileName();
    return ref;
}

data::DataTableModel *modelOf(QWidget *view)
{
    auto *table = view ? view->findChild<QTableView *>() : nullptr;
    return table ? qobject_cast<data::DataTableModel *>(table->model()) : nullptr;
}

} // namespace

TEST_CASE("data file viewer: 声明为 option，不抢 csv 默认打开")
{
    app();
    // 对位基准：customEditor 声明只有 selector + priority，能不能打开不写在声明里。
    // csv 的默认打开归内置文本编辑器；查看器只在 Reopen Editor With... 候选里出现。
    auto collection = std::make_shared<instantiation::ServiceCollection>();
    workbench::EditorResolverService resolver;
    collection->set(workbench::Extensions::EditorResolverService, &resolver);
    instantiation::InstantiationService services(collection);
    data::DataFileViewerContribution contribution(services.accessor());

    const QList<workbench::IWebviewEditor> declared = resolver.customEditorsOf(QStringLiteral("core.dataFileViewer"));
    REQUIRE(declared.size() == 1);
    const workbench::IWebviewEditor editor = declared.at(0);
    CHECK(editor.viewType == QStringLiteral("workbench.editor.dataFileViewer"));
    CHECK(editor.priority == workbench::EditorPriority::Option);
    // 声明面的候选后缀不写死：唯一来源是格式声明索引（DatatypesRegistry 的 L1 只读视图）。
    // 本测试目标链入了 ULog 解析器，ulg/ulog 就应当出现在候选里——链进来即可见，
    // 与"产品目标链了哪些解析器就声明哪些"一致。
    const QStringList expected = context::ParserCatalog::patterns();
    REQUIRE(!expected.isEmpty());
    REQUIRE(editor.selector.size() == expected.size());
    for (const workbench::ContributedEditorSelector &sel : editor.selector)
        CHECK(expected.contains(sel.filenamePattern));
    // 原有验收点不丢：csv 必须在候选里。
    CHECK(expected.contains(QStringLiteral("*.csv")));
    // 工具箱解析器一经链入产品，无需改本查看器即出现在候选里。
    CHECK(expected.contains(QStringLiteral("*.ulg")));

    const auto csvRef = makeRef(fixture(QStringLiteral("demo_flight.csv")));
    // option 不参与默认裁决：只有它命中时解析为空，csv 默认不会被查看器接管。
    CHECK(resolver.resolveEditor(csvRef).isEmpty());
    // Reopen With 强开仍可用。
    CHECK(resolver.resolveEditor(csvRef, editor.viewType) == editor.viewType);
    // 候选列表里有它，供 Reopen Editor With... 列。
    const QList<workbench::IWebviewEditor> candidates = resolver.getEditors(csvRef);
    REQUIRE(candidates.size() == 1);
    CHECK(candidates.at(0).viewType == editor.viewType);
}

TEST_CASE("data file viewer: 真实 CSV 打开后表格非空且只读")
{
    app();
    data::DataFileViewerProvider provider;

    QWidget *view = provider.createEditor(makeRef(fixture(QStringLiteral("demo_flight.csv"))), nullptr);
    REQUIRE(view != nullptr);

    auto *model = modelOf(view);
    REQUIRE(model != nullptr);
    CHECK(model->rowCount() > 0);
    CHECK(model->columnCount() > 1); // 时间列 + 至少一列数据
    CHECK(model->headerData(0, Qt::Horizontal, Qt::DisplayRole).toString().startsWith(QStringLiteral("时间")));
    CHECK_FALSE(model->index(0, 0).data().toString().isEmpty());

    auto *table = view->findChild<QTableView *>();
    REQUIRE(table != nullptr);
    CHECK(table->editTriggers() == QAbstractItemView::NoEditTriggers);
    CHECK(provider.readonly());
    CHECK(provider.isDirty() == false);

    // 页签销毁即释放：缓存条目随之归零。
    CHECK(provider.cachedCount() == 1);
    delete view;
    CHECK(provider.cachedCount() == 0);
}

TEST_CASE("data file viewer: 同路径多页共用一份解析结果")
{
    app();
    data::DataFileViewerProvider provider;
    const auto ref = makeRef(fixture(QStringLiteral("demo_flight.csv")));

    QWidget *first = provider.createEditor(ref, nullptr);
    QWidget *second = provider.createEditor(ref, nullptr);
    REQUIRE(first != nullptr);
    REQUIRE(second != nullptr);

    CHECK(provider.parseCount() == 1); // 第二次是复用，不重复解析
    CHECK(provider.cachedCount() == 1);

    auto *firstModel = modelOf(first);
    auto *secondModel = modelOf(second);
    REQUIRE(firstModel != nullptr);
    REQUIRE(secondModel != nullptr);
    CHECK(firstModel->rowCount() == secondModel->rowCount());

    delete first;
    CHECK(provider.cachedCount() == 1); // 还有一页在用

    delete second;
    CHECK(provider.cachedCount() == 0);

    // 全关后再打开：数据集已释放，重新解析。
    QWidget *third = provider.createEditor(ref, nullptr);
    REQUIRE(third != nullptr);
    CHECK(provider.parseCount() == 2);
    delete third;
}

TEST_CASE("data file viewer: 读不到文件时给可见错误页")
{
    app();
    data::DataFileViewerProvider provider;

    QTemporaryDir tmp;
    REQUIRE(tmp.isValid());
    const QString missing = tmp.filePath(QStringLiteral("missing.csv"));

    // 打不开不静默返回空控件，也不在声明里私设钩子——页签照开，页内写清原因。
    QWidget *view = provider.createEditor(makeRef(missing), nullptr);
    REQUIRE(view != nullptr);
    // 失败页本体就是那条提示（QLabel），不是空控件。
    auto *label = qobject_cast<QLabel *>(view);
    REQUIRE(label != nullptr);
    CHECK(label->objectName() == QStringLiteral("dataFileViewer.error"));
    CHECK_FALSE(label->text().isEmpty());
    CHECK_FALSE(provider.lastError().isEmpty());
    CHECK(provider.cachedCount() == 0);
    delete view;
}
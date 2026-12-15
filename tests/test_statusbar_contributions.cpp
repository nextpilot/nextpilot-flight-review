// Statusbar 生产方契约验收（A + C）：把 VSCode editorStatus / notificationsStatus /
// accessibilityStatus 三套状态栏项搬进 minimal 后的契约一致性测试。
// 断言：条目 id/name/text/command/alignment/priority 逐字对齐基准 1.148.0；
// ITextModel 编码/EOL/缩进契约；AccessibilityService support 切换与事件。

#include "editor/common/model.h"
#include "platform/accessibility/common/accessibility.h"
#include "platform/accessibility/browser/accessibilityService.h"
#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "workbench/browser/parts/editor/editorStatus.h"
#include "workbench/browser/parts/notifications/notificationsStatus.h"
#include "workbench/browser/parts/notifications/notificationsCenter.h"
#include "workbench/contrib/accessibility/browser/accessibilityStatus.h"
#include "workbench/contrib/markers/browser/markers.contribution.h"
#include "platform/markers/common/markerService.h"
#include "workbench/services/editor/common/codeEditor.h"
#include "workbench/services/notification/common/notificationService.h"
#include "platform/instantiation/common/instantiation.h"

#include <QApplication>
#include <QCoreApplication>
#include <QJsonValue>
#include <QMouseEvent>
#include <QPushButton>
#include <QPixmap>
#include <QStatusBar>

#include "doctest_compat.h"

namespace {

using namespace nextpilot::plotscope;
using nextpilot::plotscope::instantiation::ServiceCollection;
using nextpilot::plotscope::instantiation::ServiceIdentifier;
using nextpilot::plotscope::instantiation::ServicesAccessor;

// 最小 ServicesAccessor：按 ServiceIdentifier.name() 查注入的实例。
ServicesAccessor makeAccessor(const QHash<QString, void *> &instances)
{
    return ServicesAccessor(
        [instances](const QString &name, const QString &) -> void * { return instances.value(name, nullptr); });
}

} // namespace

TEST_CASE("statusbar-contrib: ITextModel 编码/EOL/缩进契约默认值")
{
    // 对位基准 ITextModel.getEncoding()/getEOL()/getOptions()：本仓默认 UTF-8/LF/4 空格，
    // 所有不带元数据的实现（SyntheticTextModel/ChannelTextModel）走这组兜底。
    struct PlainModel final : editor::ITextModel
    {
        foundation::URI m_uri;
        const foundation::URI &uri() const override { return m_uri; }
        int getVersionId() const override { return 1; }
        QString getValue() const override { return QStringLiteral("a\nb"); }
        std::unique_ptr<editor::ITextSnapshot> createSnapshot() const override { return nullptr; }
        int getLineCount() const override { return 2; }
        QString getLineContent(int) const override { return QString(); }
        bool isReadonly() const override { return false; }
        foundation::Event<void> onDidChangeContent() const override { return foundation::eventNoneVoid(); }
        foundation::Event<void> onWillDispose() const override { return foundation::eventNoneVoid(); }
        void dispose() override {}
    } model;

    CHECK(model.getEncoding() == QStringLiteral("UTF-8"));
    CHECK(model.getEOL() == QStringLiteral("\n"));
    CHECK(model.tabSize() == 4);
    CHECK(model.insertSpaces());
    CHECK(model.getLanguageId().isEmpty());
}

TEST_CASE("statusbar-contrib: editorStatus 六项契约逐字对齐 VSCode 1.148.0")
{
    statusbar::StatusbarService service;
    ServiceIdentifier<statusbar::StatusbarService> sidStatus{"statusbar.specs"};
    ServiceIdentifier<workbench::ICodeEditorService> sidCode{"codeEditorService"};

    const auto accessor = makeAccessor({{sidStatus.name(), &service}}); // 无 codeEditorService：走兜底文案
    workbench::EditorStatusContribution contrib(accessor);

    const auto specs = service.specs();
    REQUIRE(specs.size() == 6);

    // 按 id 索引，断言每项 name/text/command/alignment/priority（priority 基准浮点 ×10）。
    auto find = [&](const QString &id) -> const workbench::ContributedStatus * {
        for (const auto &s : specs)
            if (s.id == id)
                return &s;
        return nullptr;
    };

    const struct
    {
        const char *id;
        const char *name;
        const char *text;
        const char *command;
        int priority;
    } expected[] = {
        {"status.editor.selection", "Editor Selection", "Ln 1, Col 1", "workbench.action.gotoLine", 1005},
        {"status.editor.indentation", "Editor Indentation", "Spaces: 4", "changeEditorIndentation", 1004},
        {"status.editor.encoding", "Editor Encoding", "UTF-8", "workbench.action.editor.changeEncoding", 1003},
        {"status.editor.eol", "Editor End of Line", "LF", "workbench.action.editor.changeEOL", 1002},
        {"status.editor.mode", "Editor Language", "Plain Text", "workbench.action.editor.changeLanguageMode", 1001},
        {"status.editor.info", "File Information", "", "", 1000},
    };
    for (const auto &e : expected)
    {
        const auto *s = find(QString::fromLatin1(e.id));
        REQUIRE(s != nullptr);
        CHECK(s->alignment == workbench::StatusbarAlignment::RIGHT);
        CHECK(s->priority == e.priority);
        CHECK(s->entry.name == QString::fromLatin1(e.name));
        CHECK(s->entry.text == QString::fromLatin1(e.text));
        CHECK(s->entry.command == QString::fromLatin1(e.command));
        CHECK(s->entry.ariaLabel == s->entry.text);
    }
    contrib.dispose();
    CHECK(service.specs().isEmpty());
}

TEST_CASE("statusbar-contrib: accessibilityService 契约（support 切换 / screen-reader 判定 / 事件）")
{
    // 无配置服务：configValue 走兜底 auto，support=Unknown → 非优化；四项 API 有确定行为。
    accessibility::AccessibilityService svc(nullptr);
    CHECK_FALSE(svc.isScreenReaderOptimized());
    CHECK_FALSE(svc.isMotionReduced());
    CHECK_FALSE(svc.isTransparencyReduced());
    CHECK(svc.getAccessibilitySupport() == accessibility::AccessibilitySupport::Unknown);
    CHECK_FALSE(svc.alwaysUnderlineAccessKeys());

    int fired = 0;
    auto sub = svc.onDidChangeScreenReaderOptimized()([&]() { ++fired; });
    CHECK_FALSE(svc.isScreenReaderOptimized());
    svc.setAccessibilitySupport(accessibility::AccessibilitySupport::Enabled);
    CHECK(fired == 1);
    CHECK(svc.isScreenReaderOptimized()); // auto + Enabled → 优化开启
    svc.setAccessibilitySupport(accessibility::AccessibilitySupport::Enabled);
    CHECK(fired == 1); // 无变化不发事件（对位基准）
    svc.setAccessibilitySupport(accessibility::AccessibilitySupport::Disabled);
    CHECK(fired == 2);
    CHECK_FALSE(svc.isScreenReaderOptimized());
    svc.dispose();
}

TEST_CASE("statusbar-contrib: accessibilityStatus 仅优化开启时登记 prominent 项")
{
    statusbar::StatusbarService service;
    accessibility::AccessibilityService a11y(nullptr);
    ServiceIdentifier<statusbar::StatusbarService> sidStatus{"statusbar.specs"};
    ServiceIdentifier<accessibility::IAccessibilityService> sidA11y{"accessibilityService"};
    const auto accessor = makeAccessor({{sidStatus.name(), &service}, {sidA11y.name(), &a11y}});

    workbench::AccessibilityStatusContribution contrib(accessor);
    CHECK(service.spec(QStringLiteral("status.editor.screenReaderMode")) == nullptr); // 默认非优化：不登记

    a11y.setAccessibilitySupport(accessibility::AccessibilitySupport::Enabled);
    const auto *s = service.spec(QStringLiteral("status.editor.screenReaderMode"));
    REQUIRE(s != nullptr);
    CHECK(s->entry.name == QStringLiteral("Screen Reader Mode"));
    CHECK(s->entry.text == QStringLiteral("Screen Reader Optimized"));
    CHECK(s->entry.command == QStringLiteral("showEditorScreenReaderNotification"));
    CHECK(s->entry.kind == workbench::StatusbarEntryKind::Prominent);
    CHECK(s->alignment == workbench::StatusbarAlignment::RIGHT);
    CHECK(s->priority == 1006);

    a11y.setAccessibilitySupport(accessibility::AccessibilitySupport::Disabled);
    CHECK(service.spec(QStringLiteral("status.editor.screenReaderMode")) == nullptr); // 关闭即撤销
    contrib.dispose();
}

TEST_CASE("statusbar-contrib: notificationsStatus bell codicon 内嵌 text 且命令为基准原名")
{
    statusbar::StatusbarService service;
    notification::NotificationService notify(nullptr);
    ServiceIdentifier<statusbar::StatusbarService> sidStatus{"statusbar.specs"};
    ServiceIdentifier<notification::INotificationService> sidNotify{"notificationService"};
    const auto accessor = makeAccessor({{sidStatus.name(), &service}, {sidNotify.name(), &notify}});

    workbench::NotificationsStatus contrib(accessor);
    const auto *s = service.spec(QStringLiteral("status.notifications"));
    REQUIRE(s != nullptr);
    CHECK(s->entry.name == QStringLiteral("Notifications"));
    // 图标按基准内嵌在 text 的 codicon 语法里（无自创 icon 字段、无 Unicode 乱码）。
    CHECK(s->entry.text == QStringLiteral("$(bell)"));
    CHECK(s->entry.command == QStringLiteral("notifications.showList"));
    CHECK(s->entry.showBeak == false);
    CHECK(s->alignment == workbench::StatusbarAlignment::RIGHT);
    CHECK(s->entry.ariaLabel == QStringLiteral("Notifications"));
    contrib.dispose();
}

TEST_CASE("statusbar-contrib: 点击带 command 的条目执行该命令（1:1 VSCode CLICK）")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    statusbar::StatusbarService service;
    workbench::StatusbarPart part;
    QStatusBar bar;
    part.attach(&bar);
    part.watch(&service);

    QString executed;
    part.setCommandExecutor([&executed](const QString &cmd) { executed = cmd; });

    workbench::IStatusbarEntry entry;
    entry.text = QStringLiteral("Click Me");
    entry.command = QStringLiteral("workbench.action.gotoLine");
    service.addEntry(entry, QStringLiteral("status.test.click"), workbench::StatusbarAlignment::RIGHT, 10);

    const auto labels = bar.findChildren<QLabel *>();
    workbench::StatusbarEntryLabel *target = nullptr;
    for (QLabel *label : labels)
        if (label->objectName() == QStringLiteral("status.item.status.test.click"))
            target = qobject_cast<workbench::StatusbarEntryLabel *>(label);
    REQUIRE(target != nullptr);
    CHECK(target->cursor().shape() == Qt::PointingHandCursor); // 有 command → 手型

    QMouseEvent release(QEvent::MouseButtonRelease, QPointF(1, 1), QPointF(1, 1), Qt::LeftButton, Qt::LeftButton,
                        Qt::NoModifier);
    QCoreApplication::sendEvent(target, &release);
    CHECK(executed == QStringLiteral("workbench.action.gotoLine"));

    // 无 command 的条目不触发执行、光标为默认箭头。
    workbench::IStatusbarEntry plain;
    plain.text = QStringLiteral("Plain");
    service.addEntry(plain, QStringLiteral("status.test.plain"), workbench::StatusbarAlignment::RIGHT, 9);
    executed.clear();
    workbench::StatusbarEntryLabel *plainLabel = nullptr;
    for (QLabel *label : bar.findChildren<QLabel *>())
        if (label->objectName() == QStringLiteral("status.item.status.test.plain"))
            plainLabel = qobject_cast<workbench::StatusbarEntryLabel *>(label);
    REQUIRE(plainLabel != nullptr);
    CHECK(plainLabel->cursor().shape() == Qt::ArrowCursor);
    QCoreApplication::sendEvent(plainLabel, &release);
    CHECK(executed.isEmpty());
}

TEST_CASE("statusbar-contrib: showBeak 绘制向上小三角（1:1 VSCode has-beak）")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    workbench::StatusbarEntryLabel label;
    label.setFixedSize(40, 20);
    label.setText(QStringLiteral("X"));

    const QPixmap before = label.grab();
    label.setBeak(true);
    const QPixmap after = label.grab();
    // showBeak 后条目顶部中央应多出像素（基准 statusbarpart.css:70 的 10x5 上三角）。
    CHECK(before.toImage() != after.toImage());

    label.setBeak(false);
    CHECK(label.grab().toImage() == before.toImage()); // 关闭恢复（对位 classList.remove('has-beak')）
}

TEST_CASE("statusbar-contrib: F16 status.problems 问题计数逐字对齐并随 marker 刷新")
{
    using namespace nextpilot::plotscope::markers;
    MarkerService::instance().clear();

    statusbar::StatusbarService service;
    ServiceIdentifier<statusbar::StatusbarService> sidStatus{"statusbar.specs"};
    const auto accessor = makeAccessor({{sidStatus.name(), &service}});

    workbench::MarkersStatusBarContributions contrib(accessor);

    const auto *s = service.spec(QStringLiteral("status.problems"));
    REQUIRE(s != nullptr);
    CHECK(s->alignment == workbench::StatusbarAlignment::LEFT);
    CHECK(s->priority == 50);
    CHECK(s->entry.name == QStringLiteral("Problems"));
    CHECK(s->entry.command == QStringLiteral("workbench.actions.view.toggleProblems"));
    // 无标记：基准 tooltip "No Problems"；本仓形态以 unicode 符号承载计数（见实现注释）。
    CHECK(s->entry.text == QStringLiteral("✕ 0  ⚠ 0"));
    CHECK(s->entry.tooltip == QStringLiteral("No Problems"));
    CHECK(s->entry.ariaLabel == s->entry.tooltip);

    // 写 2 error + 1 warning：onMarkerChanged 触发刷新，text/tooltip 实时更新。
    QVector<IMarkerData> data;
    IMarkerData e;
    e.severity = MarkerSeverity::Error;
    e.message = QStringLiteral("e1");
    data.append(e);
    IMarkerData e2 = e;
    e2.message = QStringLiteral("e2");
    data.append(e2);
    IMarkerData w;
    w.severity = MarkerSeverity::Warning;
    w.message = QStringLiteral("w1");
    data.append(w);
    MarkerService::instance().changeOne(QStringLiteral("test"), QStringLiteral("/tmp/a.cpp"), data);

    s = service.spec(QStringLiteral("status.problems"));
    REQUIRE(s != nullptr);
    CHECK(s->entry.text == QStringLiteral("✕ 2  ⚠ 1"));
    CHECK(s->entry.tooltip == QStringLiteral("Errors: 2, Warnings: 1"));

    // 再补 1 info：infos>0 时追加 ⓘ 段（基准 getMarkersText）。
    QVector<IMarkerData> withInfo = data;
    IMarkerData inf;
    inf.severity = MarkerSeverity::Info;
    inf.message = QStringLiteral("i1");
    withInfo.append(inf);
    MarkerService::instance().changeOne(QStringLiteral("test"), QStringLiteral("/tmp/a.cpp"), withInfo);
    s = service.spec(QStringLiteral("status.problems"));
    REQUIRE(s != nullptr);
    CHECK(s->entry.text == QStringLiteral("✕ 2  ⚠ 1  ⓘ 1"));
    CHECK(s->entry.tooltip == QStringLiteral("Errors: 2, Warnings: 1, Infos: 1"));

    contrib.dispose();
    CHECK(service.spec(QStringLiteral("status.problems")) == nullptr); // dispose 撤销登记
    MarkerService::instance().clear();
}

TEST_CASE("statusbar-contrib: W57 条目文案变长后重新排布，几何不相交")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    statusbar::StatusbarService service;
    workbench::StatusbarPart part;
    QStatusBar bar;
    part.attach(&bar);
    bar.resize(1040, 26);
    part.watch(&service);

    // 实机左组三条：就绪消息 + 数据集计数 + 问题计数。计数初值短，运行中会变长。
    workbench::IStatusbarEntry dataset;
    dataset.name = QStringLiteral("Dataset Count");
    dataset.text = QStringLiteral("数据集: 0");
    service.addEntry(dataset, QStringLiteral("data.dataset.count"), workbench::StatusbarAlignment::LEFT, 10);

    workbench::IStatusbarEntry problems;
    problems.name = QStringLiteral("Problems");
    problems.text = QStringLiteral("⚠ 0");
    service.addEntry(problems, QStringLiteral("status.problems"), workbench::StatusbarAlignment::LEFT, 20);

    // 空文案条目：不占位，也不许留在默认几何上挡其他条目。
    workbench::IStatusbarEntry progress;
    progress.name = QStringLiteral("Load Progress");
    progress.text = QString();
    service.addEntry(progress, QStringLiteral("data.load.progress"), workbench::StatusbarAlignment::LEFT, 15);

    part.showMessage(QStringLiteral("就绪"));
    bar.show();
    app.processEvents();

    const QStringList names{QStringLiteral("status.message"), QStringLiteral("status.item.data.dataset.count"),
                            QStringLiteral("status.item.status.problems")};
    auto rectOf = [&bar](const QString &name) {
        auto *label = bar.findChild<QLabel *>(name);
        REQUIRE(label != nullptr);
        return label->geometry();
    };
    auto allDisjoint = [](const QVector<QRect> &rects) {
        for (int i = 0; i < rects.size(); ++i)
            for (int j = i + 1; j < rects.size(); ++j)
                if (rects.at(i).intersects(rects.at(j)))
                    return false;
        return true;
    };
    auto snapshot = [&]() {
        QVector<QRect> rects;
        for (const QString &name : names)
            rects.append(rectOf(name));
        return rects;
    };

    CHECK(allDisjoint(snapshot()));
    // 空文案条目必须已隐藏：否则它会停在 (0,0) 的默认几何上盖住左组。
    auto *progressLabel = bar.findChild<QLabel *>(QStringLiteral("status.item.data.load.progress"));
    REQUIRE(progressLabel != nullptr);
    CHECK(progressLabel->isHidden());

    // 复现路径：条目文案变长（计数从 0 变成 0 × 0、问题数从 0 变成 12）。
    // QStatusBar/module 的条目几何不会因内容变化自动重算，必须由 Part 在 syncItem 内同步重排；
    // 这里刻意不跑事件循环，验证「更新即生效」。
    service.updateStatus(QStringLiteral("data.dataset.count"), QStringLiteral("数据集: 0 × 0 × 0"));
    service.updateStatus(QStringLiteral("status.problems"), QStringLiteral("⚠ 12 ✕ 3"));

    const QVector<QRect> grown = snapshot();
    auto *datasetLabel = bar.findChild<QLabel *>(QStringLiteral("status.item.data.dataset.count"));
    REQUIRE(datasetLabel != nullptr);
    auto *problemsLabel = bar.findChild<QLabel *>(QStringLiteral("status.item.status.problems"));
    REQUIRE(problemsLabel != nullptr);
    CHECK(grown.at(1).width() >= datasetLabel->sizeHint().width());
    CHECK(allDisjoint(grown));
    CHECK(grown.at(2).width() >= problemsLabel->sizeHint().width());

    app.processEvents();
    CHECK(allDisjoint(snapshot()));
}

TEST_CASE("statusbar-contrib: W57 连续两轮条目收缩再回填，几何不累积漂移")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    statusbar::StatusbarService service;
    workbench::StatusbarPart part;
    QStatusBar bar;
    part.attach(&bar);
    bar.resize(1040, 26);
    part.watch(&service);

    workbench::IStatusbarEntry dataset;
    dataset.name = QStringLiteral("Dataset Count");
    dataset.text = QStringLiteral("数据集: 0 × 0");
    service.addEntry(dataset, QStringLiteral("data.dataset.count"), workbench::StatusbarAlignment::LEFT, 10);

    workbench::IStatusbarEntry problems;
    problems.name = QStringLiteral("Problems");
    problems.text = QStringLiteral("⚠ 12");
    service.addEntry(problems, QStringLiteral("status.problems"), workbench::StatusbarAlignment::LEFT, 20);

    part.showMessage(QStringLiteral("就绪"));
    bar.show();
    app.processEvents();

    const QStringList names{QStringLiteral("status.message"), QStringLiteral("status.item.data.dataset.count"),
                            QStringLiteral("status.item.status.problems")};
    auto snapshot = [&bar, &names]() {
        QVector<QRect> rects;
        for (const QString &name : names)
        {
            auto *label = bar.findChild<QLabel *>(name);
            REQUIRE(label != nullptr);
            rects.append(label->geometry());
        }
        return rects;
    };
    // 同 VSCode 语义：关编辑器 = 消息清空 + 条目文案回落；再开 = 消息恢复 + 条目文案变长。
    auto shrink = [&]() {
        part.clearMessage();
        service.updateStatus(QStringLiteral("data.dataset.count"), QStringLiteral("数据集: 0"));
        service.updateStatus(QStringLiteral("status.problems"), QStringLiteral("⚠ 0"));
    };
    auto regrow = [&]() {
        part.showMessage(QStringLiteral("就绪"));
        service.updateStatus(QStringLiteral("data.dataset.count"), QStringLiteral("数据集: 0 × 0"));
        service.updateStatus(QStringLiteral("status.problems"), QStringLiteral("⚠ 12"));
    };

    const QVector<QRect> startup = snapshot();

    shrink();
    app.processEvents();
    const QVector<QRect> round1Shrunk = snapshot();
    regrow();
    app.processEvents();
    const QVector<QRect> round1Grown = snapshot();

    shrink();
    app.processEvents();
    const QVector<QRect> round2Shrunk = snapshot();
    regrow();
    app.processEvents();
    const QVector<QRect> round2Grown = snapshot();

    // 第二轮必须与第一轮逐条同几何：既无累积漂移，也不因反复重建改变顺序。
    REQUIRE(round1Grown.size() == round2Grown.size());
    for (int i = 0; i < round1Grown.size(); ++i)
        CHECK(round1Grown.at(i) == round2Grown.at(i));
    for (int i = 0; i < round1Shrunk.size(); ++i)
        CHECK(round1Shrunk.at(i) == round2Shrunk.at(i));
    // 回到展开态时应与启动态一致（消息/条目文案相同）。
    for (int i = 0; i < startup.size(); ++i)
        CHECK(startup.at(i) == round2Grown.at(i));
}

TEST_CASE("statusbar-contrib: W57 显式隐藏的条目不在 (0,0) 占位")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    statusbar::StatusbarService service;
    workbench::StatusbarPart part;
    QStatusBar bar;
    part.attach(&bar);
    bar.resize(1040, 26);
    part.watch(&service);

    workbench::IStatusbarEntry progress;
    progress.name = QStringLiteral("Load Progress");
    progress.text = QStringLiteral("加载中…");
    service.addEntry(progress, QStringLiteral("data.load.progress"), workbench::StatusbarAlignment::LEFT, 10);

    workbench::IStatusbarEntry problems;
    problems.name = QStringLiteral("Problems");
    problems.text = QStringLiteral("⚠ 0");
    service.addEntry(problems, QStringLiteral("status.problems"), workbench::StatusbarAlignment::LEFT, 20);

    part.showMessage(QStringLiteral("就绪"));
    bar.show();
    app.processEvents();

    auto *progressLabel = bar.findChild<QLabel *>(QStringLiteral("status.item.data.load.progress"));
    auto *problemsLabel = bar.findChild<QLabel *>(QStringLiteral("status.item.status.problems"));
    REQUIRE(progressLabel != nullptr);
    REQUIRE(problemsLabel != nullptr);
    CHECK(problemsLabel->isVisible());

    // updateEntryVisibility(false) 是可见性关闭，不是空文案；同样不许留可见占位部件。
    service.updateEntryVisibility(QStringLiteral("data.load.progress"), false);
    app.processEvents();
    auto *hiddenProgress = bar.findChild<QLabel *>(QStringLiteral("status.item.data.load.progress"));
    if (hiddenProgress)
        CHECK(!hiddenProgress->isVisible());
    CHECK(problemsLabel->isVisible());

    service.updateEntryVisibility(QStringLiteral("data.load.progress"), true);
    app.processEvents();
    // 重登记会新建同名条目，旧部件在 deleteLater 队列里；只认可见的那个。
    bool visibleProgress = false;
    for (QLabel *label : bar.findChildren<QLabel *>(QStringLiteral("status.item.data.load.progress")))
        visibleProgress = visibleProgress || label->isVisible();
    CHECK(visibleProgress);
}

TEST_CASE("statusbar-contrib: W57 条目刷新不夺走状态栏内焦点")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    statusbar::StatusbarService service;
    workbench::StatusbarPart part;
    QStatusBar bar;
    part.attach(&bar);
    bar.resize(1040, 26);
    part.watch(&service);

    workbench::IStatusbarEntry dataset;
    dataset.name = QStringLiteral("Dataset Count");
    dataset.text = QStringLiteral("数据集: 0");
    service.addEntry(dataset, QStringLiteral("data.dataset.count"), workbench::StatusbarAlignment::LEFT, 10);

    workbench::IStatusbarEntry problems;
    problems.name = QStringLiteral("Problems");
    problems.text = QStringLiteral("⚠ 0");
    service.addEntry(problems, QStringLiteral("status.problems"), workbench::StatusbarAlignment::LEFT, 20);

    part.showMessage(QStringLiteral("就绪"));
    bar.show();
    bar.activateWindow();
    bar.setFocus();
    app.processEvents();

    // 焦点家族要求条目可聚焦（statusbarItem.ts:90-105）：把焦点放到左组末项，再让前项文案变长触发重排。
    auto *problemsLabel = bar.findChild<QLabel *>(QStringLiteral("status.item.status.problems"));
    REQUIRE(problemsLabel != nullptr);
    problemsLabel->setFocus(Qt::OtherFocusReason);
    app.processEvents();
    REQUIRE(problemsLabel->hasFocus());

    service.updateStatus(QStringLiteral("data.dataset.count"), QStringLiteral("数据集: 0 × 0 × 0"));
    app.processEvents();
    REQUIRE(problemsLabel->hasFocus());
    CHECK(part.isEntryFocused());
}

TEST_CASE("statusbar-contrib: U5 通知中心免打扰开关与通知设置入口")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    notification::NotificationService service(nullptr);
    int settingsOpened = 0;
    workbench::NotificationsCenter center(&service.model(), nullptr, &service, [&]() { ++settingsOpened; });

    auto *dndBtn = center.findChild<QPushButton *>(QStringLiteral("notificationDndButton"));
    auto *settingsBtn = center.findChild<QPushButton *>(QStringLiteral("notificationSettingsButton"));
    REQUIRE(dndBtn != nullptr);
    REQUIRE(settingsBtn != nullptr);

    // 初始：未开启免打扰（Off）。
    CHECK(service.getFilter() == notification::NotificationsFilter::Off);
    CHECK(dndBtn->text().contains(QStringLiteral("关")));

    // 点击免打扰：Off → Error（仅错误通知可见），按钮文案随之更新（onDidChangeFilter）。
    dndBtn->click();
    CHECK(service.getFilter() == notification::NotificationsFilter::Error);
    CHECK(dndBtn->text().contains(QStringLiteral("开")));
    // 再点一次回到 Off（幂等往返，对位基准 toggle）。
    dndBtn->click();
    CHECK(service.getFilter() == notification::NotificationsFilter::Off);
    CHECK(dndBtn->text().contains(QStringLiteral("关")));

    // 通知设置入口：触发打开设置回调（对位基准 ConfigureDoNotDisturbAction）。
    settingsBtn->click();
    CHECK(settingsOpened == 1);
}

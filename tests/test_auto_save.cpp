// files.autoSave 控制器契约验收（F13）：off / afterDelay / onFocusChange / onWindowChange
// 四模式的触发语义逐项对位 VSCode 1.148.0 files.contribution.ts / saveParticipants.ts。
// 控制器经回调注入取状态与保存动作，这里用假状态驱动，验证触发时机而非 UI。

#include "workbench/contrib/files/browser/autoSaveController.h"

#include <QApplication>
#include <QCoreApplication>
#include <QThread>
#include <QDeadlineTimer>
#include <QEventLoop>

#include <memory>

#include "doctest_compat.h"

namespace {

using nextpilot::plotscope::workbench::AutoSaveController;

// 进程唯一 QApplication：QTimer 必须有 QCoreApplication 事件循环才能触发。
QApplication &ensureApp()
{
    static int argc = 1;
    static char arg0[] = "auto-save-test";
    static char *argv[] = {arg0};
    static QApplication app(argc, argv);
    return app;
}

// 轻量等待：驱动事件循环让 QTimer 触发（不依赖 Qt6::Test 组件）。
void waitMs(int ms)
{
    const auto deadline = QDeadlineTimer(ms);
    while (!deadline.hasExpired())
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QThread::msleep(2);
    }
}

struct Fixture
{
    QString mode = QString::fromLatin1(AutoSaveController::kOff);
    int delay = AutoSaveController::kDefaultDelayMs;
    AutoSaveController::State state;
    int saveCount = 0;

    std::unique_ptr<AutoSaveController> make()
    {
        return std::make_unique<AutoSaveController>(
            [this]() { return mode; }, [this]() { return delay; }, [this]() { return state; },
            [this]() {
                ++saveCount;
                state.dirty = false; // 真实保存会把 dirty 翻转，假 saver 模拟这一效果
                return true;
            },
            [](QObject *focus) { return focus != nullptr; });
    }
};

} // namespace

TEST_CASE("auto-save: off 模式从不自动保存")
{
    ensureApp();
    Fixture f;
    f.mode = QString::fromLatin1(AutoSaveController::kOff);
    f.state.hasEditor = true;
    f.state.dirty = true;
    f.state.content = "abc";
    f.delay = 30;
    {
        auto c = f.make();
        waitMs(120);
        c->onWindowDeactivated();
        c->onFocusChanged(nullptr, nullptr);
        CHECK(f.saveCount == 0);
    }
}

TEST_CASE("auto-save: afterDelay 内容稳定超过 delay 才保存，内容变化重置 debounce")
{
    ensureApp();
    Fixture f;
    f.mode = QString::fromLatin1(AutoSaveController::kAfterDelay);
    f.delay = 80;
    f.state.hasEditor = true;
    f.state.dirty = true;
    f.state.content = "v1";
    {
        auto c = f.make();

        // 反复改内容：每次 reset，30ms < 80ms，累计 180ms 都不应保存。
        for (int i = 0; i < 6; ++i)
        {
            f.state.content = QStringLiteral("v%1").arg(i + 10).toUtf8();
            waitMs(30);
        }
        CHECK(f.saveCount == 0);

        // 内容稳定后等超过 delay → 保存一次。
        waitMs(140);
        CHECK(f.saveCount == 1);

        // 保存后若仍 dirty 且内容不变，不应连续重复保存（基线已重置为本轮）。
        waitMs(60);
        CHECK(f.saveCount == 1);
    }
}

TEST_CASE("auto-save: onFocusChange 焦点离开编辑器保存，编辑器内切换不保存")
{
    ensureApp();
    Fixture f;
    f.mode = QString::fromLatin1(AutoSaveController::kOnFocusChange);
    f.state.hasEditor = true;
    f.state.dirty = true;
    f.state.content = "abc";
    {
        auto c = f.make();
        QObject a, b;

        // 焦点在编辑器内（from/to 都被判定为编辑器）：不保存。
        c->onFocusChanged(&a, &b);
        CHECK(f.saveCount == 0);

        // 焦点离开编辑器：保存。
        c->onFocusChanged(&a, nullptr);
        CHECK(f.saveCount == 1);
    }
}

TEST_CASE("auto-save: onWindowChange 窗口失活时保存，非 dirty 不保存")
{
    ensureApp();
    Fixture f;
    f.mode = QString::fromLatin1(AutoSaveController::kOnWindowChange);
    f.state.hasEditor = true;
    f.state.dirty = true;
    f.state.content = "abc";
    {
        auto c = f.make();
        c->onWindowDeactivated();
        CHECK(f.saveCount == 1);

        f.state.dirty = false;
        c->onWindowDeactivated();
        CHECK(f.saveCount == 1); // 非 dirty 不保存
    }
}

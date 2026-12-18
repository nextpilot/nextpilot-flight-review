// 编辑器选型入口验收：OpenWithEditorPicker。
// 对位基准 workbench/services/editor/browser/openWithEditorPicker.ts（1.148.0）。

#include "workbench/services/editor/browser/openWithEditorPicker.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/services/configuration/browser/configurationService.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/extensions/common/extensions.h"
#include "workbench/common/editor/editorInput.h"
#include "platform/quickinput/browser/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"

#include <QApplication>
#include <QWidget>

#include "doctest_compat.h"

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::workbench;
namespace qi = nextpilot::plotscope::quickinput;

namespace {

QApplication &app()
{
    static char arg0[] = "test_open_with_picker";
    static char *argv[] = {arg0};
    static int argc = 1;
    // 堆分配且不析构：函数内 static 会把析构推迟到 exit()，那时 Qt 全局对象
    // 已先销毁，QApplication 析构会撞悬空子对象 SEGFAULT。进程退出由 OS 回收。
    static QApplication *instance = new QApplication(argc, argv);
    return *instance;
}

class StubProvider final : public CustomTextEditorProvider
{
public:
    QWidget *createEditor(const IResourceEditorInput &, QWidget *parent) override { return new QWidget(parent); }
};

// 假 QuickPick：show() 时按预设触发 accept / itemButton / hide，捕获 items 供断言。
class FakeQuickPick final : public qi::IQuickPick
{
public:
    enum class Action
    {
        Accept,
        ItemButton,
        Hide
    } action = Action::Hide;
    std::vector<qi::QuickPickInput> shownItems;
    QString shownPlaceholder;

    void setItems(const std::vector<qi::QuickPickInput> &items) override { m_items = items; }
    void setPlaceholder(const QString &p) override { m_placeholder = p; }
    void setValue(const QString &v) override { m_value = v; }
    void setSelectedItems(const std::vector<qi::IQuickPickItem> &s) override { m_selected = s; }
    void setCanAcceptInBackground(bool b) override { m_bg = b; }
    void setMatchOnDescription(bool b) override { m_match = b; }
    void setUseSeparators(bool b) override { m_sep = b; }
    void setFilterValue(std::function<QString(const QString &)> f) override { m_filterValue = std::move(f); }
    std::function<QString(const QString &)> filterValue() const override { return m_filterValue; }
    void setMatchOnLabel(bool b) override { m_matchOnLabel = b; }
    bool matchOnLabel() const override { return m_matchOnLabel; }
    void setMatchOnDetail(bool b) override { m_matchOnDetail = b; }
    bool matchOnDetail() const override { return m_matchOnDetail; }
    void setSortByLabel(bool b) override { m_sortByLabel = b; }
    bool sortByLabel() const override { return m_sortByLabel; }
    void setTitle(const QString &) override {}
    void setHideInput(bool) override {}
    void setButtons(const std::vector<qi::IQuickInputButton> &) override {}
    void setAriaLabel(const QString &) override {}
    QString ariaLabel() const override { return {}; }
    qi::IKeyMods keyMods() const override { return qi::NO_KEY_MODS; }

    std::vector<qi::QuickPickInput> items() const override { return m_items; }
    QString value() const override { return m_value; }
    QString placeholder() const override { return m_placeholder; }
    std::vector<qi::IQuickPickItem> selectedItems() const override { return m_selected; }
    std::vector<qi::IQuickPickItem> activeItems() const override { return {}; }
    bool canAcceptInBackground() const override { return m_bg; }
    bool matchOnDescription() const override { return m_match; }
    bool useSeparators() const override { return m_sep; }
    bool isVisible() const override { return m_visible; }
    QString title() const override { return {}; }
    bool hideInput() const override { return false; }
    std::vector<qi::IQuickInputButton> buttons() const override { return {}; }

    foundation::Event<qi::IQuickPickDidAcceptEvent> onDidAccept() override { return m_accept.event(); }
    foundation::Event<void> onDidHide() override { return m_hide.event(); }
    foundation::Event<QString> onDidChangeValue() override { return m_changeValue.event(); }
    foundation::Event<std::vector<qi::IQuickPickItem>> onDidChangeActive() override { return m_active.event(); }
    foundation::Event<qi::IQuickPickItemButtonEvent> onDidTriggerItemButton() override { return m_button.event(); }
    foundation::Event<qi::IQuickInputButton> onDidTriggerButton() override { return m_windowButton.event(); }

    void show() override
    {
        m_visible = true;
        shownItems = m_items;
        shownPlaceholder = m_placeholder;
        if (m_selected.empty())
            return;
        const qi::IQuickPickItem first = m_selected.front();
        if (action == Action::Accept)
            m_accept.fire(qi::IQuickPickDidAcceptEvent{});
        else if (action == Action::ItemButton)
            m_button.fire(qi::IQuickPickItemButtonEvent{qi::IQuickInputButton{}, first});
        else
            m_hide.fire();
        m_visible = false;
    }
    void hide() override { m_visible = false; }
    void dispose() override {}

    foundation::Emitter<qi::IQuickPickDidAcceptEvent> m_accept;
    foundation::Emitter<void> m_hide;
    foundation::Emitter<QString> m_changeValue;
    foundation::Emitter<std::vector<qi::IQuickPickItem>> m_active;
    foundation::Emitter<qi::IQuickPickItemButtonEvent> m_button;
    foundation::Emitter<qi::IQuickInputButton> m_windowButton;

private:
    std::vector<qi::QuickPickInput> m_items;
    std::vector<qi::IQuickPickItem> m_selected;
    QString m_placeholder;
    QString m_value;
    std::function<QString(const QString &)> m_filterValue = [](const QString &v) { return v; };
    bool m_matchOnLabel = true;
    bool m_matchOnDetail = false;
    bool m_sortByLabel = true;
    bool m_bg = false;
    bool m_match = false;
    bool m_sep = false;
    bool m_visible = false;
};

// 对位基准 quickAccess.ts:90 IQuickAccessController：本用例不打开快速访问面板，只补契约实现。
class FakeQuickAccessController final : public qi::IQuickAccessController
{
public:
    void show(const QString &, const qi::IQuickAccessOptions &) override {}
    std::vector<qi::IQuickPickItem> pick(const QString &, const qi::IQuickAccessOptions &) override { return {}; }
};

class FakeQuickInputService final : public qi::IQuickInputService
{
public:
    FakeQuickPick::Action action = FakeQuickPick::Action::Hide;
    FakeQuickPick *last = nullptr;

    std::unique_ptr<qi::IQuickPick> createQuickPick(bool useSeparators = false) override
    {
        auto pick = std::make_unique<FakeQuickPick>();
        pick->action = action;
        pick->setUseSeparators(useSeparators);
        last = pick.get();
        return pick;
    }
    std::vector<qi::IQuickPickItem> pick(const std::vector<qi::QuickPickInput> &, const PickOptions &) override
    {
        return {};
    }
    // 对位基准 config.quickInput.alignment（quickInput.h）：本测试用不到定位，仅补空实现。
    void setCentered(bool) override {}
    bool isCentered() const override { return false; }
    qi::IQuickAccessController &quickAccess() override { return m_quickAccess; }

private:
    FakeQuickAccessController m_quickAccess;
};

// 构造带两个 .csv 候选的 resolver：内置文本（Builtin）+ 数据文件（Option），带配置服务支持关联写入。
struct Fixture
{
    StubProvider textProvider;
    StubProvider dataProvider;
    EditorResolverService resolver;
    configuration::ConfigurationService settings;
    workbench::settings::ConfigurationService configuration{settings};

    Fixture()
    {
        resolver.setConfigurationService(&configuration);
        IExtensionContributions doc;
        doc.owner = QStringLiteral("test.openWith");
        IWebviewEditor text;
        text.viewType = QStringLiteral("workbench.editor.text");
        text.displayName = QStringLiteral("文本编辑器");
        text.priority = QStringLiteral("builtin");
        text.selector << ContributedEditorSelector{QString(), QStringLiteral("*.csv"), QString()};
        IWebviewEditor data;
        data.viewType = QStringLiteral("data.table.editor");
        data.displayName = QStringLiteral("数据文件");
        data.priority = QStringLiteral("option");
        data.selector << ContributedEditorSelector{QString(), QStringLiteral("*.csv"), QString()};
        doc.customEditors << text << data;
        REQUIRE(resolver.validate(doc, doc.owner));
        resolver.declare(doc, doc.owner);
        REQUIRE(resolver.registerEditor(text.viewType, &textProvider, doc.owner) != nullptr);
        REQUIRE(resolver.registerEditor(data.viewType, &dataProvider, doc.owner) != nullptr);
    }
};

IResourceEditorInput csvRef()
{
    IResourceEditorInput ref;
    ref.resource = QStringLiteral("/data/demo_flight.csv");
    ref.label = QStringLiteral("demo_flight.csv");
    return ref;
}

int itemCount(const std::vector<qi::QuickPickInput> &picks)
{
    int n = 0;
    for (const auto &p : picks)
        if (std::holds_alternative<qi::IQuickPickItem>(p))
            ++n;
    return n;
}

QStringList itemIds(const std::vector<qi::QuickPickInput> &picks)
{
    QStringList ids;
    for (const auto &p : picks)
        if (const auto *item = std::get_if<qi::IQuickPickItem>(&p))
            ids << item->id;
    return ids;
}

} // namespace

TEST_CASE("openWithPicker.candidates: demo_flight.csv 候选两项，文本在前、数据在后")
{
    (void)app();
    Fixture f;
    auto picks = OpenWithEditorPicker::buildPicks(&f.resolver, csvRef(), QString(), false);
    REQUIRE(itemCount(picks) >= 2);
    const QStringList ids = itemIds(picks);
    CHECK(ids.first() == QStringLiteral("workbench.editor.text")); // builtin 置顶
    CHECK(ids.contains(QStringLiteral("data.table.editor")));
    CHECK(ids.indexOf(QStringLiteral("workbench.editor.text")) < ids.indexOf(QStringLiteral("data.table.editor")));
    // 末项是齿轮（Configure default）。
    CHECK(ids.last() == OpenWithEditorPicker::kConfigureDefaultId);
}

TEST_CASE("openWithPicker.openDoesNotPersist: 选编辑器打开后关联值不变")
{
    (void)app();
    Fixture f;
    FakeQuickInputService svc;
    svc.action = FakeQuickPick::Action::Accept;
    OpenWithEditorPicker picker(&svc, &f.resolver);

    const QString before = f.resolver.editorAssociationFor(csvRef());
    const auto result = picker.pick(csvRef(), {});
    CHECK(result.viewType == QStringLiteral("workbench.editor.text"));
    CHECK_FALSE(result.configuredDefault);
    CHECK(f.resolver.editorAssociationFor(csvRef()) == before); // 默认不改关联
}

TEST_CASE("openWithPicker.configureWritesAssociation: 齿轮动作后写入 *.csv → viewType")
{
    (void)app();
    Fixture f;
    FakeQuickInputService svc;
    svc.action = FakeQuickPick::Action::ItemButton;
    OpenWithEditorPicker picker(&svc, &f.resolver);

    const auto result = picker.pick(csvRef(), {});
    CHECK(result.configuredDefault);
    // 纯一比一：只有 id==default 本体写 "default"；齿轮选中的是 Builtin 档 workbench.editor.text，
    // 它的 id 不是 default，故写入自身 viewType（基准里内置文本编辑器 id 本就是 default，无此档）。
    CHECK(f.resolver.editorAssociationFor(csvRef()) == QStringLiteral("workbench.editor.text"));
}

TEST_CASE("openWithPicker.configureBuiltinWritesOwnViewType: 非默认 id 写自身 viewType")
{
    (void)app();
    Fixture f;
    // 纯一比一：configureDefaultFor 直接指定非 default 的 viewType 时写入自身 id，
    // 不再因 Builtin 档而改写成 "default"（基准里只有 id==default 本体代表默认编辑器）。
    const QString pattern =
        OpenWithEditorPicker::configureDefaultFor(&f.resolver, csvRef(), QStringLiteral("workbench.editor.text"));
    CHECK(pattern == QStringLiteral("*.csv"));
    CHECK(f.resolver.editorAssociationFor(csvRef()) == QStringLiteral("workbench.editor.text"));
}

TEST_CASE("openWithPicker.cancelReturnsEmpty: Esc/隐藏返回空 viewType")
{
    (void)app();
    Fixture f;
    FakeQuickInputService svc;
    svc.action = FakeQuickPick::Action::Hide;
    OpenWithEditorPicker picker(&svc, &f.resolver);
    const auto result = picker.pick(csvRef(), {});
    CHECK(result.viewType.isEmpty());
}

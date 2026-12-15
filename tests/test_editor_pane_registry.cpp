// W53 组4-G：EditorPane 注册表契约验收（headless）。
// 对位 VSCode 1.148.0 vs/workbench/browser/editor.ts:89-153 EditorPaneRegistry。
#include "workbench/browser/editor.h"
#include "workbench/services/preferences/common/preferencesEditorInput.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench;
using namespace nextpilot::plotscope::workbench::settings;

TEST_CASE("editorPane.registryContract")
{
    auto &reg = EditorPaneRegistry::instance();
    reg.clearForTest();

    auto desc =
        EditorPaneDescriptor::create(QStringLiteral("workbench.editor.settings2"), QStringLiteral("设置"),
                                     [](QWidget *, const IResourceEditorInput &) -> QWidget * { return nullptr; });
    CHECK(desc->typeId() == QStringLiteral("workbench.editor.settings2"));
    CHECK(desc->name() == QStringLiteral("设置"));
    CHECK(desc->describes(QStringLiteral("workbench.editor.settings2")));
    CHECK_FALSE(desc->describes(QStringLiteral("workbench.editor.text")));

    // 注册 → 按 typeId 查询 → 列表面。
    auto d1 = reg.registerEditorPane(desc, {QStringLiteral("workbench.editor.settings2")});
    REQUIRE(d1 != nullptr);
    CHECK(reg.hasEditorPane(QStringLiteral("workbench.editor.settings2")));
    CHECK(reg.getEditorPaneByType(QStringLiteral("workbench.editor.settings2")) == desc);
    CHECK(reg.getEditorPanes().size() == 1);
    CHECK_FALSE(reg.hasEditorPane(QStringLiteral("workbench.editor.text")));

    // 重复注册同 typeId 覆盖，不重复计数。
    auto desc2 =
        EditorPaneDescriptor::create(QStringLiteral("workbench.editor.settings2"), QStringLiteral("设置2"),
                                     [](QWidget *, const IResourceEditorInput &) -> QWidget * { return nullptr; });
    auto d2 = reg.registerEditorPane(desc2, {});
    CHECK(reg.getEditorPanes().size() == 1);
    CHECK(reg.getEditorPaneByType(QStringLiteral("workbench.editor.settings2")) == desc2);

    // dispose 撤销。
    d1->dispose(); // 旧注册已覆盖，dispose 仍按 typeId 撤销当前项（对位基准按 descriptor 删除同 typeId）。
    CHECK_FALSE(reg.hasEditorPane(QStringLiteral("workbench.editor.settings2")));
    reg.clearForTest();
}

TEST_CASE("editorPane.viewStatePreserved")
{
    auto &reg = EditorPaneRegistry::instance();
    reg.clearForTest();

    QVariantMap state;
    state.insert(QStringLiteral("query"), QStringLiteral("@modified"));
    state.insert(QStringLiteral("target"), 1);
    CHECK(reg.viewState(QStringLiteral("workbench.editor.settings2")).isEmpty());

    reg.setViewState(QStringLiteral("workbench.editor.settings2"), state);
    const QVariantMap got = reg.viewState(QStringLiteral("workbench.editor.settings2"));
    CHECK(got.value(QStringLiteral("query")).toString() == QStringLiteral("@modified"));
    CHECK(got.value(QStringLiteral("target")).toInt() == 1);

    // 覆盖写：模拟关闭再开后的新状态。
    QVariantMap state2;
    state2.insert(QStringLiteral("query"), QStringLiteral("theme"));
    reg.setViewState(QStringLiteral("workbench.editor.settings2"), state2);
    CHECK(reg.viewState(QStringLiteral("workbench.editor.settings2")).value(QStringLiteral("query")).toString() ==
          QStringLiteral("theme"));

    reg.clearForTest();
    CHECK(reg.viewState(QStringLiteral("workbench.editor.settings2")).isEmpty());
}

// 对位基准 IEditorPaneRegistry.getEditorPane(editor)：按输入反查 pane descriptor。
// 这是 SettingsEditor2Input 能驱动 editorService 打开设置页的关键环节。
TEST_CASE("editorPane.lookupByTypedInput")
{
    auto &reg = EditorPaneRegistry::instance();
    reg.clearForTest();

    auto desc =
        EditorPaneDescriptor::create(QStringLiteral("workbench.editor.settings2"), QStringLiteral("设置"),
                                     [](QWidget *, const IResourceEditorInput &) -> QWidget * { return nullptr; });
    // 第二参是输入 typeId（对位基准 SyncDescriptor(SettingsEditor2Input)）。
    auto d = reg.registerEditorPane(desc, {SettingsEditor2Input::ID()});
    REQUIRE(d != nullptr);

    // registry 按 input.typeId 反查（对位基准按构造器类反查）；用一个同 typeId 的替身即可，
    // 无需真实 model（model 契约另由 test_settings_editor_input 覆盖）。
    struct SettingsInputStub final : EditorInput
    {
        QString typeId() const override { return SettingsEditor2Input::ID(); }
        IResourceEditorInput resource() const override { return {}; }
    };
    auto input = std::make_shared<SettingsInputStub>();
    CHECK(reg.getEditorPane(input) == desc); // 按 typed input 反查命中
    CHECK(reg.getEditorPane(nullptr) == nullptr);

    // 不同 typeId 的输入不命中（对位基准 findEditorPaneDescriptors 无匹配返回 undefined）。
    struct OtherInput final : EditorInput
    {
        QString typeId() const override { return QStringLiteral("workbench.input.other"); }
        IResourceEditorInput resource() const override { return {}; }
    };
    auto other = std::make_shared<OtherInput>();
    CHECK(reg.getEditorPane(other) == nullptr);

    d->dispose();
    CHECK(reg.getEditorPane(input) == nullptr);
    reg.clearForTest();
}

// W53 组4-G 补正：SettingsEditor2Input 独立输入类契约验收（headless）。
// 对位 VSCode 1.148.0 services/preferences/common/preferencesEditorInput.ts:21-64 的
// SettingsEditor2Input（id workbench.input.settings2）。
#include "workbench/contrib/preferences/browser/settingsEditor2Input.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench;
using namespace nextpilot::plotscope::workbench::settings;

TEST_CASE("settingsEditor2Input.typeIdentity")
{
    SettingsEditor2Input input;

    // 对位基准 static ID / get typeId()：workbench.input.settings2。
    CHECK(SettingsEditor2Input::ID() == QStringLiteral("workbench.input.settings2"));
    CHECK(input.typeId() == QStringLiteral("workbench.input.settings2"));
    // editorId 不靠它绑定（registry 按 input→pane 映射），对位基准默认 undefined。
    CHECK(input.editorId().isEmpty());

    // 对位基准 getName() = "Settings"、getIcon() = settings。
    CHECK(input.getName() == QStringLiteral("Settings"));
    CHECK(input.getIcon() == QStringLiteral("settings"));
}

TEST_CASE("settingsEditor2Input.resource")
{
    SettingsEditor2Input input;
    const IResourceEditorInput ref = input.resource();
    // 对位基准 resource = URI(vscode-settings, 'settingseditor')。
    CHECK(ref.resource == QStringLiteral("vscode-settings:settingseditor"));
    CHECK(ref.mime == QStringLiteral("application/json"));
    CHECK(ref.label == QStringLiteral("Settings"));
}

TEST_CASE("settingsEditor2Input.matches")
{
    SettingsEditor2Input a;
    SettingsEditor2Input b;
    // 对位基准 matches = super(===) || other instanceof SettingsEditor2Input：
    // 单例语义——同类输入互认，自身恒等。
    CHECK(a.matches(&a));
    CHECK(a.matches(&b));
    CHECK(b.matches(&a));

    // 不同 typeId 的输入不认（对位 instanceof 为假）。
    struct OtherInput final : EditorInput
    {
        QString typeId() const override { return QStringLiteral("workbench.input.other"); }
        IResourceEditorInput resource() const override { return {}; }
    } other;
    CHECK_FALSE(a.matches(&other));
    CHECK_FALSE(other.matches(&a));
}

TEST_CASE("settingsEditor2Input.resolveAndDispose")
{
    SettingsEditor2Input input;
    // 对位基准 resolve(): Settings2EditorModel —— 返回真实模型句柄，非 null。
    auto model = input.resolve();
    CHECK(static_cast<bool>(model));

    input.dispose();
    // 对位基准 dispose() 释放模型：句柄被重置。
    CHECK_FALSE(static_cast<bool>(input.resolve()));
}

TEST_CASE("settingsEditor2Input.inheritsEditorInput")
{
    // 独立输入类必须真的是 EditorInput 派生（对位 extends EditorInput），不是平行结构。
    SettingsEditor2Input input;
    EditorInput *asBase = &input;
    CHECK(asBase != nullptr);
    CHECK(asBase->typeId() == QStringLiteral("workbench.input.settings2"));
    CHECK(asBase->resource().resource == QStringLiteral("vscode-settings:settingseditor"));
}

// EditorGroupModel（VSCode 1.148.0 editorGroupModel.ts）的契约验收。
// 自检式（自带 main + CHECK），只链 ps_editor_group_model + Qt6::Core，headless 可跑。
// 对位基准 editorGroupModel.test.ts 的关键场景：open/preview 替换/pinned/sticky/MRU/
// close 选下一个/move/pin/unpin/lock/clone/serialize/deserialize/事件与撤销。
#include "workbench/common/editor/editorGroupModel.h"
#include "workbench/browser/parts/editor/multiEditorTabsControl.h"

#include <QCoreApplication>
#include <QString>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench;

namespace {

// 测试用输入：资源身份 = resource，mime 固定。对位基准 EditorInput 的 matches 走资源身份。
class TestInput final : public EditorInput
{
public:
    explicit TestInput(QString resource) : m_resource(std::move(resource)) {}
    IResourceEditorInput resource() const override
    {
        return IResourceEditorInput{m_resource, QStringLiteral("text/plain"), m_resource};
    }

private:
    QString m_resource;
};

EditorInputPtr in(const QString &resource) { return std::make_shared<TestInput>(resource); }

QString res(const EditorInputPtr &editor) { return editor->resource().resource; }

std::vector<QString> seq(const std::vector<EditorInputPtr> &editors)
{
    std::vector<QString> out;
    for (const auto &e : editors)
        out.push_back(res(e));
    return out;
}

bool hasKind(const std::vector<IGroupModelChangeEvent> &events, GroupModelChangeKind kind)
{
    for (const auto &event : events)
        if (event.kind == kind)
            return true;
    return false;
}

} // namespace

TEST_CASE("test editor group model")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);

    // ---- open / preview / pinned ----
    {
        EditorGroupModel model;
        std::vector<IGroupModelChangeEvent> events;
        auto sub = model.onDidModelChange([&](const IGroupModelChangeEvent &e) { events.push_back(e); });

        auto a = in(QStringLiteral("a"));
        auto openA = model.openEditor(a);
        CHECK(openA.isNew);
        CHECK(model.count() == 1);
        CHECK(model.previewEditor() == a);
        CHECK(model.activeEditor() == a);
        CHECK(model.isPinned(a) == false); // preview 未固定
        CHECK(hasKind(events, GroupModelChangeKind::EditorOpen));
        CHECK(hasKind(events, GroupModelChangeKind::EditorActive));

        // 再开一个非 pinned：替换 preview（a 被 close，b 成为新 preview）。
        auto b = in(QStringLiteral("b"));
        auto openB = model.openEditor(b);
        CHECK(openB.isNew);
        CHECK(model.count() == 1);
        CHECK(model.previewEditor() == b);
        CHECK(model.getEditorByIndex(0) == b);
        CHECK(hasKind(events, GroupModelChangeKind::EditorClose));

        // pinned 打开：追加，不替换 preview。
        IEditorOpenOptions pinnedOpts;
        pinnedOpts.pinned = true;
        auto c = in(QStringLiteral("c"));
        model.openEditor(c, pinnedOpts);
        CHECK(model.count() == 2);
        CHECK(model.previewEditor() == b); // preview 仍是 b
        CHECK(model.isPinned(c));
        // 基准 makeActive：pinned 打开且已有 active 时不抢 active（!makePinned=false）。
        CHECK(model.activeEditor() == b);
    }

    // ---- index 插入 / 边界 ----
    {
        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        model.openEditor(in(QStringLiteral("a")), pinned);
        model.openEditor(in(QStringLiteral("b")), pinned);
        IEditorOpenOptions at0;
        at0.pinned = true;
        at0.index = 0;
        model.openEditor(in(QStringLiteral("x")), at0);
        CHECK((seq(model.getEditors(EditorsOrder::Sequential)) == std::vector<QString>{"x", "a", "b"}));
    }

    // ---- sticky ----
    {
        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        auto a = model.openEditor(in(QStringLiteral("a")), pinned).editor;
        auto b = model.openEditor(in(QStringLiteral("b")), pinned).editor;
        auto c = model.openEditor(in(QStringLiteral("c")), pinned).editor;
        model.stick(b);
        CHECK(model.stickyCount() == 1);
        CHECK(model.isSticky(b));
        CHECK(!model.isSticky(a));
        CHECK((seq(model.getEditors(EditorsOrder::Sequential)) == std::vector<QString>{"b", "a", "c"}));
        // excludeSticky：sequential 从 sticky+1 起。
        CHECK((seq(model.getEditors(EditorsOrder::Sequential, true)) == std::vector<QString>{"a", "c"}));
        model.unstick(b);
        CHECK(model.stickyCount() == 0);
        CHECK(!model.isSticky(b));
    }

    // ---- MRU ----
    {
        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        auto a = model.openEditor(in(QStringLiteral("a")), pinned).editor;
        model.openEditor(in(QStringLiteral("b")), pinned);
        model.openEditor(in(QStringLiteral("c")), pinned);
        // 顺序：a b c；激活 a 后 MRU 应为 a c b。
        model.setActive(a);
        CHECK((seq(model.getEditors(EditorsOrder::MostRecentlyActive)) == std::vector<QString>{"a", "c", "b"}));
        // 顺序视图不变。
        CHECK((seq(model.getEditors(EditorsOrder::Sequential)) == std::vector<QString>{"a", "b", "c"}));
        CHECK(model.isActive(a));
    }

    // ---- close 选下一个（sequential 邻居）----
    {
        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        auto a = model.openEditor(in(QStringLiteral("a")), pinned).editor;
        auto b = model.openEditor(in(QStringLiteral("b")), pinned).editor;
        auto c = model.openEditor(in(QStringLiteral("c")), pinned).editor;
        model.setActive(b);
        auto closed = model.closeEditor(b);
        CHECK(closed.has_value());
        CHECK(res(closed->editor) == QStringLiteral("b"));
        CHECK(closed->editorIndex == 1);
        CHECK(model.count() == 2);
        // 关掉中间的 active：取后一个 c。
        CHECK(model.activeEditor() == c);
    }

    // ---- focusRecentEditorAfterClose ----
    {
        EditorGroupModel model;
        model.setFocusRecentEditorAfterClose(true);
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        auto a = model.openEditor(in(QStringLiteral("a")), pinned).editor;
        model.openEditor(in(QStringLiteral("b")), pinned);
        model.openEditor(in(QStringLiteral("c")), pinned);
        model.setActive(a); // MRU: a c b
        model.closeEditor(a);
        // active 后 mru[1] = c。
        CHECK(res(model.activeEditor()) == QStringLiteral("c"));
    }

    // ---- moveEditor + sticky 事件 ----
    {
        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        auto a = model.openEditor(in(QStringLiteral("a")), pinned).editor;
        auto b = model.openEditor(in(QStringLiteral("b")), pinned).editor;
        auto c = model.openEditor(in(QStringLiteral("c")), pinned).editor;
        std::vector<IGroupModelChangeEvent> events;
        auto sub = model.onDidModelChange([&](const IGroupModelChangeEvent &e) { events.push_back(e); });
        model.moveEditor(c, 0);
        CHECK((seq(model.getEditors(EditorsOrder::Sequential)) == std::vector<QString>{"c", "a", "b"}));
        CHECK(hasKind(events, GroupModelChangeKind::EditorMove));
        // 越界夹取到末尾。
        model.moveEditor(c, 999);
        CHECK(model.isLast(c));
    }

    // ---- pin / unpin ----
    {
        EditorGroupModel model;
        auto a = model.openEditor(in(QStringLiteral("a"))).editor; // preview
        CHECK(!model.isPinned(a));
        model.pin(a);
        CHECK(model.isPinned(a));
        CHECK(model.previewEditor() == nullptr);
        auto b = model.openEditor(in(QStringLiteral("b"))); // 新 preview
        CHECK(model.previewEditor() == b.editor);
        model.unpin(a);
        CHECK(!model.isPinned(a));
        CHECK(model.previewEditor() == a);
        // unpin 关掉旧 preview（b）。
        CHECK(!model.contains(b.editor));
    }

    // ---- transient ----
    {
        EditorGroupModel model;
        IEditorOpenOptions opts;
        opts.transient = true;
        auto a = model.openEditor(in(QStringLiteral("a")), opts).editor;
        CHECK(model.isTransient(a));
        model.setTransient(a, false);
        CHECK(!model.isTransient(a));
    }

    // ---- lock / group 事件 ----
    {
        EditorGroupModel model;
        std::vector<IGroupModelChangeEvent> events;
        auto sub = model.onDidModelChange([&](const IGroupModelChangeEvent &e) { events.push_back(e); });
        model.lock(true);
        CHECK(model.isLocked());
        CHECK(hasKind(events, GroupModelChangeKind::GroupLocked));
        model.lock(true); // 幂等，不再发
        int lockedCount = 0;
        for (const auto &e : events)
            if (e.kind == GroupModelChangeKind::GroupLocked)
                ++lockedCount;
        CHECK(lockedCount == 1);
        model.setIndex();
        model.setLabel();
        model.fireGroupActive();
        CHECK(hasKind(events, GroupModelChangeKind::GroupIndex));
        CHECK(hasKind(events, GroupModelChangeKind::GroupLabel));
        CHECK(hasKind(events, GroupModelChangeKind::GroupActive));
    }

    // ---- editor label/capabilities/willDispose 转发事件（对位基准 registerEditorListeners）----
    {
        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        auto e = model.openEditor(in(QStringLiteral("x")), pinned).editor;
        std::vector<IGroupModelChangeEvent> events;
        auto sub = model.onDidModelChange([&](const IGroupModelChangeEvent &ev) { events.push_back(ev); });
        model.notifyEditorLabel(e);
        model.notifyEditorCapabilities(e);
        model.notifyEditorWillDispose(e);
        model.notifyEditorDirty(e);
        CHECK(hasKind(events, GroupModelChangeKind::EditorLabel));
        CHECK(hasKind(events, GroupModelChangeKind::EditorCapabilities));
        CHECK(hasKind(events, GroupModelChangeKind::EditorWillDispose));
        CHECK(hasKind(events, GroupModelChangeKind::EditorDirty));
        // 事件带正确的 editor 与 index。
        for (const auto &ev : events)
        {
            CHECK(ev.editor.has_value());
            CHECK(ev.editorIndex.has_value() && *ev.editorIndex == 0);
        }
    }

    // ---- IDisposable 撤销 ----
    {
        EditorGroupModel model;
        int count = 0;
        auto sub = model.onDidModelChange([&](const IGroupModelChangeEvent &) { ++count; });
        model.openEditor(in(QStringLiteral("a")));
        CHECK(count > 0); // 一次 open 触发 open/active/selection 多个事件
        const int afterOpen = count;
        sub->dispose();
        sub->dispose(); // 幂等
        model.openEditor(in(QStringLiteral("b")));
        CHECK(count == afterOpen); // 不再收到
    }

    // ---- serialize / deserialize ----
    {
        auto serialize = [](const EditorInputPtr &editor) -> std::optional<QString> {
            return editor->resource().resource;
        };
        auto deserialize = [](const QString &, const QString &value) -> EditorInputPtr { return in(value); };

        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        model.openEditor(in(QStringLiteral("a")), pinned);
        model.openEditor(in(QStringLiteral("b")), pinned);
        auto c = model.openEditor(in(QStringLiteral("c"))).editor; // preview
        model.setActive(c);
        model.setSerializers(serialize, deserialize);

        const auto data = model.serialize();
        CHECK(data.editors.size() == 3);
        CHECK(data.mru.size() == 3);
        CHECK(data.preview.has_value());

        // 构造期注入序列化器，deserialize 在构造中即可重建输入。
        EditorGroupModel restored(data, std::nullopt, serialize, deserialize);
        CHECK(restored.count() == 3);
        CHECK(restored.id() == data.id);
        CHECK((seq(restored.getEditors(EditorsOrder::Sequential)) == std::vector<QString>{"a", "b", "c"}));
        // active 由 mru[0] 恢复：serialize 的 mru 首项是 c。
        CHECK(res(restored.activeEditor()) == QStringLiteral("c"));
        // preview 索引恢复。
        CHECK(restored.previewEditor() != nullptr);
        CHECK(res(restored.previewEditor()) == QStringLiteral("c"));
    }

    // ---- clone ----
    {
        EditorGroupModel model;
        IEditorOpenOptions pinned;
        pinned.pinned = true;
        pinned.active = true;
        model.openEditor(in(QStringLiteral("a")), pinned);
        model.openEditor(in(QStringLiteral("b")), pinned);
        auto clone = model.clone();
        CHECK(clone->count() == 2);
        CHECK(clone->id() != model.id()); // clone 分配新 id（对位基准）
    }

    // ---- F7 页签双击决策（对位 multiEditorTabsControl.ts:1261-1287）----
    {
        // 默认值与枚举合法性（editor.ts:67 默认 'expand'；EnumVerifier 值域）。
        CHECK(MultiEditorTabsControl::defaultDoubleClickTabMode() == QStringLiteral("expand"));
        CHECK(MultiEditorTabsControl::isDoubleClickTabModeValid(QStringLiteral("maximize")));
        CHECK(MultiEditorTabsControl::isDoubleClickTabModeValid(QStringLiteral("expand")));
        CHECK(MultiEditorTabsControl::isDoubleClickTabModeValid(QStringLiteral("off")));
        CHECK(!MultiEditorTabsControl::isDoubleClickTabModeValid(QStringLiteral("bogus")));
        CHECK(!MultiEditorTabsControl::isDoubleClickTabModeValid(QString()));
        // 非法值回落默认（对位 EnumVerifier defaultValue 回退）。
        CHECK(MultiEditorTabsControl::normalizeDoubleClickTabMode(QStringLiteral("bogus")) == QStringLiteral("expand"));
        CHECK(MultiEditorTabsControl::normalizeDoubleClickTabMode(QStringLiteral("off")) == QStringLiteral("off"));

        // 双击未固定页 → Pin，与 mode 无关（基准 else 分支直接 pinEditor）。
        CHECK(MultiEditorTabsControl::onTabDoubleClick(true, false, QStringLiteral("maximize")) ==
              MultiEditorTabsControl::DoubleClickTabAction::Pin);
        CHECK(MultiEditorTabsControl::onTabDoubleClick(true, false, QStringLiteral("off")) ==
              MultiEditorTabsControl::DoubleClickTabAction::Pin);
        CHECK(MultiEditorTabsControl::onTabDoubleClick(true, false, QStringLiteral("bogus")) ==
              MultiEditorTabsControl::DoubleClickTabAction::Pin);

        // 双击已固定页 → 按 mode 切组尺寸；off → 无动作。
        CHECK(MultiEditorTabsControl::onTabDoubleClick(true, true, QStringLiteral("maximize")) ==
              MultiEditorTabsControl::DoubleClickTabAction::ToggleGroup);
        CHECK(MultiEditorTabsControl::onTabDoubleClick(true, true, QStringLiteral("expand")) ==
              MultiEditorTabsControl::DoubleClickTabAction::ToggleGroup);
        CHECK(MultiEditorTabsControl::onTabDoubleClick(true, true, QStringLiteral("off")) ==
              MultiEditorTabsControl::DoubleClickTabAction::None);
        CHECK(MultiEditorTabsControl::onTabDoubleClick(true, true, QStringLiteral("bogus")) ==
              MultiEditorTabsControl::DoubleClickTabAction::ToggleGroup);

        // 点在页签栏空白（无 editor）→ 无动作。
        CHECK(MultiEditorTabsControl::onTabDoubleClick(false, false, QStringLiteral("expand")) ==
              MultiEditorTabsControl::DoubleClickTabAction::None);
        CHECK(MultiEditorTabsControl::onTabDoubleClick(false, true, QStringLiteral("expand")) ==
              MultiEditorTabsControl::DoubleClickTabAction::None);
    }

    // ---- F7 真实 pin：预览页 pin 后 isPinned 翻转（对位 groupView.pinEditor）----
    {
        EditorGroupModel model;
        IEditorOpenOptions preview;
        preview.pinned = false; // 预览态打开 → m_preview 指向它
        preview.active = true;
        auto p = in(QStringLiteral("preview.cpp"));
        model.openEditor(p, preview);
        CHECK(!model.isPinned(p));
        CHECK(model.previewEditor() == p);
        auto pinned = model.pin(p); // 双击未固定页的真实动作
        CHECK(pinned == p);
        CHECK(model.isPinned(p));
        CHECK(model.previewEditor() == nullptr);
        // 二次 pin 幂等：doPin 内 isPinned 守卫直接返回，状态不变（pin 仍返回该 editor）。
        CHECK(model.pin(p) == p);
        CHECK(model.isPinned(p));
        CHECK(model.previewEditor() == nullptr);
    }

    std::fprintf(stdout, "[PASS] test_editor_group_model\n");
}

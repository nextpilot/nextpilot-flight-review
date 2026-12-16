#pragma once

// VSCode `src/vs/workbench/common/editor/editorGroupModel.ts`（1.148.0）的 C++ 对位。
//
// 这是编辑器组的「唯一状态源」：editors（顺序）/ mru（最近使用）/ preview / sticky /
// selection（第一个是 active）/ transient / locked 全部在此维护；视图（EditorGroupView /
// ADS 页签）只消费本模型发出的 onDidModelChange 事件来呈现，不自行持有编辑器顺序。
//
// 基准类型逐项对位：
//   GroupIdentifier / EditorsOrder / GroupModelChangeKind / EditorCloseContext /
//   SideBySideEditor / EditorOpenPositioning（本仓内聚为枚举）
//   IEditorOpenOptions / IEditorOpenResult / IEditorCloseResult
//   ISerializedEditorInput / ISerializedEditorGroupModel / isSerializedEditorGroupModel
//   IGroupModelChangeEvent / IGroupEditorChangeEvent / IGroupEditorOpenEvent /
//   IGroupEditorMoveEvent / IGroupEditorCloseEvent + 对应 isXxxEvent
//   IReadonlyEditorGroupModel / IEditorGroupModel / EditorGroupModel
//
// C++ 承载差异（合法例外）：
//   - EditorInput → std::shared_ptr<EditorInput>（基准用对象引用，本仓共享输入按值持有）。
//   - Event<T> → 回调 + IDisposable 撤销句柄（本仓统一事件承载；headless 不依赖 QObject）。
//   - `editor.matches(candidate)` → 相等或资源身份（IResourceEditorInput::operator==）比较。
//   - SideBySideEditorInput / IUntypedEditorInput / IMatchEditorOptions（strictEquals、
//     supportSideBySide）本仓无对位类：签章保留枚举与字段形态，匹配只走资源身份；
//     序列化注册表 Registry<IEditorFactoryRegistry> 由构造注入的 serialize/deserialize
//     回调承担（本仓无独立 registry 模板）。

#include "base/common/lifecycle.h"
#include "workbench/common/editor/editorInput.h"

#include <QString>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::workbench {

// 对位基准 editor.ts:1264 type GroupIdentifier = number。
using GroupIdentifier = int;

// 对位基准 editor.ts:1736 EditorsOrder。
enum class EditorsOrder
{
    MostRecentlyActive, // 最近激活优先（读 mru）
    Sequential          // 顺序（读 editors）
};

// 对位基准 editor.ts:1266 const enum GroupModelChangeKind。
enum class GroupModelChangeKind
{
    GroupActive,
    GroupIndex,
    GroupLabel,
    GroupLocked,
    EditorsSelection,
    EditorOpen,
    EditorClose,
    EditorMove,
    EditorActive,
    EditorLabel,
    EditorCapabilities,
    EditorPin,
    EditorTransient,
    EditorSticky,
    EditorDirty,
    EditorWillDispose,
};

// 对位基准 editor.ts:1185 enum EditorCloseContext。
enum class EditorCloseContext
{
    Unknown,
    Replace,
    Move,
    Unpin,
};

// 对位基准 editor.ts:1371 enum SideBySideEditor（本仓无 SideBySideEditorInput，签章保留）。
enum class SideBySideEditor
{
    Primary = 1,
    Secondary = 2,
    Both = 3,
    Any = 4,
};

// 基准 editorGroupModel.ts:16 EditorOpenPositioning（本仓内聚为枚举）。
enum class EditorOpenPositioning
{
    Left,
    Right,
    First,
    Last,
};

// EditorInputPtr 定义在 editorInput.h（共享输入句柄）。

// 对位基准 editorGroupModel.ts:23 IEditorOpenOptions。
struct IEditorOpenOptions
{
    bool pinned = false;
    bool sticky = false;
    bool transient = false;
    bool active = false;
    std::vector<EditorInputPtr> inactiveSelection;
    // index 缺省表示「 unspecified 」：用 optional 区分「未指定」与「插到 0」。
    std::optional<int> index;
    std::optional<SideBySideEditor> supportSideBySide;
};

// 对位基准 editorGroupModel.ts:33 IEditorOpenResult。
struct IEditorOpenResult
{
    EditorInputPtr editor;
    bool isNew = false;
};

// 对位基准 editorGroupModel.ts:144 IEditorCloseResult（基准为 private interface，这里具名）。
struct IEditorCloseResult
{
    EditorInputPtr editor;
    EditorCloseContext context = EditorCloseContext::Unknown;
    int editorIndex = -1;
    bool sticky = false;
};

// 对位基准 editorGroupModel.ts:38 ISerializedEditorInput。
struct ISerializedEditorInput
{
    QString id;
    QString value;
};

// 对位基准 editorGroupModel.ts:43 ISerializedEditorGroupModel。
struct ISerializedEditorGroupModel
{
    GroupIdentifier id = 0;
    bool locked = false;
    std::vector<ISerializedEditorInput> editors;
    std::vector<int> mru;
    std::optional<int> preview;
    std::optional<int> sticky;
};

// 对位基准 isSerializedEditorGroupModel（editorGroupModel.ts:52）。
inline bool isSerializedEditorGroupModel(const ISerializedEditorGroupModel &candidate)
{
    return !candidate.editors.empty() || !candidate.mru.empty() || candidate.preview.has_value() ||
           candidate.sticky.has_value() || candidate.locked;
}

// 对位基准 editorGroupModel.ts:58 IGroupModelChangeEvent。
// C++ 用单一结构 + optional 字段承载 TS 的联合接口族，字段含义按 kind 解释：
//   - editor / editorIndex：editor 相关事件必带。
//   - oldEditorIndex：仅 EDITOR_MOVE。
//   - closeContext / sticky：仅 EDITOR_CLOSE。
struct IGroupModelChangeEvent
{
    GroupModelChangeKind kind = GroupModelChangeKind::GroupActive;
    std::optional<EditorInputPtr> editor;
    std::optional<int> editorIndex;
    std::optional<int> oldEditorIndex;
    std::optional<EditorCloseContext> closeContext;
    std::optional<bool> sticky;
};

// 对位基准 isGroupEditorChangeEvent（editorGroupModel.ts:84）。
inline bool isGroupEditorChangeEvent(const IGroupModelChangeEvent &event)
{
    return event.editor.has_value() && event.editorIndex.has_value();
}

// 对位基准 isGroupEditorOpenEvent（editorGroupModel.ts:95）。
inline bool isGroupEditorOpenEvent(const IGroupModelChangeEvent &event)
{
    return event.kind == GroupModelChangeKind::EditorOpen && event.editorIndex.has_value();
}

// 对位基准 isGroupEditorMoveEvent（editorGroupModel.ts:113）。
inline bool isGroupEditorMoveEvent(const IGroupModelChangeEvent &event)
{
    return event.kind == GroupModelChangeKind::EditorMove && event.editorIndex.has_value() &&
           event.oldEditorIndex.has_value();
}

// 对位基准 isGroupEditorCloseEvent（editorGroupModel.ts:138）。
inline bool isGroupEditorCloseEvent(const IGroupModelChangeEvent &event)
{
    return event.kind == GroupModelChangeKind::EditorClose && event.editorIndex.has_value() &&
           event.closeContext.has_value() && event.sticky.has_value();
}

// 对位基准 editor.ts IFindEditorOptions / IMatchEditorOptions（editorGroupModel.ts 入参）。
struct IMatchEditorOptions
{
    bool strictEquals = false;
    std::optional<SideBySideEditor> supportSideBySide;
};

// 序列化回调：对位基准 Registry<IEditorFactoryRegistry>.getEditorSerializer —— 把
// EditorInput 转成可存字符串；返回 nullopt 表示该输入不可序列化（基准 canSerialize=false）。
// id 由实现方从 EditorInput 的 typeId 给出（本仓以 resource().mime 承载）。
using EditorSerializeFn = std::function<std::optional<QString>(const EditorInputPtr &)>;
using EditorDeserializeFn = std::function<EditorInputPtr(const QString &id, const QString &value)>;

// 对位基准 EditorGroupModel extends Disposable implements IEditorGroupModel
// （editorGroupModel.ts:185）。
class EditorGroupModel final : public base::Disposable
{
public:
    // 构造：传序列化态走 deserialize（并抬高 ID 生成器），否则分配新 id。
    // serializers 在构造期注入，确保带序列化态构造时 deserialize 可用（对位基准 DI 注入 registry）。
    explicit EditorGroupModel(std::optional<ISerializedEditorGroupModel> serialized = std::nullopt,
                              std::optional<GroupIdentifier> forcedId = std::nullopt,
                              EditorSerializeFn serialize = nullptr, EditorDeserializeFn deserialize = nullptr);
    ~EditorGroupModel() override;

    EditorGroupModel(const EditorGroupModel &) = delete;
    EditorGroupModel &operator=(const EditorGroupModel &) = delete;

    // 注入序列化器（对位基准的 editor factory registry）。
    void setSerializers(EditorSerializeFn serialize, EditorDeserializeFn deserialize);

    // 配置：对位基准 onConfigurationUpdated 的两个读取值。
    void setOpenPositioning(EditorOpenPositioning positioning) { m_openPositioning = positioning; }
    void setFocusRecentEditorAfterClose(bool focus) { m_focusRecentEditorAfterClose = focus; }

    // ---- events ----
    std::unique_ptr<base::IDisposable> onDidModelChange(std::function<void(const IGroupModelChangeEvent &)> listener);

    // ---- IReadonlyEditorGroupModel ----
    GroupIdentifier id() const { return m_id; }
    int count() const { return int(m_editors.size()); }
    int stickyCount() const { return m_sticky + 1; }
    bool isLocked() const { return m_locked; }
    EditorInputPtr activeEditor() const;
    EditorInputPtr previewEditor() const { return m_preview; }
    std::vector<EditorInputPtr> selectedEditors() const; // 按 editors 顺序返回

    std::vector<EditorInputPtr> getEditors(EditorsOrder order, bool excludeSticky = false) const;
    EditorInputPtr getEditorByIndex(int index) const;
    int indexOf(const EditorInputPtr &candidate, const std::vector<EditorInputPtr> *editors = nullptr,
                const IMatchEditorOptions &options = {}) const;
    bool isActive(const EditorInputPtr &candidate) const;
    bool isPinned(const EditorInputPtr &candidate) const;
    // 对位基准 isSticky(editorOrIndex: EditorInput | number)。
    bool isSticky(const EditorInputPtr &candidate) const;
    bool isSticky(int index) const;
    bool isTransient(const EditorInputPtr &candidate) const;
    bool isSelected(const EditorInputPtr &candidate) const;
    bool isFirst(const EditorInputPtr &candidate) const;
    bool isLast(const EditorInputPtr &candidate) const;
    std::optional<std::pair<EditorInputPtr, int>> findEditor(const EditorInputPtr &candidate,
                                                             const IMatchEditorOptions &options = {}) const;
    bool contains(const EditorInputPtr &candidate, const IMatchEditorOptions &options = {}) const;

    // ---- IEditorGroupModel（可变）----
    IEditorOpenResult openEditor(const EditorInputPtr &candidate, const IEditorOpenOptions &options = {});
    std::optional<IEditorCloseResult> closeEditor(const EditorInputPtr &candidate,
                                                  EditorCloseContext context = EditorCloseContext::Unknown,
                                                  bool openNext = true);
    EditorInputPtr moveEditor(const EditorInputPtr &candidate, int toIndex);
    EditorInputPtr setActive(const EditorInputPtr &candidate); // 空指针 = 组激活
    void setSelection(const EditorInputPtr &activeSelected, const std::vector<EditorInputPtr> &inactiveSelected);
    void setIndex();
    void setLabel();

    EditorInputPtr pin(const EditorInputPtr &candidate);
    EditorInputPtr unpin(const EditorInputPtr &candidate);
    EditorInputPtr stick(const EditorInputPtr &candidate);
    EditorInputPtr unstick(const EditorInputPtr &candidate);
    EditorInputPtr setTransient(const EditorInputPtr &candidate, bool transient);

    void lock(bool locked);

    // 组状态事件（基准 setIndex/setLabel/setGroupActive 只发事件，不存值）。
    void fireGroupActive();

    std::unique_ptr<EditorGroupModel> clone() const;
    ISerializedEditorGroupModel serialize() const;

    // 脏/标签/能力/销毁变化由外部转发（基准 registerEditorListeners 重发 EditorInput 事件）。
    // 本仓 EditorInput 事件由宿主经这四个入口注入，逐一 fire 对应的 GroupModelChangeKind。
    void notifyEditorDirty(const EditorInputPtr &editor);
    void notifyEditorLabel(const EditorInputPtr &editor);
    void notifyEditorCapabilities(const EditorInputPtr &editor);
    void notifyEditorWillDispose(const EditorInputPtr &editor);

private:
    // ---- listeners（对位基准 Emitter）----
    struct Listener
    {
        std::function<void(const IGroupModelChangeEvent &)> fn;
        bool alive = true;
    };
    std::vector<std::shared_ptr<Listener>> m_listeners;
    void fire(const IGroupModelChangeEvent &event);

    // ---- helpers（对位基准私有方法）----
    bool matches(const EditorInputPtr &editor, const EditorInputPtr &candidate,
                 const IMatchEditorOptions &options = {}) const;
    void splice(int index, bool del, const EditorInputPtr &editor = nullptr);
    void replaceEditor(const EditorInputPtr &toReplace, const EditorInputPtr &replaceWith, int replaceIndex,
                       bool openNext = true);
    std::optional<IEditorCloseResult> doCloseEditor(const EditorInputPtr &candidate, EditorCloseContext context,
                                                    bool openNext);
    void doSetTransient(const EditorInputPtr &editor, int editorIndex, bool transient);
    void doPin(const EditorInputPtr &editor, int editorIndex);
    void doUnpin(const EditorInputPtr &editor, int editorIndex);
    void doStick(const EditorInputPtr &editor, int editorIndex);
    void doUnstick(const EditorInputPtr &editor, int editorIndex);
    void doSetSelection(const EditorInputPtr &activeSelected, std::optional<int> activeSelectedIndex,
                        const std::vector<EditorInputPtr> &inactiveSelected);
    bool doIsSelected(const EditorInputPtr &editor) const;
    void setEditorActive(const EditorInputPtr &candidate);
    GroupIdentifier deserialize(const ISerializedEditorGroupModel &data);

    static GroupIdentifier nextId();

private:
    GroupIdentifier m_id = 0;
    std::vector<EditorInputPtr> m_editors;
    std::vector<EditorInputPtr> m_mru;
    std::vector<EditorInputPtr> m_selection; // 第一个是 active；按选择顺序
    EditorInputPtr m_preview;
    std::vector<EditorInputPtr> m_transient;
    int m_sticky = -1; // 首个 sticky 的 index；-1 表示无 sticky
    bool m_locked = false;

    EditorOpenPositioning m_openPositioning = EditorOpenPositioning::Right;
    bool m_focusRecentEditorAfterClose = false;

    EditorSerializeFn m_serialize;
    EditorDeserializeFn m_deserialize;
};

} // namespace nextpilot::plotscope::workbench

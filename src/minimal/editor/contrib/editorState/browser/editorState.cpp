#include "editor/contrib/editorState/browser/editorState.h"

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

// ---- editorState.ts:92 / :131 两个 CancellationTokenSource ----

EditorStateCancellationTokenSource::EditorStateCancellationTokenSource(editor::ICodeEditor *editor, int flags)
    : EditorKeybindingCancellationTokenSource(editor)
{
    // 载体差异 1：基准按 flags 订阅四类编辑器事件即时取消；本仓事件面不齐，构造即按 flags
    // 捕获 EditorState 快照，取消语义收敛为 validate() 轮询 + cancelOperation 显式路径。
    (void)flags;
}

TextModelCancellationTokenSource::TextModelCancellationTokenSource(QObject *model) : m_model(model)
{
    // 载体差异：本仓无 ITextModel.onDidChangeContent 的事件面接入，内容变化取消由调用方
    // 显式 cancel() 驱动（对位基准订阅语义，登记同文件头注 1）。
}

namespace {
using editor::ICodeEditor;

// 对位 editorState.ts:39 modelVersionId 指纹 `uri#versionId`（原载体差异 3 的
// `uri#len:lines:modify` 三 SCI 读数，收敛为契约 model.getVersionId()）。
QString modelVersionId(editor::ICodeEditor *editor)
{
    if (!editor || !editor->hasModel())
        return QString();
    const int versionId = editor->getModel()->getVersionId();
    return QStringLiteral("%1#%2").arg(editor->modelUri(), QString::number(versionId));
}

} // namespace

EditorState::EditorState(editor::ICodeEditor *editor, int flags) : m_flags(flags)
{
    // 对位 editorState.ts :41-68 构造：按 flag 捕获（未捕获面用空/哨兵值承载）。
    if ((m_flags & Value) != 0)
        m_modelVersionId = modelVersionId(editor);
    if ((m_flags & Position) != 0)
    {
        // 对位 editorState.ts:43 editor.getPosition()（行列一次读取，取代 GETCURRENTPOS+GETCOLUMN）。
        m_hasPosition = true;
        const core::Position pos = editor ? editor->getPosition() : core::Position();
        m_positionLine1 = pos.lineNumber;
        m_positionColumn1 = pos.column;
    }
    if ((m_flags & Selection) != 0)
    {
        m_hasSelection = true;
        const core::Selection sel = editor ? editor->getSelection() : core::Selection();
        m_selStartLine1 = sel.startLineNumber;
        m_selStartColumn1 = sel.startColumn;
        m_selEndLine1 = sel.endLineNumber;
        m_selEndColumn1 = sel.endColumn;
    }
    if ((m_flags & Scroll) != 0)
    {
        // 对位 editorState.ts:47 editor.getScrollLeft()/getScrollTop()（契约滚动面）。
        m_scrollLeft = static_cast<long>(editor ? editor->getScrollLeft() : -1);
        m_scrollTop = static_cast<long>(editor ? editor->getScrollTop() : -1);
    }
    else
    {
        m_scrollLeft = -1;
        m_scrollTop = -1;
    }
}

bool EditorState::equals(const EditorState &other) const
{
    // 对位 editorState.ts :92 _equals：逐 flag 比对（flags 不同即不等）。
    if (m_flags != other.m_flags)
        return false;
    if ((m_flags & Value) != 0 && m_modelVersionId != other.m_modelVersionId)
        return false;
    if ((m_flags & Scroll) != 0 && (m_scrollLeft != other.m_scrollLeft || m_scrollTop != other.m_scrollTop))
        return false;
    if ((m_flags & Position) != 0 &&
        (m_hasPosition != other.m_hasPosition || m_positionLine1 != other.m_positionLine1 ||
         m_positionColumn1 != other.m_positionColumn1))
        return false;
    if ((m_flags & Selection) != 0 &&
        (m_hasSelection != other.m_hasSelection || m_selStartLine1 != other.m_selStartLine1 ||
         m_selStartColumn1 != other.m_selStartColumn1 || m_selEndLine1 != other.m_selEndLine1 ||
         m_selEndColumn1 != other.m_selEndColumn1))
        return false;
    return true;
}

bool EditorState::validate(editor::ICodeEditor *editor) const
{
    // 对位 :120 validate：以同 flags 重建当前状态比对（基准 new EditorState(editor, flags)）。
    return equals(EditorState(editor, m_flags));
}

EditorCancellationTokens &EditorCancellationTokens::instance()
{
    static EditorCancellationTokens service; // NOLINT(bugprone-throwing-static-initialization)
    return service;
}

int EditorCancellationTokens::add(editor::ICodeEditor *editor, foundation::CancellationTokenSource *cts)
{
    // 对位 keybindingCancellation.ts :50-77 add：入栈（key 置 true 语义 → cancellableOperation）。
    EditorTokens &data = m_tokens[editor];
    static int s_nextId = 0;
    const int id = ++s_nextId;
    data.tokens.append({id, cts});
    return id;
}

void EditorCancellationTokens::remove(editor::ICodeEditor *editor, int id)
{
    // 对位 :64-75 remove w/o cancellation：去登记不动 token。
    const auto it = m_tokens.find(editor);
    if (it == m_tokens.end())
        return;
    for (int i = 0; i < it->tokens.size(); ++i)
    {
        if (it->tokens.at(i).first == id)
        {
            it->tokens.removeAt(i);
            break;
        }
    }
    if (it->tokens.isEmpty())
        m_tokens.erase(it);
}

void EditorCancellationTokens::cancel(editor::ICodeEditor *editor)
{
    // 对位 :81-98 cancel：弹出栈顶并取消（remove with cancellation）。
    const auto it = m_tokens.find(editor);
    if (it == m_tokens.end())
        return;
    if (!it->tokens.isEmpty())
    {
        it->tokens.takeLast().second->cancel();
        if (it->tokens.isEmpty())
            m_tokens.erase(it);
    }
}

bool EditorCancellationTokens::cancellableOperation(editor::ICodeEditor *editor) const
{
    // 载体差异 2：ctxCancellableOperation 记账读取面（基准 context key）。
    const auto it = m_tokens.constFind(editor);
    return it != m_tokens.constEnd() && !it->tokens.isEmpty();
}

EditorKeybindingCancellationTokenSource::EditorKeybindingCancellationTokenSource(editor::ICodeEditor *editor)
    : m_source()
{
    // 对位 :104-112：构造即登记（_unregister 由析构承载，载体差异：裸指针 + 显式析构去登记；
    // 基类 final → 组合承载，服务表存内部 source 指针）。
    m_editor = editor;
    m_registrationId = EditorCancellationTokens::instance().add(editor, &m_source);
}

EditorKeybindingCancellationTokenSource::~EditorKeybindingCancellationTokenSource()
{
    // 对位 _unregister()：remove w/o cancellation（不取消）。服务表按编辑器指针分桶、
    // 按 id 匹配删除，全程不 deref 编辑器，无悬挂风险。
    EditorCancellationTokens::instance().remove(m_editor, m_registrationId);
}

namespace {

// 对位 keybindingCancellation.ts :117-130：editor.cancelOperation（ESC 取消可取消操作，
// precondition ctxCancellableOperation → 载体差异 2 的记账读取面）。
class CancelOperationCommand final : public EditorCommand
{
public:
    CancelOperationCommand()
        : EditorCommand(ICommandOptions{QStringLiteral("editor.cancelOperation"),
                                        /*precondition*/ std::function<bool()>(), QVariantMap(),
                                        QList<ICommandMenuOptions>()})
    {
        // 载体差异：基准 precondition ctxCancellableOperation 是动态 context key——本仓以
        // EditorCancellationTokens 记账在 runEditorCommand 内自校验（非空才动作）。
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                              const QVariantMap &) override
    {
        EditorCancellationTokens::instance().cancel(editor);
        return QVariant();
    }
};

struct EditorStateRegistrar
{
    EditorStateRegistrar() { registerEditorCommand(new CancelOperationCommand()); }
};

const EditorStateRegistrar s_editorStateRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

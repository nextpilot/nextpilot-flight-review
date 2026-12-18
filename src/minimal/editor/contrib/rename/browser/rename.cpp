#include "editor/contrib/rename/browser/rename.h"

#include "editor/contrib/rename/browser/renameWidget.h"

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/editOperation.h"
#include "platform/commands/common/commands.h"

namespace nextpilot::plotscope::editor {

// 对位 :43 RenameSkeleton。ctor 持 providers 快照（registry.ordered 由调用方传入）。
RenameSkeleton::RenameSkeleton(const OutlineTarget &model, const core::Position &position,
                               const QList<RenameProvider *> &providers)
    : m_providers(providers), m_position(position), m_model(model)
{
}

// 对位 resolveRenameLocation：逐 provider 试 prepareRename（本仓 resolveRenameLocation 由
// prepareRename 承载），命中即构造 RenameLocation{range, text} 返回。
bool RenameSkeleton::resolveRenameLocation(RenameLocation &out)
{
    for (; m_providerRenameIdx < m_providers.size(); ++m_providerRenameIdx)
    {
        RenameProvider *provider = m_providers.at(m_providerRenameIdx);
        if (!provider)
        {
            continue;
        }
        core::IRange range;
        if (provider->prepareRename(m_model, m_position.lineNumber, m_position.column, range))
        {
            out.range = range;
            out.text.clear(); // 基准 resolveRenameLocation 的 placeholder 面本仓不承载
            return true;
        }
    }
    return false;
}

namespace {
using editor::ICodeEditor;

// 光标所在词的字节边界（对位 ITextModel.getWordAtPosition；承载层用 SCI 分词语义）。
QPair<int, int> wordBytesAt(editor::ITextModel *model, int offset)
{
    const core::Position caret = model->getPositionAt(offset);
    const auto word = model->getWordAtPosition(caret);
    if (!word.has_value())
        return {offset, offset};
    return {model->getOffsetAt(core::Position(caret.lineNumber, word->startColumn)),
            model->getOffsetAt(core::Position(caret.lineNumber, word->endColumn))};
}

OutlineTarget targetOf(editor::ICodeEditor *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->getModel()->getValue().toUtf8();
    return target;
}

// 对位 rename.ts :210 applyRenameEdits（基准 provideRenameEdits 结果应用——基准经
// BulkEditService 跨文档；本仓单文档 TextEdit[] 逐条应用，undo 单组，载体差异同 format）。
bool applyRenameEdits(editor::ICodeEditor *editor, const QList<RenameLocation> &edits, const QString &newName)
{
    if (edits.isEmpty())
        return false;
    // 对位基准 WorkspaceEdit → ISingleEditOperation[]，整批经 executeEdits 一次落地（单撤销单元）。
    QList<core::ISingleEditOperation> operations;
    operations.reserve(edits.size());
    for (const RenameLocation &loc : edits)
    {
        const core::Range range(loc.range.startLineNumber, loc.range.startColumn, loc.range.endLineNumber,
                                loc.range.endColumn);
        operations.append(core::EditOperation::replace(range, newName));
    }
    return editor->executeEdits(QStringLiteral("rename"), operations);
}

} // namespace

RenameController::RenameController(editor::ICodeEditor *editor)
    : m_editor(editor), m_widget(new RenameWidget(editor, this))
{
    // 对位 rename.ts :380 accept(newName)/cancelRenameInput 与 widget 回调链。
    m_widget->setCallbacks([this](const QString &newName) { accept(newName); }, [this]() { cancel(); });
}

void RenameController::dispose()
{
    m_renaming = false;
    m_editor = nullptr;
}

RenameController *RenameController::get(editor::ICodeEditor *editor)
{
    return static_cast<RenameController *>(editor->getContribution(QString::fromUtf8(ID)));
}

bool RenameController::run()
{
    // 对位 :170-260 run：光标位置 prepareRename 校验（provider 可选实现；未实现直接
    // 以 provideRenameEdits 是否命中判定）。不可重命名 → 状态栏提示（载体：notifyStatusChanged）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    m_positionLine1 = m_editor->currentLine();
    m_positionColumn1 = m_editor->currentColumn();
    const QList<RenameProvider *> providers = renameProviderRegistry().orderedFor(m_editor->languageId());
    for (RenameProvider *provider : providers)
    {
        core::IRange range;
        if (provider->prepareRename(targetOf(m_editor), m_positionLine1, m_positionColumn1, range))
        {
            m_prepareRange = range;
            m_renaming = true;
            return true;
        }
    }
    // 无 prepareRename 实现：直接进入改名态，范围 = 光标词形区间。
    // 词边界经契约 getWordAtPosition（承载层 SCI 分词），字节换算走 getOffsetAt。
    const int pos = m_editor->positionFromLineColumn(m_positionLine1, m_positionColumn1);
    const QPair<int, int> wordBytes = wordBytesAt(m_editor->getModel(), pos);
    const int wordStart = wordBytes.first;
    const int wordEnd = wordBytes.second;
    core::IRange wordRange;
    wordRange.startLineNumber = m_positionLine1 + 1;
    wordRange.startColumn = m_editor->getModel()->getPositionAt(wordStart).column;
    wordRange.endLineNumber = m_positionLine1 + 1;
    wordRange.endColumn = m_editor->getModel()->getPositionAt(wordEnd).column;
    m_prepareRange = wordRange;
    m_renaming = true;
    // 对位 beginRename 输入框打开语义：renameWidget 呈现。
    const QString currentName =
        QString::fromUtf8(m_editor->getModel()->getValue().toUtf8().mid(wordStart, (wordEnd) - (wordStart)));
    m_widget->showAt(m_prepareRange, currentName);
    return true;
}

bool RenameController::accept(const QString &newName)
{
    // 对位 :280-350 accept：当前态 → provider.provideRenameEdits → 应用 → 清态。
    if (!m_editor || !m_editor->hasModel() || !m_renaming)
        return false;
    const QList<RenameProvider *> providers = renameProviderRegistry().orderedFor(m_editor->languageId());
    bool applied = false;
    for (RenameProvider *provider : providers)
    {
        const QList<RenameLocation> edits =
            provider->provideRenameEdits(targetOf(m_editor), m_positionLine1, m_positionColumn1, newName);
        if (!edits.isEmpty())
        {
            applied = applyRenameEdits(m_editor, edits, newName);
            break; // 基准 first provider wins（orderedByScore 首个）
        }
    }
    m_renaming = false;
    return applied;
}

void RenameController::cancel()
{
    // 对位 :300-320 cancel。
    m_renaming = false;
}

namespace {

// 对位 rename.ts :361-414 RenameAction（'editor.action.rename'，"Rename Symbol"）。
class RenameAction final : public EditorAction
{
public:
    RenameAction() : EditorAction({QStringLiteral("editor.action.rename"), QStringLiteral("Rename Symbol")}) {}
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        RenameController *controller = RenameController::get(editor);
        if (!controller)
            return QVariant();
        return controller->run(); // widget 呈现面由 workbench 装配（差异 1）
    }
};

// 对位 :420-453 三 EditorCommand（acceptRenameInput / acceptRenameInputWithPreview /
// cancelRenameInput）。WithPreview 与 preview 语义（config.editor.rename.enablePreview）
// 在 C++ 同步承载下无差异面（同 accept），登记载体差异 1。
class AcceptRenameInputCommand final : public EditorCommand
{
public:
    explicit AcceptRenameInputCommand(bool withPreview)
        : EditorCommand(ICommandOptions{withPreview ? QStringLiteral("acceptRenameInputWithPreview")
                                                    : QStringLiteral("acceptRenameInput"),
                                        std::function<bool()>(), QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                              const QVariantMap &args) override
    {
        RenameController *controller = RenameController::get(editor);
        if (!controller || !controller->isRenaming())
            return QVariant();
        const QString newName = args.value(QStringLiteral("newName")).toString();
        return controller->accept(newName);
    }
};

class CancelRenameInputCommand final : public EditorCommand
{
public:
    CancelRenameInputCommand()
        : EditorCommand(ICommandOptions{QStringLiteral("cancelRenameInput"), std::function<bool()>(), QVariantMap(),
                                        QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                              const QVariantMap &) override
    {
        RenameController *controller = RenameController::get(editor);
        if (controller)
            controller->cancel();
        return QVariant();
    }
};

struct RenameRegistrar
{
    RenameRegistrar()
    {
        static RenameAction action;
        registerEditorAction(&action);
        registerEditorCommand(new AcceptRenameInputCommand(false));
        registerEditorCommand(new AcceptRenameInputCommand(true));
        registerEditorCommand(new CancelRenameInputCommand());
        // 对位 :415 registerEditorContribution(RenameController.ID, ..., Lazy)。
        registerEditorContribution(
            QString::fromUtf8(RenameController::ID),
            [](editor::ICodeEditor *editor) -> IEditorContribution * { return new RenameController(editor); },
            EditorContributionInstantiation::Lazy);
        // 对位 :512-530 registerModelAndPositionCommand 两命令（载体：QVariantMap args，
        // uri 不匹配当前编辑器返回空——跨文档解析面 gap，差异 4）。
        nextpilot::plotscope::commands::commandsRegistry().registerCommand(
            QStringLiteral("_executeDocumentRenameProvider"),
            [](const instantiation::ServicesAccessor &, const QVariantMap &args) -> QVariant {
                auto *editor = EditorCommand::resolveFocusedEditor();
                if (!editor || !editor->hasModel())
                    return QVariant();
                if (!args.value(QStringLiteral("uri")).toString().isEmpty() &&
                    args.value(QStringLiteral("uri")).toString() != editor->modelUri())
                    return QVariant();
                RenameController *controller = RenameController::get(editor);
                if (!controller)
                    return QVariant();
                controller->run();
                return controller->accept(args.value(QStringLiteral("newName")).toString());
            });
        nextpilot::plotscope::commands::commandsRegistry().registerCommand(
            QStringLiteral("_executePrepareRename"),
            [](const instantiation::ServicesAccessor &, const QVariantMap &args) -> QVariant {
                auto *editor = EditorCommand::resolveFocusedEditor();
                if (!editor || !editor->hasModel())
                    return QVariant();
                if (!args.value(QStringLiteral("uri")).toString().isEmpty() &&
                    args.value(QStringLiteral("uri")).toString() != editor->modelUri())
                    return QVariant();
                RenameController *controller = RenameController::get(editor);
                if (!controller)
                    return QVariant();
                return controller->run();
            });
    }
};

const RenameRegistrar s_renameRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor

#include "editor/contrib/quickAccess/browser/gotoLineQuickAccess.h"

#include "editor/browser/editorBrowser.h"

#include <QRegularExpression>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

#include "editor/common/core/cursorColumns.h"
#include "editor/common/model.h"
#include "platform/quickinput/common/quickInput.h"

namespace nextpilot::plotscope::editor {

using base::DisposableStore;
using base::IDisposable;
using base::toDisposable;
using quickinput::IQuickAccessProviderRunOptions;
using quickinput::IQuickInputButton;
using quickinput::IQuickPick;
using quickinput::IQuickPickDidAcceptEvent;
using quickinput::IQuickPickItem;
using quickinput::QuickInputButtonLocation;

AbstractGotoLineQuickAccessProvider::AbstractGotoLineQuickAccessProvider()
    : AbstractEditorNavigationQuickAccessProvider({/* canAcceptInBackground */ true}) // 对位 :31
{
}

core::Range AbstractGotoLineQuickAccessProvider::toRange(int lineNumber, int column)
{
    return core::Range(lineNumber, column, lineNumber, column);
}

std::unique_ptr<IDisposable>
AbstractGotoLineQuickAccessProvider::provideWithoutTextEditor(IQuickPick *picker, const foundation::CancellationToken &)
{
    // 对位 :55-60：没有文本编辑器时只给一条提示，不给可跳转项。
    const QString label = QStringLiteral("Open a text editor first to go to a line or an offset.");
    IQuickPickItem item;
    item.label = label;
    item.ariaLabel = label;
    picker->setAriaLabel(label);
    picker->setItems(quickinput::toQuickPickInputs({item}));
    return toDisposable([]() {});
}

std::unique_ptr<IDisposable>
AbstractGotoLineQuickAccessProvider::provideWithTextEditor(const IQuickAccessTextEditorContext &context,
                                                           IQuickPick *picker, const foundation::CancellationToken &,
                                                           const IQuickAccessProviderRunOptions &)
{
    auto *disposables = new DisposableStore();

    picker->setAriaLabel(QStringLiteral("Go to line. Type a line number or an offset, then press Enter to go there."));

    // 对位 :74-83：接受项自带位置，跳转后按需关闭面板。
    disposables->add(picker
                         ->onDidAccept()([this, context, picker](const IQuickPickDidAcceptEvent &event) {
                             auto items = picker->activeItems();
                             if (items.empty())
                                 items = picker->selectedItems();
                             if (items.empty())
                                 return;
                             const IQuickPickItem &item = items.front();
                             if (!item.lineNumber)
                                 return;
                             gotoLocation(context, toRange(*item.lineNumber, item.column.value_or(1)),
                                          event.inBackground);
                             if (!event.inBackground)
                                 picker->hide();
                         })
                         .release());

    // 对位 :85-112：偏移模式下露出 0 基切换按钮，输入变化即重算候选。
    auto updatePickerAndEditor = std::make_shared<std::function<void()>>();
    IQuickInputButton offsetButton;
    offsetButton.iconClass = QStringLiteral("index-zero");
    offsetButton.tooltip = QStringLiteral("Toggle Zero-Based Offset");
    offsetButton.location = QuickInputButtonLocation::Input;
    offsetButton.hasToggle = true;
    offsetButton.toggleChecked = useZeroBasedOffset();

    *updatePickerAndEditor = [this, context, picker, offsetButton, updatePickerAndEditor]() {
        const QString inputText = picker->value().trimmed().mid(
            static_cast<int>(QString(AbstractGotoLineQuickAccessProvider::GO_TO_LINE_PREFIX).size()));
        const ParsedPosition parsed = parsePosition(context.editor, inputText);

        picker->setButtons(parsed.inOffsetMode ? std::vector<IQuickInputButton>{offsetButton}
                                               : std::vector<IQuickInputButton>{});

        IQuickPickItem item;
        item.lineNumber = parsed.lineNumber ? std::optional<int>(parsed.lineNumber) : std::nullopt;
        item.column = parsed.column ? std::optional<int>(parsed.column) : std::nullopt;
        item.label = parsed.label;
        item.ariaLabel = parsed.label;
        picker->setItems(quickinput::toQuickPickInputs({item}));

        if (!parsed.lineNumber || !context.editor)
            return;
        context.editor->revealRangeInCenter(toRange(parsed.lineNumber, parsed.column), ScrollType::Smooth);
    };

    disposables->add(
        picker
            ->onDidTriggerButton()([this, offsetButton, updatePickerAndEditor](const IQuickInputButton &button) {
                if (button.iconClass != offsetButton.iconClass)
                    return;
                setUseZeroBasedOffset(!useZeroBasedOffset());
                (*updatePickerAndEditor)();
            })
            .release());

    (*updatePickerAndEditor)();

    disposables->add(
        picker->onDidChangeValue()([updatePickerAndEditor](const QString &) { (*updatePickerAndEditor)(); }).release());

    return std::unique_ptr<IDisposable>(disposables);
}

AbstractGotoLineQuickAccessProvider::ParsedPosition
AbstractGotoLineQuickAccessProvider::parsePosition(editor::ICodeEditor *editor, const QString &value) const
{
    ParsedPosition out;

    ITextModel *model = getModel(editor);
    if (!model)
    {
        out.label = QStringLiteral("Open a text editor first to go to a line or an offset.");
        return out;
    }

    const int tabSize = editor->tabSize();

    // 对位 :163-165 与 :205-241：':' 开头为偏移记法（0 基可选），负偏移从文末倒推。
    if (value.startsWith(QLatin1Char(':')))
    {
        out.inOffsetMode = true;
        bool ok = false;
        int offset = value.mid(1).trimmed().toInt(&ok);
        const int maxOffset = model->getValueInRange(model->getFullModelRange()).size();
        if (!ok)
        {
            out.label = QStringLiteral("Type an offset to go to (from 0 to %1).").arg(maxOffset);
            return out;
        }
        const bool reverse = offset < 0;
        if (!useZeroBasedOffset())
            offset -= (offset < 0 ? -1 : 1);
        if (reverse)
            offset += maxOffset;
        const core::Position position = model->getPositionAt(offset);
        const int visibleColumn = core::CursorColumns::visibleColumnFromColumn(
                                      model->getLineContent(position.lineNumber), position.column, tabSize) +
                                  1;
        out.lineNumber = position.lineNumber;
        out.column = position.column;
        out.label =
            QStringLiteral("Press 'Enter' to go to line %1 at column %2.").arg(position.lineNumber).arg(visibleColumn);
        return out;
    }

    // 对位 :168-203：'line,col' / 'line:col' / 'line#col'；单给行号时只给提示不跳转。
    const QStringList parts = value.split(QRegularExpression(QStringLiteral("[,:#]")));
    const int maxLine = model->getLineCount();

    bool okLine = false;
    int lineNumber = parts.isEmpty() ? 0 : parts.first().trimmed().toInt(&okLine);
    if (parts.isEmpty() || parts.first().trimmed().isEmpty() || !okLine)
    {
        out.label = QStringLiteral("Type a line number to go to (from 1 to %1).").arg(maxLine);
        return out;
    }
    lineNumber = lineNumber >= 0 ? lineNumber : (maxLine + 1) + lineNumber;
    lineNumber = std::min(std::max(1, lineNumber), maxLine);

    const QString lineContent = model->getLineContent(lineNumber);
    const int maxColumn =
        core::CursorColumns::visibleColumnFromColumn(lineContent, model->getLineMaxColumn(lineNumber), tabSize) + 1;

    bool okColumn = false;
    int column = parts.size() > 1 ? parts.at(1).trimmed().toInt(&okColumn) : 0;
    if (parts.size() < 2 || !okColumn)
    {
        out.lineNumber = lineNumber;
        out.column = 1;
        out.label = parts.size() < 2 ? QStringLiteral("Type a column to go to (from 1 to %1).").arg(maxColumn)
                                     : QStringLiteral("Type a column to go to (from 1 to %1).").arg(maxColumn);
        return out;
    }
    column = column >= 0 ? column : maxColumn + column;
    column = std::min(std::max(1, column), maxColumn);
    out.lineNumber = lineNumber;
    out.column = core::CursorColumns::columnFromVisibleColumn(lineContent, column - 1, tabSize);
    out.label = QStringLiteral("Press 'Enter' to go to line %1 at column %2.").arg(lineNumber).arg(column);
    return out;
}

} // namespace nextpilot::plotscope::editor

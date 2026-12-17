#include "platform/keybinding/common/resolvedKeybindingItem.h"

#include "base/common/charCode.h"

namespace nextpilot::plotscope::keybinding {

namespace {

// 单修饰键分发串：对位 keybindings.ts 的 `SingleModifierChord = 'ctrl' | 'shift' | 'alt' | 'meta'`。
QString singleModifierChordToString(base::SingleModifierChord chord)
{
    switch (chord)
    {
        case base::SingleModifierChord::ctrl: return QStringLiteral("ctrl");
        case base::SingleModifierChord::shift: return QStringLiteral("shift");
        case base::SingleModifierChord::alt: return QStringLiteral("alt");
        case base::SingleModifierChord::meta: return QStringLiteral("meta");
    }
    return QString();
}

} // namespace

// 对位 resolvedKeybindingItem.ts:29 构造：先取分发串；为空再回落到单修饰键分发串；
// 命令名以 '-' 起头表示冒泡（bubble），存命令时去掉该前缀。
ResolvedKeybindingItem::ResolvedKeybindingItem(std::shared_ptr<const base::ResolvedKeybinding> resolvedKeybinding,
                                               const std::optional<QString> &command, const QVariant &commandArgs,
                                               const contextkey::ContextKeyExpression &when, bool isDefault,
                                               const std::optional<QString> &extensionId, bool isBuiltinExtension,
                                               bool systemWide)
    : resolvedKeybinding(std::move(resolvedKeybinding)), chords(), bubble(false), command(command),
      commandArgs(commandArgs), when(when), isDefault(isDefault), extensionId(extensionId),
      isBuiltinExtension(isBuiltinExtension), systemWide(systemWide)
{
    if (this->resolvedKeybinding)
    {
        this->chords = toEmptyArrayIfContainsNull(this->resolvedKeybinding->getDispatchChords());
        if (this->chords.isEmpty())
        {
            // 处理可能存在的单修饰键 chord 键位（如 "shift shift"）
            QStringList singleModifierChords;
            for (const std::optional<base::SingleModifierChord> &chord :
                 this->resolvedKeybinding->getSingleModifierDispatchChords())
            {
                if (!chord)
                {
                    singleModifierChords = QStringList();
                    break;
                }
                singleModifierChords.push_back(singleModifierChordToString(*chord));
            }
            this->chords = singleModifierChords;
        }
    }

    this->bubble =
        command && !command->isEmpty() && command->at(0).unicode() == static_cast<uint>(foundation::CharCode::Caret);
    if (this->bubble)
    {
        this->command = command->mid(1);
    }
}

// 对位 resolvedKeybindingItem.ts:47 toEmptyArrayIfContainsNull。
QStringList toEmptyArrayIfContainsNull(const std::vector<std::optional<QString>> &arr)
{
    QStringList result;
    for (const std::optional<QString> &element : arr)
    {
        if (!element)
        {
            return QStringList();
        }
        result.push_back(*element);
    }
    return result;
}

} // namespace nextpilot::plotscope::keybinding

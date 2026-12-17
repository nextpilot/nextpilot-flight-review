#pragma once

// 对位 VSCode `src/vs/platform/keybinding/common/baseResolvedKeybinding.ts`（VSCode 1.148.0）。
//
// 语言映射：
//   - `abstract class BaseResolvedKeybinding<T extends Chord> extends ResolvedKeybinding` →
//     模板类继承 `base::ResolvedKeybinding`，纯虚钩子与基类同名，`protected abstract` 落成纯虚。
//   - `string | null` → `std::optional<QString>`；`chords.length === 0` 抛 `illegalArgument`。
//   - `Array.prototype.map` → 逐元素构造新容器，顺序不变。

#include "base/common/errors.h"
#include "base/common/keybindingLabels.h"
#include "base/common/keybindings.h"
#include "base/common/platform.h"

#include <QString>

#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::keybinding {

// 对位 baseResolvedKeybinding.ts:11 BaseResolvedKeybinding。
template <typename T> class BaseResolvedKeybinding : public base::ResolvedKeybinding
{
public:
    BaseResolvedKeybinding(base::OperatingSystem os, const std::vector<T> &chords) : _os(os), _chords(chords)
    {
        if (_chords.empty())
        {
            throw foundation::illegalArgument(QStringLiteral("chords"));
        }
    }

    std::optional<QString> getLabel() const override
    {
        return base::UILabelProvider.toLabel<T>(_os, _chords,
                                                [this](const T &keybinding) { return this->_getLabel(keybinding); });
    }

    std::optional<QString> getAriaLabel() const override
    {
        return base::AriaLabelProvider.toLabel<T>(
            _os, _chords, [this](const T &keybinding) { return this->_getAriaLabel(keybinding); });
    }

    std::optional<QString> getElectronAccelerator() const override
    {
        if (_chords.size() > 1)
        {
            // [Electron Accelerators] Electron 不支持 chord
            return std::nullopt;
        }
        if (_chords.at(0).isDuplicateModifierCase())
        {
            // [Electron Accelerators] Electron 不支持只有修饰键的键位（如 "shift shift"）
            return std::nullopt;
        }
        return base::ElectronAcceleratorLabelProvider.toLabel<T>(
            _os, _chords, [this](const T &keybinding) { return this->_getElectronAccelerator(keybinding); });
    }

    std::optional<QString> getUserSettingsLabel() const override
    {
        return base::UserSettingsLabelProvider.toLabel<T>(
            _os, _chords, [this](const T &keybinding) { return this->_getUserSettingsLabel(keybinding); });
    }

    bool isWYSIWYG() const override
    {
        for (const T &keybinding : _chords)
        {
            if (!_isWYSIWYG(keybinding))
            {
                return false;
            }
        }
        return true;
    }

    bool hasMultipleChords() const override { return _chords.size() > 1; }

    std::vector<base::ResolvedChord> getChords() const override
    {
        std::vector<base::ResolvedChord> result;
        result.reserve(_chords.size());
        for (const T &keybinding : _chords)
        {
            result.push_back(_getChord(keybinding));
        }
        return result;
    }

    std::vector<std::optional<QString>> getDispatchChords() const override
    {
        std::vector<std::optional<QString>> result;
        result.reserve(_chords.size());
        for (const T &keybinding : _chords)
        {
            result.push_back(_getChordDispatch(keybinding));
        }
        return result;
    }

    std::vector<std::optional<base::SingleModifierChord>> getSingleModifierDispatchChords() const override
    {
        std::vector<std::optional<base::SingleModifierChord>> result;
        result.reserve(_chords.size());
        for (const T &keybinding : _chords)
        {
            result.push_back(_getSingleModifierChordDispatch(keybinding));
        }
        return result;
    }

protected:
    virtual std::optional<QString> _getLabel(const T &keybinding) const = 0;
    virtual std::optional<QString> _getAriaLabel(const T &keybinding) const = 0;
    virtual std::optional<QString> _getElectronAccelerator(const T &keybinding) const = 0;
    virtual std::optional<QString> _getUserSettingsLabel(const T &keybinding) const = 0;
    virtual bool _isWYSIWYG(const T &keybinding) const = 0;
    virtual std::optional<QString> _getChordDispatch(const T &keybinding) const = 0;
    virtual std::optional<base::SingleModifierChord> _getSingleModifierChordDispatch(const T &keybinding) const = 0;

    base::OperatingSystem _os;
    std::vector<T> _chords;

private:
    base::ResolvedChord _getChord(const T &keybinding) const
    {
        return base::ResolvedChord(keybinding.ctrlKey(), keybinding.shiftKey(), keybinding.altKey(),
                                   keybinding.metaKey(), _getLabel(keybinding), _getAriaLabel(keybinding));
    }
};

} // namespace nextpilot::plotscope::keybinding

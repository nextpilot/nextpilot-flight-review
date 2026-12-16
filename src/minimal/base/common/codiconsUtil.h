#pragma once

// 对位 VSCode `src/vs/base/common/codiconsUtil.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `register`（codiconsUtil.ts:13）与 `getCodiconFontCharacters`（:26），
// 以及模块私有的 `_codiconFontCharacters` 表（:11）。
//
// 语言映射：
//   - `Object.create(null)` 建无原型字典 → `std::map<QString, int>`（无原型语义，键类型化）。
//   - `fontCharacter: number | string`（字符串表示引用已注册的另一个 codicon）→ `QVariant` 双分支承载，
//     字符串判定走 types.h 的同款类型守卫 `isString`。
//   - 【强制改名】基准函数名 `register` 是 C++ 关键字，无法作为标识符，落成 `registerIcon`
//     （语义仍是“登记图标字体字符并返回 ThemeIcon”），调用点与其它成员保持基准名。

#include "base/common/themables.h"
#include "base/common/types.h"

#include <QString>
#include <QVariant>

#include <map>
#include <optional>
#include <stdexcept>

namespace nextpilot::plotscope::base {

// 对位 codiconsUtil.ts:11 _codiconFontCharacters。
inline std::map<QString, int> &_codiconFontCharacters()
{
    static std::map<QString, int> characters;
    return characters;
}

// 对位 codiconsUtil.ts:13 register(id, fontCharacter)：登记图标字体字符并返回 ThemeIcon。
inline ThemeIcon registerIcon(const QString &id, const QVariant &fontCharacter)
{
    QVariant character = fontCharacter;
    if (isString(character))
    {
        const QString key = character.toString();
        const auto found = _codiconFontCharacters().find(key);
        if (found == _codiconFontCharacters().end())
        {
            throw std::runtime_error(QStringLiteral("%1 references an unknown codicon: %2").arg(id, key).toStdString());
        }
        character = found->second;
    }
    _codiconFontCharacters()[id] = character.toInt();
    return ThemeIcon{id, std::nullopt};
}

// 对位 codiconsUtil.ts:26 getCodiconFontCharacters()：仅供 iconRegistry 使用。
inline const std::map<QString, int> &getCodiconFontCharacters() { return _codiconFontCharacters(); }

} // namespace nextpilot::plotscope::base

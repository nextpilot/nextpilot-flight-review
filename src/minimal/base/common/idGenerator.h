#pragma once

// 对位 VSCode `src/vs/base/common/idGenerator.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`IdGenerator`（idGenerator.ts:6-19）与 `defaultGenerator`（idGenerator.ts:21）。

#include <QString>

#include <utility>

namespace nextpilot::plotscope::base {

// idGenerator.ts:6 `export class IdGenerator`
class IdGenerator
{
private:
    QString _prefix;
    int _lastId;

public:
    explicit IdGenerator(QString prefix) : _prefix(std::move(prefix)), _lastId(0) {}

    // idGenerator.ts:16 `public nextId(): string`
    QString nextId() { return _prefix + QString::number(++_lastId); }
};

// idGenerator.ts:21 `export const defaultGenerator = new IdGenerator('id#')`
inline IdGenerator defaultGenerator{QStringLiteral("id#")};

} // namespace nextpilot::plotscope::base

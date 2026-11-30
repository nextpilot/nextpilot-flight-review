#pragma once

#include "ExtensionRegistry.h"

#include <QString>

#include <memory>

namespace nextpilot::plotscope::ext {

// Vector BLF 扩展包：车载域的 Vector 二进制日志。
class BlfPack
{
public:
    static QString packId();
    static std::unique_ptr<nextpilot::plotscope::workbench::Pack> build();
};

} // namespace nextpilot::plotscope::ext

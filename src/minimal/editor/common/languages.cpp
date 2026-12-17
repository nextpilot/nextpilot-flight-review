#include "editor/common/languages.h"

namespace nextpilot::plotscope::editor {

namespace {

// 对位基准 SymbolKinds.toLocalizedString 的中文文案（面板 category 列显示）。
const char *kSymbolKindLabels[] = {
    "文件", "模块", "命名空间", "包",       "类",   "方法",   "属性",   "字段",     "构造",
    "枚举", "接口", "函数",     "变量",     "常量", "字符串", "数字",   "布尔",     "数组",
    "对象", "键",   "空",       "枚举成员", "结构", "事件",   "运算符", "类型参数",
};

} // namespace

QString symbolKindLabel(SymbolKind kind)
{
    const int index = static_cast<int>(kind);
    constexpr int kCount = static_cast<int>(sizeof(kSymbolKindLabels) / sizeof(kSymbolKindLabels[0]));
    if (index < 0 || index >= kCount)
        return QString();
    return QString::fromUtf8(kSymbolKindLabels[index]);
}

} // namespace nextpilot::plotscope::editor

// 编辑命令头（对位基准 editor/common/commands/）纳入编译单元做真实校验。
#include "editor/common/commands/columnSelectionPasteCommand.h"
#include "editor/common/commands/replaceCommand.h"
#include "editor/common/commands/shiftCommand.h"
#include "editor/common/commands/surroundSelectionCommand.h"
#include "editor/common/commands/trimTrailingWhitespaceCommand.h"

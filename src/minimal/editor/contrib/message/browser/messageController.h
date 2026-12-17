// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/message/browser/messageController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::message_browser_messageController {

class MessageController;
class MessageWidget;

// 对位 message/browser/messageController.ts :27 class MessageController
class MessageController
{
public:
    std::any editor;
    std::any visible;
    std::any mouseOverMessage;
    std::any sanitizerConfig;
    std::function<void()> actionHandler;
    std::any id;
    std::any precondition;
    std::any handler;
    std::any kbOpts;
    std::any weight;
    std::any primary;
    std::any position;
    std::any domNode;
    std::any preference;
    std::any positionAffinity;
};

// 对位 message/browser/messageController.ts :145 class MessageWidget
class MessageWidget
{
public:
    std::any editor;
    std::any position;
    std::any domNode;
    std::any preference;
    std::any positionAffinity;
};

} // namespace nextpilot::plotscope::editor::message_browser_messageController

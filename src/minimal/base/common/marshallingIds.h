#pragma once

// 对位 VSCode `src/vs/base/common/marshallingIds.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`MarshalledId`（marshallingIds.ts:6-33）。枚举值与基准一致（`Uri = 1` 起递增）。

namespace nextpilot::plotscope::base {

// marshallingIds.ts:6 `export const enum MarshalledId`
enum class MarshalledId : int
{
    Uri = 1,
    Regexp,
    ScmResource,
    ScmResourceGroup,
    ScmProvider,
    CommentController,
    CommentThread,
    CommentThreadInstance,
    CommentThreadReply,
    CommentNode,
    CommentThreadNode,
    TimelineActionContext,
    NotebookCellActionContext,
    NotebookActionContext,
    TerminalContext,
    TestItemContext,
    Date,
    TestMessageMenuArgs,
    ChatViewContext,
    LanguageModelToolResult,
    LanguageModelTextPart,
    LanguageModelThinkingPart,
    LanguageModelPromptTsxPart,
    LanguageModelDataPart,
    AgentSessionContext,
    ChatResponsePullRequestPart,
};

} // namespace nextpilot::plotscope::base

#pragma once

#include <QString>

namespace nextpilot::plotscope::workbench::files {

class AbstractTextEditor;

// 查找与替换的执行面。对位 VSCode `FindController`（`vs/editor/contrib/find/browser/findController.ts`）。
// VSCode 的匹配集合由 FindModel 维护、FindWidget 只做输入；本仓无 model 层，
// 查询条件按参数传入，widget 不持有匹配状态。
class FindController
{
public:
    explicit FindController(AbstractTextEditor *editor);

    // 光标所在处向前/向后找下一个匹配，到底后从另一端续查（VSCode 的循环查找）。
    bool find(const QString &query, bool previous, bool caseSensitive, bool wholeWord);
    // 替换当前匹配；当前选中与查询不一致时先定位到下一个匹配。
    bool replace(const QString &query, const QString &replacement, bool caseSensitive, bool wholeWord);
    int replaceAll(const QString &query, const QString &replacement, bool caseSensitive, bool wholeWord);
    // 无 VSCode 对位：VSCode 在 FindModel 内累计命中数，本仓直接扫文档计数。
    int matchesCount(const QString &query, bool caseSensitive, bool wholeWord) const;

private:
    AbstractTextEditor *m_editor;
};

} // namespace nextpilot::plotscope::workbench::files

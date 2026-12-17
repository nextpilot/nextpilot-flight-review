#pragma once

// 对位 VSCode `src/vs/platform/policy/common/filePolicyService.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `keysDiff`（:20）与 `FilePolicyService`（:31）。
//
// 语言映射：
//   - `ThrottledDelayer(500).trigger(() => refresh())` → 文件变化即同步重读：本仓没有
//     base/common/async.h，按 fileLog.h 同一取舍，节流只减少读次数、不改变最终取值。
//   - `async/await` → 同步返回：调用点都在装配期，`_updatePolicyDefinitions` 读一次即得结果。
//   - `JSON.parse` → base::parse（base/common/jsonc.h）；解析失败与"不是对象"走基准同一条错误分支。
//   - `PolicyValue = string | number | boolean`：JSON 里的对象、数组、null 落不进变体，
//     按未设置处理（基准 TS 无运行时检查，这里是 C++ 类型边界）。
//   - 基准注入 `@ILogService`；本仓 log 模块只提供具体 LogService，未提供 ILogService 接口，
//     故按具体类型注入并允许为空，读文件失败的上报能力与基准一致。

#include "base/common/uri.h"
#include "platform/files/common/files.h"
#include "platform/log/common/logService.h"
#include "platform/policy/common/policy.h"

#include <QString>

#include <map>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::policy {

// 对位 filePolicyService.ts:20 keysDiff：两张表取值不同的键；两侧都没有的键不算差异。
std::vector<base::PolicyName> keysDiff(const std::map<base::PolicyName, PolicyValue> &a,
                                       const std::map<base::PolicyName, PolicyValue> &b);

// 对位 filePolicyService.ts:31 FilePolicyService：策略值来自一个 JSON 文件，
// 只取已在 policyDefinitions 里声明过的键，文件变化即重读并只广播差异键。
class FilePolicyService final : public AbstractPolicyService
{
public:
    FilePolicyService(foundation::URI file, files::IFileService &fileService, log::LogService *logService);

    // 对位基准 refresh()：读盘、比差异、整表替换、有差异才发事件。
    void refresh();

protected:
    // 基准忽略入参（定义表已由基类存下），只是重新读一次文件。
    void _updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &policyDefinitions) override;

private:
    // 基准 read()：文件缺失静默返回空表，其余读取/解析失败记错误后同样返回空表。
    base::IStringDictionary<PolicyValue> read() const;

    foundation::URI m_file;
    files::IFileService &m_fileService;
    log::LogService *m_logService = nullptr;
};

} // namespace nextpilot::plotscope::policy

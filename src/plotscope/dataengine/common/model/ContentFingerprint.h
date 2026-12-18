#pragma once

#include <QString>

namespace nextpilot::plotscope::dataengine {

// 文件内容指纹（内容寻址身份）：与文件名、路径、mtime 全部无关，只看字节内容。
//
// 为什么不用全量 SHA256：飞控日志动辄几十 MB~GB，加载时全量读一遍太慢。
// 采样策略（读取量恒定 ≤ 32KB，与文件大小无关）：
//   - 文件 ≤ 32KB：全量读（小文件本来就读得起，且对内容变化最敏感）
//   - 大文件：头 8KB + 尾 8KB + 中间 4 个 4KB 窗（均匀分布在 1/5..4/5 处）
// 再把 8 字节小端 size 混入摘要，区分"采样窗外相同但长度不同"的文件。
//
// 语义边界（诚实登记）：这是"是不是同一份数据"的身份判定，不是内容一致性校验。
// 若内容只在未采样的中段被改动且 size 不变，指纹不会变——这种严格校验只能全量读，
// 与本工具"加载期零额外大 IO"的目标冲突，故按按需裁剪处理。
//
// 返回 64 位小写 hex（SHA256）；失败返回空串（err 可选填原因）。
QString contentFingerprint(const QString &filePath, QString *err = nullptr);

} // namespace nextpilot::plotscope::dataengine

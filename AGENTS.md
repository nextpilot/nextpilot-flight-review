# PlotScope 工程与协作边界

本文件是仓库级硬约束，不是建议。新增代码、扩展、文档和评审都先按这里判断归属；与历史文档冲突时，以本文件与 `docs/develop/layers.md` 为准。

## 强制工作纪律（最高优先级）

- **未经用户明确同意，禁止写代码**——源码、构建脚本、迁移、脚本一律在内。动手前先给方案（改哪些文件、影响面、验证方式），等用户明确表态（"同意/执行/做吧/拍板"）后才可施工。
- **先复述后动手**——收到修改类指令后，先用执行者自己的话复述对指令的理解（改什么、怎么改、含糊点），等用户对复述明确同意后才可动手；理解有误则纠正后再次确认。见 `.claude/skills/ai-develop-workflow/references/change-confirmation.md`。
- **方案没有讨论清楚前，禁止写代码**——存在歧义、未裁定的分叉、半成品讨论时，继续讨论或补齐事实，不得以"先做起来看看"为名动手。
- "明确同意"的判据：用户的肯定表态才算；沉默、未回复、话题转移、仅提问都不算同意。
- 例外仅限：用户明确指令的文档更新、只读操作（读代码、盘现状、跑测试验证既有行为）。

## Skill 管理约定

- 本仓库的 agent skill 一律存放于 `.claude/skills/`，随 git 走，执行 agent 拉取仓库即生效；新 skill 默认写到这里，不写外部私有目录。

## 1. 工程归属

仓库为**单一工程**：`src/` 即 PlotScope 本体；更早的历史在 legacy-v1/v2/v3 存档分支（冻结）。

- 人类文档入口：`src/readme.md`
- 目录归属与依赖：`docs/develop/layers.md`（唯一权威）
- 机制设计与决策记录：`docs/develop/architecture-design.md`
- 构建：仓库顶层 `CMakeLists.txt`（project PlotScope）
- 测试：根 `tests/`（`ctest`，fixture 在 `tests/fixture/`）
- Rust 内核：`src/contrib/data/common/dataset/kernel`（cargo 编 `ps-abi`，构建入口在顶层 CMake）
- 第三方锁版本库：`src/3rdparty`（lua / saribbon / ads / nanoarrow / mavlink）
- 受管环境根：`~/.ps-deps`（仓库外；工具链 / bin / caches，由 `python3 tools/setup/setup.py install` 生成）

当前构建只支持 `PS_WORKBENCH_ONLY=ON`：`src/minimal` 是工作台壳，`src/contrib` 是 Workbench Contribution，`src/toolbox` 是官方内置 Extension 的 legacy 源码，`src/plugin` 尚未建立。

## 2. 目录级 AGENTS

目录级 `AGENTS.md` 只保留四份，分别约束对应目录的执行方式：

- `AGENTS.md`：仓库级纪律（本文件）
- `src/minimal/AGENTS.md`：工作台壳契约
- `src/contrib/AGENTS.md`：Workbench Contribution 契约
- `src/toolbox/AGENTS.md`：官方内置 Extension 契约与 legacy 现状

不再保留其他目录级副本，也不在 `src/` 根或 `src/minimal/base/` 放同名文件。新增目录级 `AGENTS.md` 前先改本节，不复制粘贴。

## 3. 文档边界

- `src/readme.md`：给人看的入口，目录、扩展类别、构建入口与阅读顺序。
- `docs/develop/layers.md`：目录定位、放什么/禁放什么、依赖矩阵；与任何文档冲突时以它为准。
- `docs/develop/architecture-design.md`：机制设计与决策记录；不承担逐目录归属判定。
- `docs/roadmap/`：长期规划与里程碑设计文档；**任务 plan 不写仓库文件**，一律建 gitee issue 跟踪。
- `docs/manual/`：用户手册；`docs/develop/`：开发指南；给人看的文档去 AI 腔、只写事实。
- 任何架构边界变化先改文档，再改代码；不能只改文档不改边界，也不能只改代码不改文档。

## 4. VSCode 参考基线

- 架构、机制与命名以 `microsoft/vscode` tag `1.148.0` 为准（commit `661626d0e72f97806550790a98fb87116c9db825`，2026-11-25），不以 `main` 为参照。
- 代码概念与术语沿用 VSCode 原名，不自造同义词。
- ADS 与 SARibbon 是既有控件与停靠实现，保持现状：ADS 承载 docking，SARibbon 承载顶部 ribbon；不按 VSCode 的 grid/titlebar 替换。

## 5. 分支约定（GitHub Flow）

- `main`：唯一长期分支，始终可发布；所有改动经短命特性分支 + PR 合入，规则见 `.claude/skills/ai-develop-workflow/`。
- `legacy-v1` / `legacy-v2` / `legacy-v3`：**历史存档，冻结，禁止开发**；考古切这三个分支查，不合并、不 rebase、不推送。

## 6. 提交前检查

推之前必须过门禁，权威口径见 [`docs/develop/push-gate.md`](docs/develop/push-gate.md)。一条命令：

```bash
python3 tools/ci/preflightcheck.py --stage push   # 推前：格式 / 脚本 / workflow / mypy / 重排告警
python3 tools/ci/preflightcheck.py --stage ci    # 全量：加 构建 + ctest + tidy + arch-guard
```

Windows PowerShell 下把 `python3` 换成 `py`（或 `python`）。

- **阶段即模式**：`--stage develop` 本地手动，`commit` 对应 pre-commit，`push` 对应 pre-push，`ci` 对应 CI；不再有独立档位。
- **基准跟着阶段走**：pre-push 用当前分支 upstream，ci 用目标分支；本地手动跑默认 `scope=worktree`，可用 `--scope <rev>` 指定。推之前仍然先 `git fetch origin && git rebase origin/main`，不允许在旧 base 上推送。
- **启用 hook**：`python3 tools/setup/setup.py install` 在仓库存在 `.githooks` 时自动注册；`python3 tools/setup/setup.py mount` 只注册 hook，状态用 `check` 看。没有 `.githooks`（独立环境安装）时自动跳过。`cmake` configure 会自动注册 hook，并跑一次 `python3 tools/setup/setup.py prepare`（缺件默认自动补装，`--no-install` 才只体检）；补装后复查仍不过才终止配置；CI 环境自动跳过。`pre-commit` 只修格式，`pre-push` 阻断未过门禁的推送。
- 改动符合 `docs/develop/layers.md` 的目录、依赖与层级边界；新增 include 不跨越依赖矩阵；UI 遵守主题硬约束。
- 新模块/扩展有对应测试；改 UI 做 GUI 冒烟。
- **三条硬禁令**：不整文件重排；不放宽门禁换绿（不改断言、删测试、加 `#ifdef` 绕守卫、调 `.clang-tidy` 白名单）；不用 `--no-verify`、不 force-push `main`。
- **CI 绿 ≠ 可合**：主线合并前还要本地 `--stage ci`（含合并后状态）+ PR 最后一轮 CI 绿 + 四步门禁 + owner 点头。
- 文档归位正确：成熟指南在 `docs/develop/`，长期规划在 `docs/roadmap/`；任务跟踪在 gitee issue。

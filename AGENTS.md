# PlotScope 工程与协作边界

本文件是仓库级硬约束，不是建议。新增代码、扩展、文档和评审都先按这里判断归属；与历史文档冲突时，以本文件与 `docs/design/architecture.md` 为准。

## 强制工作纪律（最高优先级）

- **动手前先读 .Claude/Skills**——本仓所有协作流程都在 `.claude/skills/` 里，随 git 走。任何开发、评审、建单、推送、合并在内的操作，**第一步先读** `.claude/skills/ai-develop-workflow/SKILL.md`；涉及 Gitee 的 issue / PR / 评论先读 `.claude/skills/ai-develop-workflow/references/gitee-operations.md`，涉及 GitHub 镜像的 CI / 日志 / 令牌先读 `.claude/skills/ai-develop-workflow/references/github-operations.md`。禁止凭记忆直接打平台 API、禁止跳过 Skill 自造流程。
- **未经用户明确同意，禁止写代码**——源码、构建脚本、迁移、脚本一律在内。动手前先给方案（改哪些文件、影响面、验证方式），等用户明确表态（"同意/执行/做吧/拍板"）后才可施工。"明确同意"的判据：用户的肯定表态才算；沉默、未回复、话题转移、仅提问都不算同意。

- **方案没有讨论清楚前，禁止写代码**——存在歧义、未裁定的分叉、半成品讨论时，继续讨论或补齐事实，不得以"先做起来看看"为名动手。
- **正式写代码前，先复述工作内容**——收到修改类指令后，先用执行者自己的话复述对指令的理解（改什么、怎么改、含糊点），等用户对复述明确同意后才可动手；理解有误则纠正后再次确认。见 `.claude/skills/ai-develop-workflow/references/change-confirmation.md`。
- **编译前，记得加载开发环境**——开发环境通过`tools\setup\setup.py install`安装，为了避免找不到工具链，编译前请加载环境变量，其中 Linux 加载`~/.ps-deps/env.sh`，Windows 加载`~/.ps-deps/env.sh`。
- **严格执行src/minimal/agents.md中铁律**——`src/minimal`是vscode的工作台壳，必须严格按照vscode 契约 1:1 进行搬迁，除了第三方底座、语言差异等客观原因，未经过宿主同意不接受任何偏离。

## 1. 工程归属

仓库为**单一工程**：`src/` 即 PlotScope 本体；更早的历史在 legacy-v1/v2/v3 存档分支（冻结）。

- 人类文档入口：`src/README.md`
- 目录归属、依赖与机制设计：架构设计记录（分层与目录归属一节是唯一权威）
- 构建：仓库顶层 `CMakeLists.txt`（project PlotScope）
- 测试：根 `tests/`（`ctest`，fixture 在 `tests/fixture/`）
- Rust 内核：`src/plotscope/dataengine/common/model/kernel`（cargo 编 `ps-abi`，构建入口在顶层 CMake）
- 第三方锁版本库：`src/3rdparty`（lua / saribbon / ads / nanoarrow / mavlink）
- 受管环境根：`~/.ps-deps`（仓库外；工具链 / bin / caches，由 `python3 tools/setup/setup.py install` 生成）

两种编译模式下 `src/minimal` 都必编；`PS_WORKBENCH_ONLY` 只控制plotscope 树里的业务包（`workbench/contrib` 与 `toolbox`） 是否参与构建，不是用来保护工作台不编译。

- 默认全量编译 `PS_WORKBENCH_ONLY=OFF`：外围 + minimal 一起编——`src/minimal` 工作台壳 + `src/plotscope/workbench/contrib` Workbench Contribution + `src/plotscope/toolbox` 内置解析器/格式声明，以及它们的测试全部编入。
- 工作台模式 `PS_WORKBENCH_ONLY=ON`：只编 `src/minimal` 相关代码与测试（含 hello / scintillaeditor 两个扩展闭环夹具），外围 contrib、数据地基、toolbox 与产品目标 `plotscope`/`plotscope-cli` 跳过，仍产出 `plotscope-minimal`。

`src/plugin` 尚未建立。依赖已删旧架构（Intent/ExtensionRegistry/Pack/App）的 legacy 死代码已删除，活跃实现按 VSCode 贡献模型接回。

## 2. 目录级 AGENTS

目录级 `AGENTS.md` 只保留四份，分别约束对应目录的执行方式：

- `AGENTS.md`：仓库级纪律（本文件）
- `src/minimal/AGENTS.md`：工作台壳契约
- `src/plotscope/workbench/contrib/AGENTS.md`：Workbench Contribution 契约
- `src/plotscope/toolbox/AGENTS.md`：官方内置 Extension 契约与当前构建/注册现状（默认全量编译，解析走 SPI 自注册）

不再保留其他目录级副本，也不在 `src/` 根或 `src/minimal/base/` 放同名文件。新增目录级 `AGENTS.md` 前先改本节，不复制粘贴。

## 3. 文档边界

- `src/README.md`：给人看的入口，目录、扩展类别、构建入口与阅读顺序。
- 架构设计记录：目录归属、依赖矩阵与机制设计；其中的分层与目录归属一节是逐目录唯一权威。
- `docs/manual/`：用户手册；`docs/develop/`：开发指南；给人看的文档去 AI 腔、只写事实。
- **易漂移的数字不抄进文档**：条数、命中率、覆盖率、用例数这类会随提交变动的值交给机器真源（守卫脚本输出 + 台账文件），文档只指路到脚本或台账，不复制数值。
- 任何架构边界变化先改文档，再改代码；不能只改文档不改边界，也不能只改代码不改文档。

### 文档与注释的写法（硬性，违反按漂移处理）

1. **不虚标**：文档、注释、提交信息不得宣称超出程序现状的能力或状态（如"已注册""已接入""生产枢纽"）；宣称必须有可指认的代码与测试支撑。
2. **删除须彻底**：删除类、接口或编辑器时，连同其字符串 id、配置键、注释引用、文档条目一并清除，不留死字符串与死 id。
3. **不留私有代号**：文档与注释不写无法从公开渠道溯源的任务代号、轮次号、审核编号、issue 短别名（`A24`、`M8a`、`[W49]`、`W53-G`、`E0/E1`、`S2/S5` 这类）；可追溯的引用只认基准 `vs/<path>:<line>` 或真实 issue/PR 链接。
4. **不随意写章节号引用**：文档与注释不写 `见 docs/design/xxx.md §3.1`、也不写裸 `§N`——节号会随文档结构变动而失效，读者拿到的是一个指向别处编号的空指针。要说的直接写在这一处；确实要指路就写机器真源的文件路径（`tools/ci/…`、台账 `.toml` / `.txt`），不写节号。
5. **只写当前状态**：文档与注释只回答"现在是什么、为什么这样设计"。开发过程不进仓库——谁在哪个 PR 改了什么、第几批、修了几条、验证输出、"原写 X 现改 Y"、"此前/曾经/历史示例（已删除）"这类叙事，一律留在 issue / PR 里。
6. **能力缺失如实标注**：基准有而本仓未实现的能力，只能如实写"未实现"并指明缺失的服务或依赖，不得包装成"对位裁剪""豁免""用户同意省略"或画空壳假 UI 冒充已实现；"本仓没有某服务"是能力缺失，不是"无法 1:1"的豁免理由。

前三类里可机器判定的部分由 `tools/ci/check-writing-hygiene.py` 在 push 与 ci 阶段校验：章节号、裸 PR 号、括号与行首批次代号、W 系列代号、历史叙事词命中即失败。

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
python3 tools/ci/preflightcheck.py --stage push   # 推前：格式 / 对位 / 脚本 / workflow / 文档链接 / 写法 / 许可 / 重排告警
python3 tools/ci/preflightcheck.py --stage ci    # 全量：加目录可见性 + 构建 + ctest + tidy
```

Windows PowerShell 下把 `python3` 换成 `py`（或 `python`）。

- **阶段即模式**：`--stage develop` 本地手动，`commit` 对应 pre-commit，`push` 对应 pre-push，`ci` 对应 CI；不再有独立档位。
- **基准跟着阶段走**：pre-push 用当前分支 upstream，ci 用目标分支；不写 `--scope` 时按 stage 自动填默认（develop=`worktree`，commit=`staged`，push/ci=`<base>...HEAD`）。`--scope` 是选择面，只有 `staged` / `unstaged` / `untracked` / `tracked` / `worktree` / `all` / 路径或通配 / `<base>...HEAD` 这几写法；以 `-` 开头的值不收。显式给 `--scope` 即覆盖阶段默认，门禁阶段也认收窄，汇总里标「手填」。推之前仍然先 `git fetch origin && git rebase origin/main`，不允许在旧 base 上推送。
- **启用 hook**：`python3 tools/setup/setup.py install` 在仓库存在 `.githooks` 时自动注册；`python3 tools/setup/setup.py repair` 只重新接线（env / 薄壳 / hooks / 入口），状态用 `check` 看。没有 `.githooks`（独立环境安装）时自动跳过。`cmake` configure 会自动注册 hook，并跑一次 `python3 tools/setup/setup.py prepare`（缺件默认自动补装，`--no-install` 才只体检）；补装后复查仍不过才终止配置；CI 环境自动跳过。`pre-commit` 只修格式，`pre-push` 阻断未过门禁的推送。
- 改动符合架构设计记录的目录、依赖与层级边界；新增 include 不跨越依赖矩阵；UI 遵守主题硬约束。
- 新模块/扩展有对应测试；改 UI 做 GUI 冒烟。
- **三条硬禁令**：不整文件重排；不放宽门禁换绿（不改断言、删测试、加 `#ifdef` 绕守卫、调 `.clang-tidy` 白名单）；不用 `--no-verify`、不 force-push `main`。
- **CI 绿 ≠ 可合**：主线合并前还要本地 `--stage ci`（含合并后状态）+ PR 最后一轮 CI 绿 + 四步门禁 + owner 点头。
- 文档归位正确：成熟指南在 `docs/develop/`，任务与里程碑跟踪在 gitee issue。

## 7. 仓库运维

- **Gitee 是主仓**：`https://gitee.com/nextpilot/nextpilot-advance-plotscope.git`（本地 `origin`）。**Issue 与 PR 全在 Gitee**。
- **GitHub 是镜像**：`https://github.com/ComerLater/nextpilot-advance-plotscope`，Gitee 单向推代码过去，**CI 只在 GitHub 侧跑**。
- 推送、令牌、分支排障、查 CI、取 job 日志的做法在 `.claude/skills/ai-develop-workflow/references/`：Gitee 侧看 `gitee-operations.md`，GitHub 侧看 `github-operations.md`。令牌运行时向用户索取，禁止写进仓库任何文件，也不在仓库里记落盘路径。
- **本地工具必须与 CI 版本一致**：版本唯一真源是 `requirements.txt`；系统自带 clang-tidy 版本对不上时结果不可信，复现步骤以 `.github/workflows/tidy.yml` 为准。

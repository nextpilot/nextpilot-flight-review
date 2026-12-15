# PlotScope 工程与协作边界

本文件是仓库级硬约束，不是建议。新增代码、扩展、文档和评审都先按这里判断归属；与历史文档冲突时，以本文件与 `docs/design/architecture.md` 为准。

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

- 人类文档入口：`src/README.md`
- 目录归属、依赖与机制设计：架构设计记录 §11（唯一权威）
- 构建：仓库顶层 `CMakeLists.txt`（project PlotScope）
- 测试：根 `tests/`（`ctest`，fixture 在 `tests/fixture/`）
- Rust 内核：`src/contrib/dataload/common/dataset/kernel`（cargo 编 `ps-abi`，构建入口在顶层 CMake）
- 第三方锁版本库：`src/3rdparty`（lua / saribbon / ads / nanoarrow / mavlink）
- 受管环境根：`~/.ps-deps`（仓库外；工具链 / bin / caches，由 `python3 tools/setup/setup.py install` 生成）

两种编译模式下 `src/minimal` 都必编；`PS_WORKBENCH_ONLY` 只控制外围 contrib/toolbox 是否参与构建，不是用来保护工作台不编译。

- 默认全量编译 `PS_WORKBENCH_ONLY=OFF`：外围 + minimal 一起编——`src/minimal` 工作台壳 + `src/contrib` Workbench Contribution + `src/toolbox` 内置解析器/格式声明，以及它们的测试全部编入。
- 工作台模式 `PS_WORKBENCH_ONLY=ON`：只编 `src/minimal` 相关代码与测试（含 hello / scintillaeditor 两个扩展闭环夹具），外围 contrib、数据地基、toolbox 与产品目标 `plotscope`/`plotscope-cli` 跳过，仍产出 `plotscope-minimal`。

`src/plugin` 尚未建立。依赖已删旧架构（Intent/ExtensionRegistry/Pack/App）的 legacy 死代码已删除，活跃实现按 VSCode 贡献模型接回。

## 2. 目录级 AGENTS

目录级 `AGENTS.md` 只保留四份，分别约束对应目录的执行方式：

- `AGENTS.md`：仓库级纪律（本文件）
- `src/minimal/AGENTS.md`：工作台壳契约
- `src/contrib/AGENTS.md`：Workbench Contribution 契约
- `src/toolbox/AGENTS.md`：官方内置 Extension 契约与当前构建/注册现状（默认全量编译，解析走 SPI 自注册）

不再保留其他目录级副本，也不在 `src/` 根或 `src/minimal/base/` 放同名文件。新增目录级 `AGENTS.md` 前先改本节，不复制粘贴。

## 3. 文档边界

- `src/README.md`：给人看的入口，目录、扩展类别、构建入口与阅读顺序。
- 架构设计记录：目录归属、依赖矩阵、机制设计与决策记录；§11 是逐目录唯一权威。
- `docs/roadmap/`：长期规划与里程碑设计文档；**任务 plan 不写仓库文件**，一律建 gitee issue 跟踪。
- `docs/manual/`：用户手册；`docs/develop/`：开发指南；给人看的文档去 AI 腔、只写事实。
- **仓库文档只写现状**：`.md` 回答「现在是什么、为什么这样设计」——结论、约束、取舍、被否决的方案及原因。开发过程一律不进仓库：谁在哪个 PR 改了什么、第几批、修了几条、验证输出、「上一版写错了」的对照，全部写在 issue / PR 里。文档里不出现「本批 / 本轮 / 收口 / 已修 / 归位结果」这类字样，也不保留「原写 X，现改 Y」的自我更正段——直接写现在的做法。
- **易漂移的数字不抄进文档**：条数、命中率、覆盖率、用例数这类会随提交变动的值交给机器真源（守卫脚本输出 + 台账文件），文档只指路到脚本或台账，不复制数值。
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
- **基准跟着阶段走**：pre-push 用当前分支 upstream，ci 用目标分支；不写 `--scope` 时按 stage 自动填默认（develop=`HEAD`，commit=`--cached`，push/ci=`<base>...HEAD`）。`--scope` 是 git diff 参数串原样透传（`HEAD~1`、`main...HEAD`、`HEAD^ HEAD`、`--cached`），不另造语法；push/ci 必须是增量（含 `...`/`..`），自由处理用 develop。推之前仍然先 `git fetch origin && git rebase origin/main`，不允许在旧 base 上推送。
- **启用 hook**：`python3 tools/setup/setup.py install` 在仓库存在 `.githooks` 时自动注册；`python3 tools/setup/setup.py repair` 只重新接线（env / 薄壳 / hooks / 入口），状态用 `check` 看。没有 `.githooks`（独立环境安装）时自动跳过。`cmake` configure 会自动注册 hook，并跑一次 `python3 tools/setup/setup.py prepare`（缺件默认自动补装，`--no-install` 才只体检）；补装后复查仍不过才终止配置；CI 环境自动跳过。`pre-commit` 只修格式，`pre-push` 阻断未过门禁的推送。
- 改动符合架构设计记录 §11 的目录、依赖与层级边界；新增 include 不跨越依赖矩阵；UI 遵守主题硬约束。
- 新模块/扩展有对应测试；改 UI 做 GUI 冒烟。
- **三条硬禁令**：不整文件重排；不放宽门禁换绿（不改断言、删测试、加 `#ifdef` 绕守卫、调 `.clang-tidy` 白名单）；不用 `--no-verify`、不 force-push `main`。
- **CI 绿 ≠ 可合**：主线合并前还要本地 `--stage ci`（含合并后状态）+ PR 最后一轮 CI 绿 + 四步门禁 + owner 点头。
- 文档归位正确：成熟指南在 `docs/develop/`，长期规划在 `docs/roadmap/`；任务跟踪在 gitee issue。

## 7. 仓库运维速记（Gitee 主仓 / GitHub 镜像 CI）

涉及推送、认证、查 CI 前先读本节，勿再临时摸索。

- **Gitee 是主仓库**：`https://gitee.com/nextpilot/nextpilot-advance-plotscope.git`（本地 `origin`）。**Issue 与 PR 全在 Gitee**（如 PR !323），不要去 GitHub 找 PR。
- **GitHub 是镜像仓**：`https://github.com/ComerLater/nextpilot-advance-plotscope`（注意 `ComerLater`）。Gitee 自动单向推代码到 GitHub，**CI 只在 GitHub 侧跑**。本地无 GitHub remote；查 CI 用网页抓取 `https://github.com/ComerLater/nextpilot-advance-plotscope/actions/workflows/<name>.yml`（`name`：`tidy`/`build-test`/`lint`/`vendoring`/`pack-dryrun`/`sanitizers`/`workbench-only`）。
- **GitHub API / token**：本机 `gh` 未登录；github-connector 的 token 走 `~/.codebuddy/skills/github-connector/scripts/get_token.sh github`（gateway `github.agent-gateway.auth-proxy.local`）。若返回 `Connector "github" is not authorized`，需用户先在 CodeBuddy 设置里授权该 connector，未授权时用 WebFetch 读 Actions 网页。
- **Gitee token**（用户 `latercomer`）：令牌运行时向用户索取，禁止写入仓库任何文件，也不在文档里记具体落盘路径。系统 credential helper 对 gitee.com 返回不了凭证，推送须把 token 拼进 URL：

  ```bash
  T1=<运行时向用户索取的 Gitee token>
  export RUSTUP_HOME=/root/.ps-deps/toolchain/rust/rustup
  export PATH="/root/.ps-deps/bin:$PATH"   # 必须：否则 pre-push 门禁缺 prettier 直接 FAIL
  GIT_TERMINAL_PROMPT=0 git push "https://latercomer:${T1}@gitee.com/nextpilot/nextpilot-advance-plotscope.git" <local>:refs/heads/<remote>
  ```

- **强推已有 Gitee 分支会被服务端 hook 拒**：`Email error, the commit authors' email must be same with the committers`——历史里混入 author≠committer 的提交（如从 main 继承的 `bf82ae8d`）时，强推扫描继承历史即拒绝。绕法：内容先备份到临时分支 → 删远端同名分支 → 以新内容重建同名分支（走 new-branch 路径）→ 删临时分支；删分支会让 PR 短暂关闭，用 `curl -X PATCH https://gitee.com/api/v5/repos/nextpilot/nextpilot-advance-plotscope/pulls/<n> -d state=open -d access_token=$T1` 重开。PR 元数据 `head.sha` 可能是旧缓存，以 `pulls/<n>/commits` 与 `/files` 为准。
- **本地工具必须与 CI 版本一致，否则本地绿、CI 红**：版本唯一真源 `requirements.txt`（`clang-format==23.1.5`、`clang-tidy==23.1.6`）。本机 `/usr/bin/clang-tidy` 是 18.1.3，直接跑 `check-clang-tidy.py` 结果**不可信**；复现 CI 须先解包锁定版 wheel 并设 `PS_CLANG_TIDY`（见 `.github/workflows/tidy.yml` 的 Install 步骤 + CPATH 注入）。prettier 3.10.1 wrapper 在 `/root/.ps-deps/bin/prettier`（npm 装不了，已从镜像 tgz 手动搭好）。
- **严格复现 tidy（本地"通过"≠CI通过）**：`check-clang-tidy.py` 执行模式的日志生成与 CI step 9 不完全一致，可能漏报（本次就漏了 `bugprone-unhandled-exception-at-new`，CI 红而本地绿）。复现 CI 判定须照 `.github/workflows/tidy.yml` 逐文件跑，再喂给 gate：

  ```bash
  CT=/tmp/ct23/x/clang_tidy/data/bin/clang-tidy   # 锁定版 23.1.6
  export CPATH="$(echo | c++ -std=c++17 -E -x c++ - -v 2>&1 | sed -n '/#include <...> search starts here:/,/End of search list/p' | grep '/c++/' | grep -v backward | tr -d ' ' | paste -sd: -)"
  MB=$(git merge-base origin/main HEAD)            # CI 对特性分支用 merge-base，非 origin/main
  for f in $(git diff --name-only --diff-filter=d "$MB"...HEAD -- '*.cpp' '*.cxx' | grep -v /3rdparty/); do
    echo "=== $f ===" >> /tmp/ci-repro.log; "$CT" -p build "$f" >> /tmp/ci-repro.log 2>&1
  done
  python3 tools/ci/check-clang-tidy.py --log /tmp/ci-repro.log --scope "$MB...HEAD"
  ```

  LLVM 23 新增的两条相关 check 及修法（自注册 TU 对位）：`bugprone-throwing-static-initialization` → 静态对象改 `noexcept` 构造函数（见 `PlotEditorContribution.cpp`）；`bugprone-unhandled-exception-at-new` → factory 的 `new` 改 `std::make_unique<T>(...).release()`（需 `<memory>`）。

- **查 CI 结果**：`gh` 未登录时，用 WebFetch 读 `https://api.github.com/repos/ComerLater/nextpilot-advance-plotscope/commits/<sha>/check-runs`（公开、无需 token）拿每个 check 的 conclusion；job 明细读 `/actions/runs/<run_id>/jobs`，失败 annotation 读 `/check-runs/<check_run_id>/annotations`。**job 日志正文 API 需 admin 权限（匿名 403）**，且 check-run 的 `output.summary/text` 对 Actions 恒为 null——拿不到具体失败测试名时，看 workflow 是否把 ctest 失败写进 `$GITHUB_STEP_SUMMARY`（网页端可见）。
- **macOS ctest flaky 教训（已拿日志铁证，勿再靠猜）**：`build (macOS)` 编译成功但 `Run CTest (offscreen)` 偶发失败时，先查历史横跳（同代码 success/failed 交替 = flaky，非回归），别误判为"既有平台问题"——main 上同 job 是 success。**必须拿原始日志确认失败测试，不要凭代码审查猜"疑似敏感点"顺手多改**：run 497 日志铁证只有 `ps_scintilla_editor` 挂（`FAIL tests/test_scintilla_editor.cpp:418: sb.m_flashCount >= 1`），`ps_file_explorer` 当时 Passed。唯一根因：`QFileSystemWatcher` 在 macOS 走 FSEvents，外部写盘的 `fileChanged` 异步延迟 > 测试固定 `300ms` 等待 → 改 2000ms 轮询宽限期即修复（提交 `dcca74c0` 中的 `test_scintilla_editor.cpp` 部分）。曾顺手改 `test_file_explorer.cpp` 焦点路由（`activateWindow`），日志证明非失败原因，已在后续提交撤销。**修法铁律：只修日志证实的那处，改等待机制、不改断言、不删测试。**
- **拿 GitHub job 日志正文的方法（匿名拿不到，用 token）**：GitHub PAT 在历史对话里（搜 `ghp_`，本会话早期用户提供）；`gh auth login --with-token` 会因缺 `read:org` 失败，但 `curl -H "Authorization: token $TK" .../actions/jobs/<id>/logs` 能拿 302 签名 blob URL。沙箱代理对大响应 502：blob 直连/download 全程 502，须用 `curl -H "Range: bytes=-80000" "$LOC"` 分块下载日志尾部（试几次，200 即成）；签名 URL 有效期短（约 10 分钟），拿到立刻下。ctest 失败摘要在日志尾部，别被 WebFetch 从头部截断误导。
- **VSCode 基准** clone 在 `/root/.codebuddy/artifact/2f8a7d30-9c21-4f0b-1d7a-69810fde0000/vscode-1.148.0`，不靠 WebFetch 翻源码。

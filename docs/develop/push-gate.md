# 推送前门禁

推之前把 CI 会拦的项在本地过一遍，用 [`tools/ci/preflightcheck.py`](../../tools/ci/preflightcheck.py) 一条命令。

## 基准

改动行增量判定（`format` / `markdown` / `python` / `python-types` / `tidy`）本地和 CI 都需要同一基线：pre-push 用当前分支 upstream，CI 用目标分支，手动跑可用 `--scope <rev>` 指定。推之前仍然先同步主线：

```bash
git fetch origin
git rebase origin/main
```

CI 与本地同一口径：特性分支和手动触发取 `merge-base(目标分支, HEAD)`；合入 `main` 的推送取 `event.before`（不可达退 `HEAD~1`）。解析集中在 `.github/scripts/resolve-base.sh`，`format` / `markdown` / `python` / `tidy` 共用。本地不 rebase，两边基准不一致，仍然会出现“本地过、推上去红”。

## 命令

```bash
python3 tools/ci/preflightcheck.py --stage commit   # 模拟提交：暂存区格式化 + 重排告警
python3 tools/ci/preflightcheck.py --stage push     # 推前：格式 / 脚本 / workflow / mypy / 重排告警
python3 tools/ci/preflightcheck.py --stage ci       # 全量：加构建 + ctest + tidy + arch-guard
```

Windows PowerShell 下把 `python3` 换成 `py`（或 `python`）。

`--stage` 只接受 `develop` / `commit` / `push` / `ci`：不写 `--scope` 时按 stage 自动填充默认值——`develop`=`HEAD`（工作区）、`commit`=`--cached`（强制写盘）、`push` / `ci`=`<base>...HEAD`（三点增量，base 取 upstream / CI 环境变量）。

`--scope` 的值是 **git diff 参数串，原样透传给 git diff**，不另造语法。常用：

```bash
--scope HEAD                 # 工作区相对 HEAD（develop 默认）
--scope HEAD~1               # 工作区相对 HEAD~1
--scope main...HEAD          # 分支增量（三点，push/ci 用这个换基线）
--scope "HEAD^ HEAD"         # 两个提交之间（带空格要加引号）
--scope=--cached             # 暂存区（commit 默认；以 -- 开头的值要用等号）
```

约束：`push` / `ci` 是门禁，scope 必须含 `...` 或 `..`（分支增量），否则拒绝；自由处理请用 `--stage develop`。`ALLOW_REFORMAT=1` 放行重排告警，仅限 owner 批准的独立 `style:` 提交。

工具缺失打印 `[skip]` 并继续，退出码只由真实失败决定。**`[skip]` 落在你改过的类型上，要自己确认对应 CI job 不会红**。

检查器退出码的口径，统一四条：

| 退出码 | 含义                                                  | 门禁记成 |
| ------ | ----------------------------------------------------- | -------- |
| 0      | 通过                                                  | ok       |
| 1      | 有违规                                                | FAIL     |
| 2      | 检查器声明跳过：本次没它要查的东西，或缺依赖/基准清单 | skip     |
| 3      | 配置写错（契约 TOML、台账、索引内容不合法）           | FAIL     |

「声明跳过」必须由检查器自己打印 `[skip]` 并明说原因。argparse 认不出参数的退出码也是 2，门禁按 `unrecognized arguments` / `the following arguments are required` 这类字样识别出来，直接记 FAIL——检查器与门禁的参数面对不上，等于它从来没跑过，这不是跳过。生成器（如 `gen-vscode-symbols.py`）不参与阶段调度，登记在 `SKIP_CHECKERS` 里。

`ci` 阶段的构建落在 `build/preflight-Release` 与 `build/preflight-Debug` 两个目录：Debug 不清 `NDEBUG`，`assert` 与析构顺序这类崩溃只在它现形。tidy 复用 `build/check` 里的 `compile_commands.json`。互不干扰，也不碰 `build/release/`（preset default 的日常构建目录）。

## 阶段与 CI job

| 阶段    | 何时跑                | 检查项                                                                                                                       | CI job                                                                       |
| ------- | --------------------- | ---------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------- |
| develop | 本地手动              | 快速集，按 `--scope` 选文件                                                                                                  | 无                                                                           |
| commit  | 每次提交              | 暂存区格式化（只修不拦）、整文件重排告警                                                                                     | hook 本地执行                                                                |
| push    | 每次推之前            | 基准对齐、C++/Markdown/Python 改动行格式、markdownlint、bash -n、shellcheck、actionlint、workflow 输出契约、mypy、整文件重排 | `lint:format` `markdown` `python` `shell` `workflows` `python-types`         |
| ci      | 改过 `.cpp/.h`，或 CI | push + Release/Debug 双构建 + 双 ctest + clang-tidy 增量 + `arch-guard --quick` + vendored 漂移校验                          | `build-test:test` `test-clang` `test-sanitizers` `config-matrix` `tidy:tidy` |

> vendored 漂移校验（ads / doctest / lua / saribbon）不在 push 阶段做：四个库全量逐文件 sha256 要 18 s，占 push 门禁总时长约 75%。CI 有独立的 `.github/workflows/vendoring.yml` 按路径触发，口径相同（离线哈希比对）；本地只在 `--stage ci` 时跑。
>
> `tidy` 只断新增行：`tools/ci/check-clang-tidy.py --log` 取 diff 新增行号与 warning 行号的交集，存量约 329 条不阻断。命中存量行说明基准错了。

触发口径：`lint` 在**所有分支**推送都跑（六个 job 都是秒级，空跑也就几十秒）；`tidy` 独立成 `.github/workflows/tidy.yml`，只在 C++ 源文件 / 头文件、`.clang-tidy`、`tools/ci/check-clang-tidy.py`、`.github/scripts/resolve-base.sh` 改动时才触发。GitHub 的 `paths` 只能配在 workflow 上、不能配到 job，这是它单列的原因——留在 `lint` 里就只能是「每次推送都装 Qt/Rust」，或者用一个仍然要起 runner 的 `if` 去跳过。

## 对位（内置 VSCode 基准清单）

两道守卫并存，`push` / `ci` 两个阶段都跑：

- **`check-vscode-alignment.py`（v1）** 用扁平名字清单判「全库有没有这个名字」。
- **`check-vscode-file-alignment.py`（v2）** 用逐文件索引判「这个名字是不是住在本仓同名的那个文件里」，并给出逐文件覆盖。v2 的公共面判定与 v1 等价，差异在 `.cpp` 内的工具类型与函数名：v1 会 FAIL，v2 只 WARN。

`check-vscode-alignment.py` 校验两件事：一是 `src/minimal` 下的目录与源文件名是否和 VSCode `1.148.0` 同名同层，二是其中的类名与命令 id 是否沿用基准原名。

- 比对范围是自动发现的：`src/minimal` 下每个顶层目录，只要基准有同名 `src/vs/<name>` 就整棵比对（当前 `base`、`code`、`editor`、`platform`、`workbench`）；本仓新建的、基准没有的顶层目录单独 FAIL。
- 基准清单三份，都在仓库里、只有名字与路径、不含源码，**CI 与本地都不需要 clone VSCode**：`tools/ci/vscode-tree-1.148.0.txt`（`src/vs` 全量路径 14138 条）、`tools/ci/vscode-symbols-1.148.0.txt`（v1 用：名字 58497 条、命令 id 4911 条）、`tools/ci/vscode-file-index-1.148.0.json`（v2 用：8227 个 `.ts` 各自声明了哪些符号与命令 id），源提交同为 `661626d0`。
- 本仓多出基准同层没有的目录或源文件 → FAIL。改成基准的名字与层级，或登记 `tools/ci/vscode-dir-baseline.txt`。
- 本仓声明的类名或命令 id 在基准里找不到同名物 → FAIL。改用基准原名，或登记 `tools/ci/vscode-symbol-baseline.txt`（命令 id 另有 `cmd-namespace` 可登记产品自有命名空间，如 `plot`、`ribbon`）。
- 基准有、本仓缺 → WARN 聚合计数，不阻断（迁移进度）；逐条明细加 `--list-missing`。
- 基准里没有的本仓 C++ 函数名 → 默认 WARN 聚合（逐条明细加 `--list-symbols`）；要收紧跑 `--strict-functions`，升为 FAIL。
- 两级台账分别是 `tools/ci/vscode-dir-baseline.txt`、`tools/ci/vscode-symbol-baseline.txt`、`tools/ci/vscode-file-alignment-baseline.toml`。

`check-vscode-file-alignment.py`（v2）按对位文件逐个源文件审计，一个脚本两种模式：

- `--gen --tree <副本>`：从 VSCode 副本重算逐文件索引 JSON，只在升级基准时跑。
- 默认（`--check`）：审计。判据是名字归属三分类——名字在对位 `.ts` 里（`home`）通过；在基准别处（`elsewhere`）报 WARN 并指出基准住哪；全库都没有（`absent`）则公共面类名/枚举名 **FAIL**（头文件顶格声明为准，`.cpp` 内的工具类型与函数名只 WARN），命令 id 全库没有且首段不是登记过的自有命名空间 **FAIL**。`--strict` 把全部 WARN 升 FAIL，`--list-files` / `--list-gaps` / `--list-elsewhere` 出明细。
- 台账 `tools/ci/vscode-file-alignment-baseline.toml` 一个文件两段：第一段豁免（债务，`dir` / `file` / `class` / `enum` / `function` / `elsewhere` 各一个字符串列表，不搞 `kind` 判别字段，只能缩小不能随手加大）、第二段声明（`command` 产品自有的命令段，即命令 id 的首段、不是 C++/TS 的 namespace，长期有效、不适用只能缩小）。键名、`schema`、重复条目与非法路径都会被校验，写错直接退 3——门禁把它记为 FAIL；只有缺基准清单、解释器太老这类环境问题才退 2，门禁记为跳过。

- 升级基准：先按 `tools/ci/gen-vscode-symbols.py` 的命令重生成路径清单，再重生成符号清单与逐文件索引，三份都整文件替换、禁止手改单行。

```bash
git clone --filter=blob:none --no-checkout --depth 1 --branch 1.148.0 https://github.com/microsoft/vscode.git vs
git -C vs sparse-checkout init --cone && git -C vs sparse-checkout set src/vs && git -C vs read-tree -mu HEAD
tools/ci/gen-vscode-symbols.py --tree vs --out tools/ci/vscode-symbols-1.148.0.txt
tools/ci/check-vscode-file-alignment.py --gen --tree vs
```

## vendored 第三方（ads / lua / saribbon）

`src/3rdparty/<lib>` 的源码必须等于上游基线，差异必须登记在各自的 `src/3rdparty/<lib>/VENDOR.md`，清单是同目录的 `vendor.sha256`（`--gen` 生成，勿手改）。纳入门禁的是 `ads`、`lua`、`saribbon`；`mavlink/generated` 是生成物，见其 `VENDOR.md` 说明，不比对。

push 阶段的「2b)」段按库循环，只在改动命中该库目录、`tools/ci/check-3rdparty-vendoring.py` 或任一 `VENDOR.md` 时执行。覆盖：未登记差异、未登记新增文件、工具丢失、补丁被上游内容覆盖、补丁改了没重新登记、清单多出文件、清单与台账基线不一致。

```bash
tools/ci/check-3rdparty-vendoring.py --lib lua                 # 离线，按 vendor.sha256 比对
tools/ci/check-3rdparty-vendoring.py --all                     # 三库一起
tools/ci/check-3rdparty-vendoring.py --lib ads --gen           # 升级后联网重算清单
```

哈希取**入库字节**（`git cat-file blob`），不读工作区：Windows 上 `core.autocrlf` 会改写检出的行尾，读工作区会让同一提交在 Windows 必红。文件集合也取 `git ls-files` 而不是 `find`——被 `.gitignore` 吃掉的上游文件在 CI 新检出里不存在，按 `find` 收录会「本地绿、CI 红」。

补丁行同时记基线哈希与本仓哈希：等于基线 → 补丁丢了；既不等于基线也不等于本仓 → 补丁改了却没重跑 `--gen`。

CI 对应 `vendoring` workflow（GitHub 镜像，按路径触发，三库各一个 job，离线秒级）。

## 三条硬禁令

1. **不整文件重排。** 重排把改动行撑到上千行，tidy 拿历史 warning 撞红，blame 报废。统一风格单独一笔 `style:` 提交，事先说清。
2. **不放宽门禁换绿。** 不改断言、不删测试、不加 `#ifdef` 绕守卫、不把判据从 0 改成 ≤N、不改 `.clang-tidy` 白名单。
3. **不用 `--no-verify`、不 force-push `main`、不在旧 base 上推。** `SKIP_PREFLIGHT=1` 只用于失败项与本 PR 无关的紧急推送，并在 PR 写明原因。

## 本地验不了的三项

| 项                | 典型表现                                                               | 处理                            |
| ----------------- | ---------------------------------------------------------------------- | ------------------------------- |
| `macos-compile`   | termios 缺 `B921600` / `B460800`、bash 3.2 变量名、AppleClang 告警差异 | owner 指派修，修完在 PR 重跑    |
| `windows-compile` | MSVC 行为差异、sccache 命中异常                                        | 同上                            |
| GUI 起窗          | `ps_test_gui` 存量约 1/30 SegFault                                     | 先确认是否存量；新增的当 bug 修 |

这三项红了不许改 CI 放宽。

## 红了怎么查

1. 报错行号与本地对不上：先 `rebase origin/main`，再看。
2. `format` / `markdown`：`tools/ci/check-format.py --scope staged --action write` 修完重提交。
3. `tidy`：看命中的是不是你新增的行；命中存量行是基准错。
4. 平台腿：对照上表，走 owner 指派。
5. 真 bug：修。

## 合并前

CI 全绿不等于可合。主线合并前同时满足：

1. 本地 `--stage ci` 通过，含 `main` 与本分支合并后的状态；
2. PR 最后一轮 CI 全绿；
3. 四步门禁（APPROVE / testers / test APPROVE / merge）走完；
4. owner 点头。

## hook

```bash
python3 tools/setup/setup.py install        # 环境 + 仓库存在 .githooks 时注册 hook
python3 tools/setup/setup.py repair  # 只重挂 hooks 与入口（状态用 check 看，卸载工具链用 uninstall <组件|all>）
```

- `pre-commit`：`--stage commit`，格式化暂存区（只修不拦），并对疑似整文件重排告警；合并、变基、拣选、回滚进行中或暂存区为空时跳过自动格式化。
- `pre-push`：`--stage push`，失败阻断。只校验分支 ref：纯删除分支、推 tag/notes 等不含 `refs/heads/*` 的推送直接跳过；比对基线按 `origin/main` → `<remote>/main` → 本地 `main` 解析，不假定远端名是 `origin`。
- 非 Git 工作树跳过 hook 注册与检查；在 Git 工作树内 `.githooks` 缺失时 `check git-hook` 直接失败。
- CMake configure 会自动注册 hook，并跑一次 `python3 tools/setup/setup.py prepare`（缺件默认自动补装，`--no-install` 才只体检）；补装后复查仍不过才终止配置并给出手动命令；CI 环境跳过。
- 绕过：`SKIP_PREFLIGHT=1 git push`、`git commit --no-verify`。不建议，CI 仍会拦。

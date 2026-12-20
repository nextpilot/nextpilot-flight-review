# tools — 开发、门禁与发布工具

## 从这里开始

日常只用三个入口：

| 场景               | 命令                                                                         | 文件                                           |
| ------------------ | ---------------------------------------------------------------------------- | ---------------------------------------------- |
| Windows 构建与运行 | 只记 `cmake --preset default` / `cmake --build --preset default -j`          | 无包装命令                                     |
| 环境安装与体检     | `tools\setup\windows.bat install` / `check`；Linux 用 `tools/setup/ubunt.sh` | `setup/setup.py` 及其薄壳                      |
| 推前门禁           | `tools/psc/psc check --stage push`；C++ 或全量用 `--stage ci`                | `tools/psc/psc` → `tools/ci/preflightcheck.py` |

Windows 的编译环境（MSVC、Qt、受管 PATH）只由 `setup.py` 准备，并生成 `%USERPROFILE%\.ps-deps\env.ps1`，注册到 PowerShell profile、Windows Terminal 和 VSCode 默认终端；不提供 `dev.bat build/test/run` 这类第二套命令。手动兜底只有 `%USERPROFILE%\.ps-deps\env.bat` 一个入口。

其余是内部工具，命令与参数不承诺稳定；改调用方前先查本表。

## 入口

### psc 统一命令入口（`tools/psc/`）

git 式一级命令：`psc [命令] [开关…]`（install / uninstall / doctor / repair / update / prepare / check / build / gen / pack）。一级命令由各域自己写——命令就是一个继承 `runtime.command.Command` 的类，住在它干活的脚本里（`setup/commands.py` 的六个动词、`ci/preflightcheck.py` 的 `Check`、`build/__main__.py` 的 `Build`、`codegen/commands.py` 的 `Gen`、`pack/commands.py` 的 `Pack`）。类定义即注册：模板类的 `__init_subclass__` 在 import 时把子类收进 `Command.registry`，psc 把 `tools` 下的脚本 import 一遍按这张表发现并分发，自己不持有任何命令，也不扫描源码。新增一级命令只在该域写一个类（`name` / `summary` + `parser` / `run`），psc 与 help 都不用改；漏声明 / 重名 / 缺契约由 `ci/check-psc-registry.py` 拦。两种调用：仓库内源码直调 `python3 -m psc <命令>`（CI 与本地），装好后用 `<root>/bin` 的入口壳 `psc <命令>`。

入口壳只做一件事——从 cwd 向上定位 `tools/psc` + `toolchain.json` 的仓库根，设好 PYTHONPATH 转给 `python -m psc`；不含版本逻辑、不写死仓库路径，多版本 checkout 各自识别。三壳同源：`psc`（POSIX sh）、`psc.ps1` + `psc.cmd`（Windows，cmd 绕 ExecutionPolicy），`psc install` 成功后自举装到 `<root>/bin`。命令实现与转调在各自域的脚本里，`tools/psc/` 只管发现、解析、分发与 help。

顶层用标准 argparse `add_subparsers()` 注册每个一级命令：命令识别、未知命令报错走 argparse；子 parser 只接 `-h` 与 REMAINDER，透传参数从原始 argv 切片保序。命令自己的参数由该命令模块的 `build_parser(prog)` 定义——`psc <cmd> -h` 与 `psc help <cmd>` 都拿它 `format_help()` 渲染，参数说明只有这一份（setup 的六个动词借 `setup.py` 里 `Cli.subparser(verb)`，check 借 `preflightcheck.build_parser`，build 借 `build.__main__.build_parser`）；注册表读类对象的 `name` / `summary` / `hidden` / `phase` 供 `psc --help` 列表，不存任何参数文本。

输出统一走 `tools/runtime/log.py`（`tools/psc/output.py` 只再做一层名字导出；stdlib logging，不落盘、只到 stdout/stderr）：命令失败时门面醒目打印「命令名 + 退出码 + 环境 + 失败详情提示」，异常兜底也打印问题，不静默。`detect_env()` 识别 `github-ci`/`gitee-ci`/`ci`/`dev`（GitHub 优先于通用 CI），INFO/成功→stdout，警告/错误→stderr。颜色仅交互终端启用；CI 或非 TTY 自动无色——GitHub 日志里 ANSI 码是乱码，必须关；`NO_COLOR` 强制关、`FORCE_COLOR` 强制开可覆盖。

### setup.py 及其薄壳

编译环境统一入口，git 式：`setup [全局开关] <子命令> [子命令开关] [参数…]`，不给子命令只打 help（退出码 2），不替用户默认跑体检。psc 侧的六个一级命令（`install` / `uninstall` / `doctor` / `repair` / `update` / `prepare`）是 `setup/commands.py` 里的 `Command` 子类，都转调本域 `setup.py` 的 `Cli.main`，不重复实现。给用户看的只有五条：

- `install [组件…]`：装；不给组件就是全量（装完顺带写 env、挂 hooks/入口、自检），`--dry-run` 只列将做什么
- `uninstall [组件|all]`：卸受管目录，`--dry-run` 只列将做什么，`--force` 跳过确认
- `check [组件]`：体检：实测 / 要求 / 来源 / 落点 / 修法；`--json` 给门禁/CI
- `repair`：只修接线：重写 env.sh / env.ps1 / env.bat、重生成薄壳、重挂 git hooks 与 profile / Windows Terminal / VSCode；`--check` 只比对薄壳（CI 用）
- `update [组件…]`：列当前钉住的版本（`--json` 给 CI / 打包）；`--update-hashes` 重算 sha256，默认只列差异，`--write` 回写 `toolchain.json`

内部接口只有一条（CMake configure 门禁），跟上面同级、也是子命令，只是不出现在 `--help` 里，`setup.py --help-all` 可查：

- `prepare`：configure 门禁，输出一份 JSON 给 CMake（`--cc` / `--out` / `--no-install`）

开关只挂在用它的子命令上：`--dry-run` 在 `install` / `uninstall`，`--json` 在 `check` / `update`，`--check` 在 `repair`，`--cc` / `--out` / `--no-install` 在 `prepare`。位置写错 argparse 直接报错，不再有「哪都能写、写了没生效」的开关。

全局开关：`--version`（读 `versions.env` 的 `PS_APP_VERSION`）、`--help-all`、`--root`（环境根）、`--qt-dir` / `--ccache-dir`（等价 `-DPS_QT_DIR` / `-DCCACHE_DIR`）。三个环境路径开关在子命令前后都认（`setup --root X install qt` 与 `setup install qt --root X` 等价），其余全局开关只认子命令之前的位置。`check --json` 的字段是 `ok` / `ps_deps_root` / `tools[{tool,require,actual,source,ok,path}]`，`prepare` 的 `env` / `qt` / `ccache` / `git_hook` 见其实现。

版本与哈希来自仓库根 `toolchain.json`（唯一声明处）；下载源（镜像）仍写在各 `Tool` 类里。`windows.bat` / `.ps1` / `.sh` 是薄壳，负责准备受管 Python 后转给内核。macOS 不在自动化支持范围（清单只有 linux/windows 产物），`check` 仍可识别系统已装工具。

### tools/ci/check-format.py

统一格式化入口。`--scope` 是选择面（`staged` / `unstaged` / `untracked` / `tracked` / `worktree` / `all` / 路径或通配 / `<base>...HEAD`），不写则按 stage 填默认。`--action check|write` 选只校验或回写；`--only md|py|cpp` 只跑一类。commit 阶段默认 `staged + write`，push / ci 阶段默认三点增量 + check。C/C++ 走 `git-clang-format` 的行级校验，选面没有基线时退化为整文件校验。

### tools/ci/preflightcheck.py

预检调度器。检查器、格式化、许可与 vendoring 全部由 Python 实现，`tools/ci` 里没有 shell。`preflightcheck.py` 不维护清单：启动时 import 一遍 `tools/ci/check-*.py`，从 `Checker.registry` 读出全部检查器；没继承 `Checker` 的脚本（如打包辅助 `check-product-bins.py`）自然不进门禁调度，也没有排除名单要维护。

三种调用同一份实现：`tools/psc/psc check`（git hook 与 CI 都走这条，解释器探测只在 psc 壳一处）、`python tools/ci/preflightcheck.py`、`python -m ci`。都不再拼脚本路径起子进程。

`--only <检查器名>` 只跑指定检查器，全名（`check-doc-links`）或元数据短名（`doc-links`）都认，可重复给多次；名字写错或该阶段没有这个检查器直接报错，不会静默跑 0 个放行。单跑（恰好一个 `--only`）不注入门禁的阶段与选面，与直调检查器脚本等价。

`--` 之后的参数原样透传给那一个检查器，用于它自己的私有选项：

```sh
tools/psc/psc check --only check-architecture-visibility --stage ci -- --scope all --no-cache
tools/psc/psc check --only check-3rdparty-vendoring --stage ci -- --check --lib lua
```

`--` 必须配恰好一个 `--only`：同一串参数塞给多个检查器没有明确语义，直接报错。

检查器只自描述类属性 `stages`：

```python
class DocLinks(Checker):
    name = "doc-links"                                           # 短名，与文件名一致
    stages = ("push", "ci")                                      # 只在这些阶段被选中
    stages = {"commit": "write", "push": "check", "ci": "check"} # 阶段 + 动作
```

`stages` 是 dict 时，value 是 `check` 或 `write`；调度器按当前阶段把 `--stage` / `--action` 传给检查器。不写 `--scope` 时按 stage 填默认：develop=`worktree`、commit=`staged`、push/ci=`<base>...HEAD`；显式给 `--scope` 即覆盖默认。

`python tools/ci/preflightcheck.py --list` 会打印各阶段实际执行的检查器；动作不是默认 `check` 的会标出来：

- `develop`：本地手动快速集，`scope=HEAD`
- `commit`：`check-bulk-reformat.py`、`check-format.py [write]`
- `push`：推前快速集，`check-format.py` 为 `check`
- `ci`：在快速集基础上再加 `check-build-deps.py`、`check-clang-tidy.py`（全量构建由 `psc build` / CI 的 `build-and-test.yml` 承担，不在门禁重复跑）

## 内部工具

### 环境

- `setup/setup.py`：开发环境守卫内核单文件；`Platform` / `WindowsPlatform` / `LinuxPlatform` 是 Windows 与 Linux 差异的唯一一处（扫安装根、找 VS、受管入口用软链还是复制、Qt 用哪个 ABI）；`Director` 只排 Step 表，`ShellShims` 管仓库薄壳，`Entrypoints` 管 env / profile / WT / VSCode
- `requirements.txt`：Python 依赖与格式化 / 检查工具版本唯一源，装进 `$PS_DEPS_ROOT/toolchain/python/venv`
- `runtime/`：psc / ci / build 三个域共用的平级底座，域之间不互相 import。`env.py` 解析平台、deps 根、python、Qt、git、jobs，`apply()` 显式写 `PS_*`（import 不改环境），`ensure()` 供入口惰性就绪；`proc.py` 跑子进程（日志落盘、超时 124、缺命令 127、失败只看尾部）；`log.py` 分级日志与颜色决策、`detect_env`

### 门禁

- `.github/scripts/resolve-base.sh`：解析改动行基准，format / markdown / python / tidy 共用
- `runtime/scope.py`：门禁选面公共面：`--root / --scope / --work / --stage / --action / --include / --ignore / --env` 的参数定义（`add_common_args`）、把 `--scope` 解析成选择面的 `Context` 与 `context()`、按选择面取文件的 `select()`、`git` / `matches`
- `runtime/result.py`：检查结论三态 `Result` 与 `passed` / `failed` / `skipped` 构造器，退出码由它折算
- `ci/preflightcheck.py`：import `tools/ci/check-*.py` 读 `Checker.registry`，按检查器 `stages` 选择并传 `--stage` / `--action` / `--scope`；`execute(argv)` 是唯一实现，`tools/psc/psc check`、脚本方式与 `python -m ci` 共用；`--only` 单跑时不注入阶段与选面，`--` 之后的参数原样透传
- `psc/psc`：git hook 与 CI 的启动壳，从 cwd 向上定位仓库根并找解释器（`PS_PYTHON` → `python3`），然后 `python -m psc`
- `ci/check-product-bins.py`：打包产品二进制探测；当前工作台只产出 `plotscope-minimal`，`detect --build-dir` 输出 shell 变量或 JSON
- `ci/check-shell.py`：改动 shell 的 `bash -n`
- `ci/check-bulk-reformat.py`：整文件批量重排告警，按 `--scope` 的 diff 读改动行（非 diff 选面无语义，直接说明跳过），白名单 `bulk-reformat-allowlist.txt`
- `ci/check-clang-tidy.py`：ci 阶段 clang-tidy 增量配置、逐文件执行与新增行门禁
- `ci/check-3rdparty-vendoring.py`：vendored 三库（ads / lua / saribbon）漂移校验，`--lib <库名>|all`（默认 all），`--check` 离线 / `--gen` 重算 `<lib>/vendor.sha256`；只在 `ci` 阶段跑（全量 18 s，push 门禁由 CI 的 `vendoring.yml` 按路径覆盖）
- `ci/check-workflow-outputs.py`：校验 workflow 里 `steps.<id>.outputs.<key>` 的输出契约
- `ci/check-workflow-drift.py`：校验 workflow 手写构建参数与单一真源逐字一致——`build/configs.py` 的 `SAN_FLAGS` / `SAN_LINK_FLAGS` 对照 `build-and-test.yml` 的 `test-sanitizers` 腿，防"本地能过、CI 红"；静态读 AST + 正则，weekly `sanitizers.yml` 全量腿不在对齐范围；契约表 `CONTRACTS` 新增一行即可扩到别的参数
- `ci/check-psc-registry.py`：psc 一级命令注册守卫——读 `Command.registry` 的真类对象，拦命令回流 `tools/psc/commands/`、类缺 `name` / `summary`、`phase` / `hidden` 类型不对、命令名重复、缺 `run` 或 `parser`、类体又写回 `USAGE` / `DETAIL` / `FLAGS` 这类手写 help；判据是和模板类逐方法比对，混入与多层继承天然成立
- `ci/check-doc-links.py`：校验仓库内 markdown 的相对链接都能落到真实文件（外链与锚点不联网校验；`src/3rdparty/` 属上游裁剪文档，排除）
- `actionlint`：workflow 语法 + `run` 块 shellcheck；版本只在 `toolchain.json` 的 `toolchains.actionlint`，CI 用 `.github/scripts/toolchain-ver.cjs actionlint` 读，本地用 `setup.py install actionlint` 装到受管 deps（缺了 preflight 标 skip）
- `prettier`：markdown/json 格式化；版本同样只在 `toolchain.json` 的 `toolchains.prettier`，CI 用 `toolchain-ver.cjs prettier` 读，本地 `setup.py install prettier` 装进 `toolchain/prettier` 并挂 `bin/prettier`——`check-format.py` 命中它就不再走 `npx --yes`（省掉每次 npm 解析与冷启动下包）
- `ci/check-licenses.py`：第三方许可台账校验（表里列的文本存在、无未登记文本、随包拷贝没漏、vendor 许可副本没漂）
- `.github/workflows/lint.yml` / `tidy.yml`：lint 在所有分支跑秒级检查；tidy 按 C++ 路径触发（`paths` 只能配在 workflow 上，所以单列）

### 构建（`tools/build/`）

- `configs.py`：构建配置矩阵（release / debug / workbench / clang / asan）唯一真源；asan flag 与 CI `build-and-test.yml` 的 sanitizer 腿逐字对齐
- `engine.py`：configure → build → ctest 执行器，从原 `ci/check-build.py` 迁入（它是执行器不是守卫）
- `__main__.py`：`python3 -m build` 入口，并在这里定义 psc 一级命令 `Build`，转调同一份实现
- 全量构建走 `psc build` 与 CI 的 `build-and-test.yml`，门禁阶段不再重复跑构建

### 代码生成（`tools/codegen/`）

- `mavlink-gen.sh`：从 MAVLink 定义生成代码；产物已提交，构建不调用
- `mavlink-metadata.py` / `nmea-metadata.py` / `ubx-metadata.py`：从协议库或头文件生成 `*_database.json`
- `gen-seed-flights.py`：生成脚本自动化用的 seed CSV；构建与 CI 不调用
- `commands.py`：`psc gen` 的命令类 `Gen`；统一入口待这些脚本协议一致后接入

### 打包

- `pack-linux.sh`：Linux 便携 tar.gz，也是 deb / AppImage 的 stage 基础
- `pack-deb.sh`：Debian / Ubuntu `.deb`
- `deb-depends.py`：按 stage 内 ELF 的 `NEEDED` 推导 deb `Depends`，`--gen` 重生成 `packaging/linux/deb-deps.tsv`
- `pack-appimage.sh`：Linux AppImage
- `pack-macos.sh`：macOS 包
- `pack-windows.ps1`：Windows 包
- `commands.py`：`psc pack` 的命令类 `Pack`；统一入口待接入

打包脚本由 `.github/workflows/pack-release.yml` 与 `pack-dryrun.yml` 调用。

## 归档

- `spikes/`：一次性实验代码，不参与构建

## 单测

`tools/tests/` 是纯函数单测：不联网、不碰用户环境、秒级；preflight 在 `tools/` 改动时自动跑。

```bash
python3 -m unittest discover -s tools/tests -p 'test_*.py'
```

- `test_ps_setup.py`：版本表达式、产物定位、zip 路径穿越、exact_versions 规则
- `test_check_workflow_outputs.py`：`steps.x.outputs.y` 契约、job 键重复、退出码
- `test_check_doc_links.py`：断链定位、行内代码不误报、围栏、外链、vendored 排除

`check-3rdparty-vendoring.py` 不在此列：它的判定依赖真实 git 对象与基线清单，由 preflight 2b 段直接跑真检查（曾用删除/改写文件做变异验证）。

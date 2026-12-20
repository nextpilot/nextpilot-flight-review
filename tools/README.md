# tools — 开发、门禁与发布工具

## 从这里开始

日常只用三个入口：

| 场景               | 命令                                                                | 文件                                                                  |
| ------------------ | ------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Windows 构建与运行 | 只记 `cmake --preset default` / `cmake --build --preset default -j` | 无包装命令                                                            |
| 环境安装与体检     | `psc install` / `psc doctor`（两平台同一条命令）                    | `setup/` 域（一 tool 一文件），门面在 `runtime/toolchain/commands.py` |
| 推前门禁           | `tools/psc/psc check --stage push`；C++ 或全量用 `--stage ci`       | `tools/psc/psc` → `runtime/checker/preflight.py`                      |

Windows 的编译环境（MSVC、Qt、受管 PATH）只由 `psc install` 准备，并生成 `%USERPROFILE%\.ps-deps\env.ps1`，注册到 PowerShell profile、Windows Terminal 和 VSCode 默认终端；不提供 `dev.bat build/test/run` 这类第二套命令。手动兜底只有 `%USERPROFILE%\.ps-deps\env.bat` 一个入口。

其余是内部工具，命令与参数不承诺稳定；改调用方前先查本表。

## 入口

### psc 统一命令入口（`tools/psc/`）

git 式一级命令：`psc [命令] [开关…]`。一级命令由各域自己写——命令就是一个继承 `runtime.command.Command` 的类，住在它干活的脚本里：`runtime/toolchain/commands.py` 的六个工具链动词、`runtime/checker/preflight.py` 的 `Check`、每个 `ci/check-*.py` 的检查器（命令名 `check-<短名>`）、`build/commands.py` 的 `Build`、`codegen/commands.py` 的 `Gen`、`pack/commands.py` 的 `Pack`。类定义即注册：模板类的 `__init_subclass__` 在 import 时把子类收进 `Command.registry`，psc 把 `tools` 下的脚本 import 一遍按这张表发现并分发，自己不持有任何命令，也不扫描源码（`runtime` 是契约层不进扫描面，其六个动词与 `check` 门禁导演由 `psc/registry.py` 显式 import 一次）。新增一级命令只在该域写一个类（`name` / `summary` + `configure` / `run`），psc 与 help 都不用改；漏声明 / 重名 / 缺契约由 `ci/check-psc-registry.py` 拦。两种调用：仓库内源码直调 `python3 -m psc <命令>`（CI 与本地），装好后用 `<root>/bin` 的入口壳 `psc <命令>`。

入口壳只做一件事——从 cwd 向上定位 `tools/psc` + `toolchain.json` 的仓库根，设好 PYTHONPATH 转给 `python -m psc`；不含版本逻辑、不写死仓库路径，多版本 checkout 各自识别。三壳同源：`psc`（POSIX sh）、`psc.ps1` + `psc.cmd`（Windows，cmd 绕 ExecutionPolicy），`psc install` 成功后自举装到 `<root>/bin`。命令实现与转调在各自域的脚本里，`tools/psc/` 只管发现、解析、分发与 help。

顶层用标准 argparse `add_subparsers()` 注册每个一级命令：命令识别、未知命令报错走 argparse；子 parser 只接 `-h` 与 REMAINDER，透传参数从原始 argv 切片保序。命令自己的参数由它继承的 `configure(parser)` 定义——`psc <cmd> -h` 与 `psc help <cmd>` 都拿它 `format_help()` 渲染，参数说明只有这一份（六个工具链动词在 `runtime/toolchain/commands.py`，check 借 `runtime/checker/preflight.py` 的 `build_parser`，build 借 `build.commands.build_parser`，检查器就是它自己的 `configure`）；注册表读类对象的 `name` / `summary` / `hidden` 供 `psc --help` 列表（按命令名排序），不存任何参数文本。

输出统一走 `tools/runtime/log.py`（stdlib logging，不落盘、只到 stdout/stderr）：命令失败时门面醒目打印「命令名 + 退出码 + 环境 + 失败详情提示」，异常兜底也打印问题，不静默。`detect_env()` 识别 `github-ci`/`gitee-ci`/`ci`/`dev`（GitHub 优先于通用 CI），INFO/成功→stdout，警告/错误→stderr。颜色仅交互终端启用；CI 或非 TTY 自动无色——GitHub 日志里 ANSI 码是乱码，必须关；`NO_COLOR` 强制关、`FORCE_COLOR` 强制开可覆盖。

### 命名口径（函数与方法）

- 公共函数一律 `动词_名词`：取 `get_`、查 `find_`、判 `test_`（返回布尔）、造 `make_`、加 `add_`、跑 `run_`、施 `apply_`、归一并校验 `normalize_`。名词式命名（`reachable_url`、`common_args`）不算合格。
- 契约方法的名字由契约定，不为了凑动词前缀改名：`Command` 的 `configure` / `run` / `parser`，`ToolBase` 的六个动词与 `mount` / `describe` / `path_entries` / `config_files` / `env_pre_script`，`Result` 的三态属性 `passed` / `failed` / `skipped`。
- 私有 `_x` 同规则，可以跟它覆盖的契约方法同名（如检查器里的 `_check`）。

### setup 域（psc 提供契约动词，组件亦可单文件直跑）

编译环境只有一个入口，git 式：`psc [全局开关] <子命令> [子命令开关] [参数…]`，不给子命令只打 help（退出码 2），不替用户默认跑体检。六个动词的命令类都在 `runtime/toolchain/commands.py`（工具链契约是 runtime 的，不属于任何域的业务），`psc` 只发现与分发；`setup/` 只放组件，不出命令。每个组件文件也能单独跑（`python tools/setup/qt.py install`）：它按动词反查出同一个命令类，参数声明只有组件里那一份。给用户看的只有五条：

- `install [组件…]`：装；不给组件就是全量（装完顺带写 env、挂 hooks/入口、自检），`--dry-run` 只列将做什么
- `uninstall [组件|all]`：卸受管目录，`--dry-run` 只列将做什么，`--force` 跳过确认
- `doctor [组件]`：体检：实测 / 要求 / 来源 / 落点 / 修法；`--json` 给门禁/CI
- `repair`：只修接线：重写 env.sh / env.ps1 / env.bat、重生成自举壳、重挂 git hooks 与 profile / Windows Terminal / VSCode；`--check` 只比对自举壳（CI 用）
- `update [组件…]`：列当前钉住的版本（`--json` 给 CI / 打包）；`--update-hashes` 重算 sha256，默认只列差异，`--write` 回写 `toolchain.json`

内部接口只有一条（CMake configure 门禁），跟上面同级、也是子命令，只是不出现在 `--help` 里，`psc install --help` 可查：

- `prepare`：configure 门禁，输出一份 JSON 给 CMake（`--cc` / `--out` / `--no-install`）

开关只挂在用它的子命令上：`--dry-run` 在 `install` / `uninstall`，`--json` 在 `check` / `update`，`--check` 在 `repair`，`--cc` / `--out` / `--no-install` 在 `prepare`。位置写错 argparse 直接报错，不再有「哪都能写、写了没生效」的开关。

全局开关只有 `--version`（读 `versions.env` 的 `PS_APP_VERSION`）与 `--root`（环境根，剥掉它之后按 `PS_DEPS_ROOT` → `~/.ps-deps` 取默认）。`--root` 在子命令前后都认（`psc --root X install qt` 与 `psc install qt --root X` 等价）。组件自己的开关由组件声明（`--qt-dir` 属 qt、`--ccache-dir` 属 ccache，`psc install qt --help` 可查），不挂在门面上。`doctor --json` 的字段是 `ok` / `ps_deps_root` / `tools[{tool,require,actual,source,ok,path}]`（`update --json` 给 CI 与打包列钉住的版本），`prepare` 的 `env` / `qt` / `ccache` / `git_hook` 见其实现。

版本与哈希来自仓库根 `toolchain.json`（唯一声明处）；下载源（镜像）仍写在各 `Tool` 类里。`tools/psc/{psc,psc.ps1,psc.cmd}` 是入口壳；`tools/psc/bootstrap.{sh,ps1}` 由 python 组件生成，裸机上先下受管 Python 再 exec 回 `-m psc`。macOS 不在自动化支持范围（清单只有 linux/windows 产物），`check` 仍可识别系统已装工具。

### tools/ci/check-format.py

统一格式化入口。`--scope` 是选择面（`staged` / `unstaged` / `untracked` / `tracked` / `worktree` / `all` / 路径或通配 / `<base>...HEAD`），不写则按 stage 填默认。`--action check|write` 选只校验或回写；`--kind md|py|cpp` 只跑一类。commit 阶段默认 `staged + write`，push / ci 阶段默认三点增量 + check。C/C++ 走 `git-clang-format` 的行级校验，选面没有基线时退化为整文件校验。

### runtime/checker/preflight.py

门禁调度器（导演，不住域目录）。检查器、格式化、许可与 vendoring 全部由 Python 实现，`tools/ci` 里没有 shell。`preflight.py` 不维护清单：启动时 import 一遍 `tools/ci/check-*.py`，按 `CheckerBase` 子类从命令注册表挑出全部检查器；不继承 `CheckerBase` 的脚本自然不进门禁调度，也没有排除名单要维护。每个检查器同时是 `psc check-<短名>` 一级命令，`psc check` 只是按 stage 挑选与分发的聚合入口。

唯一入口是 `tools/psc/psc check`（git hook 与 CI 都走这条，解释器探测只在 psc 壳一处）；不再拼脚本路径起子进程。

`--only <检查器名>` 只跑指定检查器，全名（`check-doc-links`）或元数据短名（`doc-links`）都认，可重复给多次；名字写错或该阶段没有这个检查器直接报错，不会静默跑 0 个放行。单跑（恰好一个 `--only`）不注入门禁的阶段与选面，与直调检查器脚本等价。

`--` 之后的参数原样透传给那一个检查器，用于它自己的私有选项：

```sh
tools/psc/psc check --only check-architecture-visibility --stage ci -- --scope all --no-cache
tools/psc/psc check --only check-3rdparty-vendoring --stage ci -- --check --lib lua
```

`--` 必须配恰好一个 `--only`：同一串参数塞给多个检查器没有明确语义，直接报错。

检查器只自描述类属性 `stages`：

```python
class DocLinks(CheckerBase):
    name = "doc-links"                                           # 短名：命令是 psc check-doc-links，与文件名一致
    stages = ("push", "ci")                                      # 只在这些阶段被选中
    stages = {"commit": "write", "push": "check", "ci": "check"} # 阶段 + 动作
```

`stages` 是 dict 时，value 是 `check` 或 `write`；调度器按当前阶段把 `--stage` / `--action` 传给检查器。不写 `--scope` 时按 stage 填默认：develop=`worktree`、commit=`staged`、push/ci=`<base>...HEAD`；显式给 `--scope` 即覆盖默认。

`psc check --list` 会打印各阶段实际执行的检查器；动作不是默认 `check` 的会标出来：

- `develop`：本地手动快速集，`scope=HEAD`
- `commit`：`check-bulk-reformat.py`、`check-format.py [write]`
- `push`：推前快速集，`check-format.py` 为 `check`
- `ci`：在快速集基础上再加 `check-build-deps.py`、`check-clang-tidy.py`（全量构建由 `psc build` / CI 的 `build-and-test.yml` 承担，不在门禁重复跑）

## 内部工具

### 环境

- `setup/`：开发环境守卫，**一 tool 一个文件**（`gcc.py` `cmake.py` `ninja.py` `actionlint.py` `prettier.py` `python.py` `ccache.py` `rust.py` `msvc.py` `qt.py` `apt.py` `git.py`），`__init__.py` import 一遍即把 12 个组件收进 `ToolBase.__subclasses__()`。组件类体里只声明两个字符串：`stage`（`system` / `vcs` / `base` / `build` / `compiler` / `sdk`，安装顺序由这条序列定）与 `category`（体检分组）；六个契约动词 `install` / `uninstall` / `check` / `repair` / `update` / `prepare` 由 `ToolBase` 给默认实现，组件只重写需要的那几个；新增一个工具 = 加一个文件，不改门面、不改顺序表。挂载目标同样是组件（`winterm.py` / `vscode.py` / `profile.py`，`visible=False`、不参与安装，只实现 `mount()`）；落点由组件自己决定（`ToolBase.home` 是 `<root>/toolchain/<组件名>`，需要 venv / 子目录的组件自己往 `home` 下派生），装完把「我的目录」申报进 `registry.json`；本域不出命令（动词命令类在 `runtime/toolchain/commands.py`）；每个组件文件尾是 `raise SystemExit("<类>.main()")`，所以单文件直跑与 `psc <动词>` 走同一份实现
- `requirements.txt`：Python 依赖与格式化 / 检查工具版本唯一源，装进 `$PS_DEPS_ROOT/toolchain/python/venv`
- `runtime/`：四个域共用的平级底座（契约层，不进 psc 的目录扫描面），域之间不互相 import。`command.py` 给一级命令契约 `Command`（`name` / `summary` / `configure` / `run`，子类定义即注册）、`discovery.py` 把域里的脚本按文件 import 一遍（同一文件只加载一次）；`toolchain/core.py` 给工具链契约 `ToolBase`（六个动词的默认实现）、`ToolRegistry`（与 `checker/core.py` 同位：模板 + 注册）、`STAGES` / `CATEGORIES` 两张词表与三个排序、`DownloadSources` 与下载源汇总，`toolchain/manifest.py` 收清单（`DepsManifest`，`toolchain.json` 是唯一声明处），`toolchain/registry.py` 收环境落点表（装完写、卸完删，渲染层只读），`toolchain/commands.py` 给六个动词的一级命令（只有命令身份与参数声明），`toolchain/director.py` 按 stage 把某件事分发到每个组件，`toolchain/report.py` 摆体检表与失败项的修法，`utilities/fetch.py` 收取产物（可达性探测、按源取字节、sha256、低速中止，全是模块级函数，不包类）、`utilities/archive.py` 收解包（zip / tar.gz 带穿越防护）、`utilities/userconfig.py` 收用户自有配置文件的读写（备份 + 可选先校验再覆盖）——这几件与具体工具无关，`toolchain` 与 `setup` 都只是使用者；`checker/core.py` 给门禁契约 `CheckerBase`（继承 `Command`，命令名 `check-<短名>`）；`build.py` 给构建契约 `BuildBase`（继承 `Command`，把门面定好的 `--root` 补进参数，子类只实现 `perform`）；`env.py` 收平台策略（`Platform` / `PLATFORM`，Windows 与 Linux 差异的唯一一处）、路径布局（`RepoPathLayout` 只描述仓库内的落点；环境根只有一个默认值 `get_deps_root()` 与一个共用的入口目录 `get_managed_bin()`）与环境事实/施加（`get_bin_dirs()` 把入口目录加上注册表里各组件申报的目录拼成 PATH、`merge_path()` 是「前置 + 去重」的唯一实现、`ensure_dirs()` 装前建共用目录、python、jobs、`apply_env()` 显式写 `PS_*`、`ensure_env()` 惰性就绪、`detect_source`）；`find_command()` / `find_tool()` 是「该用哪个可执行」的唯一入口（受管 bin 目录优先于 PATH，`shutil.which` 只在本模块内部出现）；`proc.py` 是 tools 里起外部命令的唯一落点（`probe` 取回显、`run` 统一环境/解码/超时/日志、`run_logged` 落盘，超时 124、缺命令 127；`make_child_env()` 给受管 bin 前置后的子进程环境，域脚本不直调 `subprocess`）；`git.py` 是 tools 里调 git 的唯一入口（`git()` 统一拼 `-C <root> -c core.quotePath=false`，`git_out()` 取回显，域脚本不自己拼 git 命令）；`log.py` 分级日志与颜色决策、`detect_env`

### 门禁

- `.github/scripts/resolve-base.sh`：解析改动行基准，format / markdown / python / tidy 共用
- `runtime/checker/args.py`：检查器命令行公共参数的唯一声明处：`add_selection_args`（`--scope / --stage / --include / --ignore / --env`，门禁聚合器与单个检查器共用）、`add_context_args`（`--root / --work / --action`，只有单个检查器要）
- `runtime/checker/scope.py`：门禁选面：把 `--scope` 解析成选择面的 `CheckContext` 与 `make_context()`、按选择面取文件的 `select()` / `matches`；只算文件集，不管参数怎么声明。git 调用一律 `from runtime.git import git`，本模块不再转发
- `runtime/checker/result.py`：检查结论三态 `Result`（属性 `passed` / `failed` / `skipped`）与 `make_passed` / `make_failed` / `make_skipped` 构造器，退出码由它折算
- `runtime/checker/preflight.py`：门禁导演，import `tools/ci/check-*.py` 并按 `CheckerBase` 子类挑检查器，按检查器 `stages` 选择并传 `--stage` / `--action` / `--scope`；`execute(argv)` 是唯一实现，`psc check` 落到这里（`Check` 命令类同住本文件）；`--only` 单跑时不注入阶段与选面，`--` 之后的参数原样透传
- `psc/psc`：git hook 与 CI 的启动壳，从 cwd 向上定位仓库根并找解释器（`PS_PYTHON` → `python3`），然后 `python -m psc`
- `pack/product-bins.py`：打包产品二进制探测；当前工作台只产出 `plotscope-minimal`，`detect --build-dir` 输出 shell 变量或 JSON
- `ci/check-shell.py`：改动 shell 的 `bash -n`
- `ci/check-bulk-reformat.py`：整文件批量重排告警，按 `--scope` 的 diff 读改动行（非 diff 选面无语义，直接说明跳过），白名单 `bulk-reformat-allowlist.txt`
- `ci/check-clang-tidy.py`：ci 阶段 clang-tidy 增量配置、逐文件执行与新增行门禁
- `ci/check-3rdparty-vendoring.py`：vendored 六库（ads / doctest / lexilla / lua / saribbon / scintilla）漂移校验，`--lib <库名>|all`（默认 all），`--check` 离线 / `--gen` 重算 `<lib>/vendor.sha256`；只在 `ci` 阶段跑（全量 18 s，push 门禁由 CI 的 `vendoring.yml` 按路径覆盖）
- `ci/check-workflow-outputs.py`：校验 workflow 里 `steps.<id>.outputs.<key>` 的输出契约
- `ci/check-workflow-drift.py`：校验 workflow 手写构建参数与单一真源逐字一致——`build/configs.py` 的 `SAN_FLAGS` / `SAN_LINK_FLAGS` 对照 `build-and-test.yml` 的 `test-sanitizers` 腿，防"本地能过、CI 红"；静态读 AST + 正则，weekly `sanitizers.yml` 全量腿不在对齐范围；契约表 `CONTRACTS` 新增一行即可扩到别的参数
- `ci/check-psc-registry.py`：psc 一级命令注册守卫——读 `Command.registry` 的真类对象，拦命令回流 `tools/psc/commands/`、类缺 `name` / `summary`、`hidden` 类型不对、命令名重复、缺 `run` 或 `parser`、类体又写回 `USAGE` / `DETAIL` / `FLAGS` 这类手写 help；判据是和模板类逐方法比对，混入与多层继承天然成立
- `ci/check-doc-links.py`：校验仓库内 markdown 的相对链接都能落到真实文件（外链与锚点不联网校验；`src/3rdparty/` 属上游裁剪文档，排除）
- `actionlint`：workflow 语法 + `run` 块 shellcheck；版本只在 `toolchain.json` 的 `toolchains.actionlint`，CI 用 `.github/scripts/toolchain-ver.cjs actionlint` 读，本地用 `psc install actionlint` 装到受管 deps（缺了 preflight 标 skip）
- `prettier`：markdown/json 格式化；版本同样只在 `toolchain.json` 的 `toolchains.prettier`，CI 用 `toolchain-ver.cjs prettier` 读，本地 `psc install prettier` 装进 `toolchain/prettier` 并挂 `bin/prettier`——`check-format.py` 命中它就不再走 `npx --yes`（省掉每次 npm 解析与冷启动下包）
- `ci/check-licenses.py`：第三方许可台账校验（表里列的文本存在、无未登记文本、随包拷贝没漏、vendor 许可副本没漂）
- `.github/workflows/lint.yml` / `tidy.yml`：lint 在所有分支跑秒级检查；tidy 按 C++ 路径触发（`paths` 只能配在 workflow 上，所以单列）

### 构建（`tools/build/`）

- `configs.py`：构建配置矩阵（release / debug / workbench / clang / asan）唯一真源；asan flag 与 CI `build-and-test.yml` 的 sanitizer 腿逐字对齐
- `engine.py`：configure → build → ctest 执行器，从原 `ci/check-build.py` 迁入（它是执行器不是守卫）
- `commands.py`：`psc build` 命令类与参数定义（`build_parser`）
- `__main__.py`：`python3 -m build` 的入口件（Python 包机制要求的文件名），转调 `commands.main`
- 全量构建走 `psc build` 与 CI 的 `build-and-test.yml`，门禁阶段不再重复跑构建

### 代码生成（`tools/codegen/`）

- `mavlink-gen.sh`：从 MAVLink 定义生成代码；产物已提交，构建不调用
- `mavlink-metadata.py`：`mavlink-gen.sh` 的一步，导出字段单位与枚举
- `gen-seed-flights.py`：生成脚本自动化用的 seed CSV；构建与 CI 不调用
- `vscode-index.py`：从 VSCode 1.148.0 副本重算 `tools/ci/vscode-alignment-index-1.148.0.json`（目录集 + 逐文件名字），`--tree <副本>` 指定含 `src/vs` 的根；门禁只读产物，CI 与日常都不需要副本
- `nmea-metadata.py` / `ubx-metadata.py`：写向 `src/extensions/builtin/gnss/*_database.json`，该目录与产物已随解析器重写撤掉，未接入 `psc gen`
- `commands.py`：`psc gen` 的命令类 `Gen`，把目标映射到脚本、后面的参数原样透传（`psc gen vscode-index --tree vs`）；`-h/--help` 归门面，脚本自己的用法直接跑脚本看

### 打包

- `pack-linux.sh`：Linux 便携 tar.gz，也是 deb / AppImage 的 stage 基础
- `pack-deb.sh`：Debian / Ubuntu `.deb`
- `deb-depends.py`：按 stage 内 ELF 的 `NEEDED` 推导 deb `Depends`，`--gen` 重生成 `packaging/linux/deb-deps.tsv`
- `pack-appimage.sh`：Linux AppImage
- `pack-macos.sh`：macOS 包
- `pack-windows.ps1`：Windows 包
- `commands.py`：`psc pack` 的命令类 `Pack`，按目标映射到脚本并摆好参数，默认目标是当前平台

打包脚本由 `.github/workflows/pack-release.yml` 与 `pack-dryrun.yml` 调用。

## 单测

`tools/tests/` 是纯函数单测：不联网、不碰用户环境、秒级；preflight 在 `tools/` 改动时自动跑。

```bash
python3 -m unittest discover -s tools/tests -p 'test_*.py'
```

- `test_ps_setup.py`：版本表达式、产物定位、zip 路径穿越、exact_versions 规则
- `test_check_workflow_outputs.py`：`steps.x.outputs.y` 契约、job 键重复、退出码
- `test_check_doc_links.py`：断链定位、行内代码不误报、围栏、外链、vendored 排除

`check-3rdparty-vendoring.py` 不在此列：它的判定依赖真实 git 对象与基线清单，由 preflight 在 `ci` 阶段直接跑真检查。

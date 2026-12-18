# 编译与构建

## 依赖

| 组件       | 要求                                                                                        |
| ---------- | ------------------------------------------------------------------------------------------- |
| CMake      | ≥ 3.24                                                                                      |
| Qt         | ≥ 6.8.3（Core / Widgets / Gui / Svg）                                                       |
| C++ 编译器 | C++17（Linux: GCC ≥ 9；Windows: MSVC 2022 x64）                                             |
| Rust       | `cargo` 可用，channel 见 `src/plotscope/dataengine/common/model/kernel/rust-toolchain.toml` |
| Python     | 3.10+（只有 `tools/` 下的脚本需要）                                                         |

版本写在哪：

- 工具链（cmake / ninja / ccache / python / rust / qt）：仓库根 `toolchain.json` 是唯一声明处，`tools/setup/setup.py` 只读它，代码里没有版本号。每个工具只有两种字段：
  - `require` —— 门禁要求。裸版本号（如 `6.8.3`）表示「≥ 这一版、并且安装这一版」，带 `>=` 的表示只能给下限；
  - `artifacts` —— 实际下载的产物表，一条记录 = 一个可下载物，版本、文件名、哈希同处一条（改版本时三样一起改，哈希不手抄）。没有产物的系统组件（gcc / msvc / cmake / qt）不写这一段。
  - 平台统一用 `os` + `arch` 两个字段（`windows`/`linux`、`x86_64`/`aarch64`），不再有 `windows-x86_64`、`x86_64-unknown-linux-gnu` 这类拼出来的键；
  - `rust` 没有自己的版本号，用 `channel_from` 指向 `src/plotscope/dataengine/common/model/kernel/rust-toolchain.toml`（rustup 与 CI 的原生入口，`cargo` 直读）；`artifacts` 只描述 rustup 安装器本身。
- 哈希：`artifacts[].sha256` 由 `python3 tools/setup/setup.py update --update-hashes` 下载后回算；默认只列差异，确认来源后加 `--write` 回写，人不手抄。
- 给 CI / 打包取确切值：`python3 tools/setup/setup.py update --json`（只输出纯值，不含下限语义的组件）。
- CI 取单个值：`node .github/scripts/toolchain-ver.cjs qt|cmake|ninja|ccache|python|rust`。它只读文件、不执行 ps-setup（CI 里没有仓库外的 deps 根），Qt 读 `toolchain.json`，Rust 读 `src/plotscope/dataengine/common/model/kernel/rust-toolchain.toml` 的 `channel`，遇到 `>=` 这类门禁范围直接报错退出，避免把区间当可安装版本喂给 action。
- `versions.env` 当前只剩发布版本 `PS_APP_VERSION` 与 CI 的 `CMakeLists project(VERSION)` 一致性校验；工具链版本已不再从这里取，后续退役该文件（本卡不动打包流程）。
- 三方库（zlib / zstd / lz4 / nanoarrow）：`cmake/Dependencies.cmake` 顶部的 `PS_VER_*` 与 `PS_MIRRORS_*`。镜像按 `URL|SHA256` 排列，构建时按顺序探测，第一个可用的即用。

默认安装到 `~/.ps-deps`（Windows 为 `%USERPROFILE%\.ps-deps`），改到别处按优先级取第一个有值的：`-DPS_DEPS_ROOT=<path>` → 环境变量 `PS_DEPS_ROOT` → 平台缺省。命令行最高。

`PS_DEPS_ROOT` 只管**环境根**（`toolchain/`、`bin/`、`caches/`、`env.*`），不管第三方库。想用已经预编译好的 zlib / sqlite3 / zstd / lz4，另用 `-DPS_LIBS_PREFIX=<含 include 与 lib 的目录>`，缺省为空（走系统 / vcpkg / FetchContent）。两个变量互不影响，换工具链根不会顺带改库搜索路径。

## 环境组合速查

configure 的固定顺序是"体检 → 用现成的 → 缺了才装"，所以同一套命令能吃下下面这些机器。"自动"= 不用加任何参数。

| 机器现状                                          | Linux                                                                                                   | Windows                                                                                                      | 要你动手吗         |
| ------------------------------------------------- | ------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------ | ------------------ |
| 新系统，什么都没装                                | 受管 Python / CMake / Qt / Rust 装进 `$PS_DEPS_ROOT`；gcc、ninja、ccache 走 apt，缺了打印命令不代装     | 受管 Python / ninja / ccache / Qt 装进 `$PS_DEPS_ROOT`；MSVC 缺失时 `winget` 装 VS 2022 Build Tools 最小负载 | 自动，首次要下载   |
| 发行版工具链齐全（CMake ≥3.24、Python ≥3.10）     | 直接用系统的，不装副本                                                                                  | 直接用系统的，不装副本                                                                                       | 自动               |
| 版本低于下限（CMake 3.16 / Python 3.9 / Qt 6.5）  | 受管副本装进 `$PS_DEPS_ROOT`，PATH 与 Qt 前缀以受管优先                                                 | 同上                                                                                                         | 自动，旧版本不动   |
| Qt 已装但不在 `PATH`（如 `D:\program\Qt\6.12.0`） | 扫 `~/Qt`、`/opt/Qt`；命中即用                                                                          | 扫 `C/D/E:\Qt`、各盘符下 `<任意目录>\Qt`、`Program Files\Qt`、vcpkg；多份取版本最高                          | 自动               |
| Qt 版本低于 6.8.3                                 | 视为不可用，补装受管 6.8.3                                                                              | 同上                                                                                                         | 自动               |
| Windows 只有 MinGW 版 Qt                          | —                                                                                                       | 该 Qt 被忽略（ABI 不配套，配 MSVC 会在链接期炸），改装 MSVC 版                                               | 自动，日志会说明   |
| 没有免密 sudo                                     | 系统包不代装，打印 `sudo apt-get install …`；受管组件照常装进用户目录                                   | —                                                                                                            | 复制命令自己跑     |
| 内网 / 外网不通                                   | 镜像按顺序轮询（USTC / 阿里 / 清华）；全不通时把装好的 `$PS_DEPS_ROOT` 整份拷过去，门禁只认磁盘上的文件 | 同左（GitHub Releases 走 npmmirror / gh-proxy 等镜像）                                                       | 首台机器联网装一次 |
| 同一组件装了好几份                                | Qt 取版本最高；其余按 `PATH` 先后                                                                       | 同左                                                                                                         | 自动               |
| 已有旧的 `build/` 目录                            | 换过生成器就删掉重建；只换 Qt 用 `-DPS_QT_DIR` 覆盖                                                     | 同左                                                                                                         | 视情况             |

显式指定永远优先：`-D` > 环境变量（`PS_DEPS_ROOT` / `PS_QT_DIR` / `CCACHE_DIR` / `PS_LIBS_PREFIX`）> 缓存里的旧值 > 平台缺省。显式指定了低于下限的 Qt 也不会被放过，报错里会直接说是哪一项不满足。

## Linux / 云主机

```bash
tools/setup/ubunt.sh install     # 装齐 cmake / ninja / ccache / python / qt / rust
tools/setup/ubunt.sh check           # 体检：实测 / 要求 / 来源
tools/setup/ubunt.sh install qt      # 只补某一样
```

新机器上系统 cmake 低于 3.24 时先跑 `install`：它会下载一份受管的 Python 与 cmake，装进 `$PS_DEPS_ROOT`，不碰系统包。

装完后新开终端即可构建，不需要任何 `-D` 参数：

```bash
cmake --preset default                          # Release，落 build/release/
cmake --build --preset default -j"${PS_JOBS:-$(nproc)}"
ctest --test-dir build/release --output-on-failure      # 无显示器环境自动 offscreen

cmake --preset fast                             # 不编测试目标，改代码只编主程序，落 build/fast/
cmake --preset debug                            # Debug + 断言，落 build/debug/
```

并行度默认按本机核数；小内存机器收窄：`PS_JOBS=2 cmake --build --preset default`。

三个 preset 都用 Ninja，构建目录统一收进 `build/` 子目录（`release`/`fast`/`debug`；门禁的临时构建也落 `build/preflight-*`、`build/check`、`build/arch-guard`，仓库根不散落 `build-*` 目录）。若旧目录是别的生成器建的（Makefiles 等），删掉对应子目录重建——CMake 不允许在生成器不同的目录上 configure。

Windows 上 Ninja 还要求 PATH 中有 `cl.exe`。`tools\setup\windows.bat install` 会把 MSVC 环境写进 `env.ps1` 并注册到终端，重开终端后直接 configure 即可；临时排查也可以 `call %USERPROFILE%\.ps-deps\env.bat` 后再跑 cmake。

configure 会跑一次 `tools/setup/setup.py prepare` 做门禁：缺什么自动补装，装完复查，仍不过才终止并给出手动命令；只想体检不改机器就 `prepare --no-install`。

## Windows

```powershell
tools\setup\windows.bat install     # 装齐并生成 %USERPROFILE%\.ps-deps\env.ps1
# 关闭当前终端，重新开一个（或 VSCode 里新开终端）
cmake --preset default
cmake --build --preset default -j
ctest --test-dir build --output-on-failure
```

`install` 结束时会把环境注册到 PowerShell profile、Windows Terminal 的 `PlotScope Dev` 终端和 VSCode 默认终端，新开终端自动加载 `env.ps1`，不需要手动 source，也没有 `dev.bat build/test/run` 这类第二套命令。

想体检就 `tools\setup\windows.bat check`；想手动兜底就在 cmd 里 `call %USERPROFILE%\.ps-deps\env.bat`，之后同样只用原生 cmake 命令。

bat / ps1 薄壳只做一件事：找不到受管 Python 就下载一份独立的 python-build-standalone 到 `$PS_DEPS_ROOT\toolchain\python\`，然后把参数交给 `setup.py`。系统 Python 不被改动。受管安装落 `$PS_DEPS_ROOT`，清单：

| 项               | 说明                                                                                                                    |
| ---------------- | ----------------------------------------------------------------------------------------------------------------------- |
| Python           | python-build-standalone（钉版本 + sha256），系统自带 `tar.exe` 解压                                                     |
| ninja / ccache   | GitHub Releases（钉版本 + sha256）                                                                                      |
| MSVC             | 优先用机器上已装的 VS / Build Tools；都没有时 `winget` 装 VS 2022 Build Tools 最小负载（`VCTools`），不用去官网点安装器 |
| Qt               | aqt `windows desktop`，ABI 跟随实际编译器（MSVC 环境取 `win64_msvc2022_64`，可用 `PS_QT_ABI` 覆盖）                     |
| git              | 缺失时提示 `winget install --id Git.Git`，不静默安装                                                                    |
| 环境文件         | `env.ps1` / `env.bat`                                                                                                   |
| Shell / IDE 入口 | PowerShell `$PROFILE` 标记块、Windows Terminal fragment、`.vscode/settings.json`                                        |

### 已装好的工具不必重装

Windows 上软件常常不在统一目录，所以 configure 会先找现成的、找不到才装受管副本。

查找分两步，都写在 `tools/setup/setup.py`：

1. 先看 `PATH`（受管 `$PS_DEPS_ROOT\bin` 在最前，然后是系统）。
2. 不在 `PATH` 的再扫已知落点：`Program Files`、`Program Files (x86)`、`%LOCALAPPDATA%\Programs`、WinGet 的 `Links`，以及 Visual Studio 实例目录（vswhere 优先）。VS 自带的 cmake / ninja、scoop 的 ccache、手工装 Python 都在这一层找到。

`check` 的"来源"列会显示 `system` / `scan` / `managed`：`scan` 就是"装着但没进 PATH"，configure 会把它的目录前置进 `PATH`，后续不再重复安装。

想用自己的 Qt，任选一种指定方式：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DPS_QT_DIR=D:/program/Qt/6.12.0/msvc2022_64
$env:PS_QT_DIR = "D:/program/Qt/6.12.0/msvc2022_64"      # 或者先设环境变量
```

不指定时按顺序查找，命中即止：

1. `-DPS_QT_DIR` / `CMakeCache.txt` 里的旧值
2. 环境变量 `PS_QT_DIR`、`QTDIR`、`CMAKE_PREFIX_PATH`
3. 受管前缀 `$PS_DEPS_ROOT\toolchain\qt`
4. 常见目录：`C:\Qt`、`D:\Qt`、`E:\Qt`、`%ProgramFiles%\Qt`、`%USERPROFILE%\Qt`、`%LOCALAPPDATA%\Programs\Qt`，以及各盘符下一层的 `<任意目录>\Qt`（例如 `D:\program\Qt`）
5. vcpkg 的 `installed\<triplet>`

判据是目录里含 `lib\cmake\Qt6\Qt6Config.cmake`；版本按 ≥ 6.8.3 判，装的是 6.12 也算通过。找到后路径记进 `CMakeCache.txt`，下次 configure 不再查找；要换就重新 `-DPS_QT_DIR=...`。

想看清每个组件的落点和版本：

```powershell
python tools/setup/setup.py check         # 逐项：实测 / 要求 / 来源 / 落点 / 修法
python tools/setup/setup.py check qt      # 只看某一项
```

### 缺组件怎么补

configure 会自己补：`prepare` 默认缺什么装什么，装不上才 FATAL。想先看清缺哪一项，跑 `check`。手动作业按组件来：

```powershell
python tools\setup\setup.py check                 # 只体检，不改机器
python tools\setup\setup.py install msvc           # 缺编译器：winget 装 VS 2022 Build Tools（VC Tools + Windows SDK）
python tools\setup\setup.py install python         # 缺 Python / venv：pbs Python + venv（aqt、ruff 都落这里）
python tools\setup\setup.py install qt             # 缺 Qt：aqt 装 6.8.3 的 win64_msvc2022_64
```

**缺 Python**：一般不用自己装。`tools\setup\windows.bat` 先找受管 venv（`$PS_DEPS_ROOT\toolchain\python\venv`），其次找已下载的 pbs 解释器（`…\python\pbs\python\python.exe`），都没有才按版本 + sha256 下载 python-build-standalone 到 `$PS_DEPS_ROOT\toolchain\python`；全程不碰、也不依赖系统 Python。想显式重建 venv：`tools\setup\windows.bat install python`。

**缺 Qt**，按机器现状三选一：

1. 已有 MSVC 版 Qt（≥ 6.8.3）——不用装，指过去就行：`-DPS_QT_DIR=D:/program/Qt/6.12.0/msvc2022_64`。不在上面那些常见落点时尤其要显式指。
2. 完全没有 Qt——`python tools\setup\setup.py install qt`。前置是 MSVC 和 venv：没有 MSVC 时 `QtTool.get_abi_name()` 直接报"先装 msvc"，不会替你装一份 ABI 不配套的 Qt。装完落在 `%PS_DEPS_ROOT%\toolchain\qt\6.8.3\win64_msvc2022_64`，下次 configure 自动命中。
3. 只有 MinGW 版 Qt——不认。MSVC 配 MinGW 的 Qt 能过 configure，链接期才炸 LNK2038；必须换 MSVC 版（`install qt`，或用官方安装器装 MSVC 2022 64-bit 组件）。

内网或完全离线：`install qt` 走 aqt 在线源（官方 + 阿里云镜像），断网装不了；改用 Qt 官方 Online Installer 装 6.8.3+ 的 **MSVC 2022 64-bit** 组件，再 `-DPS_QT_DIR` 指过去。

Linux 同构：`tools/setup/ubunt.sh install qt` 装 `linux_gcc_64`；gcc / ninja / ccache 走 apt，脚本只在有免密 sudo 时代装，否则打印命令。

### 构建与运行

```powershell
cmake --build build --config Release -j
ctest --test-dir build -C Release --output-on-failure
```

Qt 的 DLL 在 `<Qt>\bin`，构建期已经处理：`PS_DEPLOY_QT=ON`（默认）时用 `windeployqt` 把 DLL 与插件拷到可执行文件旁边，双击即可运行；VS 里按 F5 也带好了 `PATH`。不想拷贝 DLL 就 `-DPS_DEPLOY_QT=OFF`，此时运行前需自己把 `<Qt>\bin` 加进 `PATH`。

## 构建面

两种模式下 `src/minimal` 都是必编的；`PS_WORKBENCH_ONLY` 只控制plotscope 树里的业务包（`workbench/contrib` 与 `toolbox`） 是否参与构建，不是用来「保护工作台不被跳过」。

默认全量编译（`PS_WORKBENCH_ONLY=OFF`）：外围 + minimal 一起编——`src/minimal` 工作台壳、全部 `src/plotscope/workbench/contrib` 贡献、`src/plotscope/toolbox` 内置 SPI 解析器与格式声明层，以及它们的测试都编入。产物是 `plotscope`（主产品）与 `plotscope-cli`；`plotscope-minimal` 是只链壳的独立产物（不链任何 `ps_contrib_*`）。

工作台模式 `-DPS_WORKBENCH_ONLY=ON`：只编 `src/minimal` 相关代码与测试——工作台全部目录、两个作为扩展闭环夹具的轻量贡献（`hello` 示例、`scintillaeditor`），以及 minimal 测试集；外围业务 contrib（scripting/protocol/plot/recording/dataload/mcp）、数据地基（dataset/context/parser/protocol 逻辑库、Rust kernel）、toolbox 全部跳过，产品目标 `plotscope`/`plotscope-cli` 随之不编。此模式下仍产出 `plotscope-minimal` 与 `plotscope-minimal-cli`。装配一律按 VSCode 贡献模型，`App` / `Intent` / `ExtensionRegistry` / `Pack` 不参与。

## 格式化

统一入口 `tools/ci/check-format.py`，覆盖 C/C++ 变更行、Markdown、Python：

```bash
tools/ci/check-format.py --scope staged --action write   # 修复暂存区（pre-commit 调的就是它）
tools/ci/check-format.py --scope origin/main...HEAD      # 只检查分支增量（preflight 调它）
tools/ci/check-format.py --scope worktree                 # 检查整个工作区
tools/ci/check-format.py --scope all                      # 全仓 Markdown + Python
tools/ci/check-format.py --scope src/plotscope/toolbox --only py    # 只查某个目录的一类
```

C/C++ 只格式化变更行（整树重排会毁 git blame）；选面没有基线时改整文件校验，全仓整树重排须显式 `--only cpp`。

提交前自动格式化靠 Git hook：`python3 tools/setup/setup.py repair` 注册 `core.hooksPath=.githooks` 等接线（configure 也会自动补上）。临时绕过：`git commit --no-verify`；彻底关闭：`git config --unset core.hooksPath`。hook 只看已暂存内容，`git add` 之后又改文件请重新 add。

工具版本固定在 `requirements.txt`（`clang-format`、`clang-tidy`、`ruff`、`mypy`、`shellcheck-py`），装法 `python3 tools/setup/setup.py install python`；prettier / markdownlint 由 `tools/ci/check-format.py` 用 `npx` 现取固定版本。本地与 CI 必须同版本，否则会出现"本地已格式化、CI 仍报 diff"或 clang-tidy finding 口径不一致。

`check` 的「python 包」段逐条列出 venv 里的实装版本与缺口（`tool` 有可执行、`lib` 只是库）；只补某几项用 `install python --only <包…>`，版本仍取 `requirements.txt`，不整批重装。

`clang-format` 与 `clang-tidy` 都锁到 LLVM 23 系列（见 `requirements.txt`），CI 的 `lint.yml` / `tidy.yml` 直接从该文件 `sed` 取版本、下载 wheel 解包成静态二进制，不再用 apt 的未锁版本（旧版 clang-tidy ≤15 会把 `auto *p = new T()` 误报为 "not initialized"）。wheel 版 clang-tidy 是静态 clang、不带 libstdc++ 头，`tidy.yml` 与 `tools/ci/check-clang-tidy.py` 会自动探测 GCC 的 C++ include 注入 `CPATH`，无需手工设置。

ccache、PCH、Ninja 的默认值和取舍见[构建加速](build-acceleration.md)。

## 配置项

改法三选一：`-D<VAR>=<VALUE>` 一次性、改 `CMakePresets.json` 长期、`cmake --preset <name> --fresh` 推倒重配。

| 变量               | 默认                          | 说明                                                                   |
| ------------------ | ----------------------------- | ---------------------------------------------------------------------- |
| `CMAKE_BUILD_TYPE` | `Release`                     | `Release` / `Debug` / `RelWithDebInfo`；Debug 才暴露断言与未初始化问题 |
| `PS_BUILD_TESTS`   | `ON`                          | 关掉只编主程序                                                         |
| `PS_DEPS_FETCH`    | `ON`                          | 缺 zlib / sqlite3 / nanoarrow 时构建期拉源码编静态库                   |
| `PS_DEPS_ROOT`     | `~/.ps-deps`                  | 环境根（工具链 / bin / caches）；`-D` 优先，其次环境变量               |
| `PS_LIBS_PREFIX`   | 空                            | 预编译 zlib / sqlite3 / zstd / lz4 前缀；只认 `-D`                     |
| `CCACHE_DIR`       | `$PS_DEPS_ROOT/caches/ccache` | ccache 缓存目录；`-D` 优先，其次环境变量                               |
| `PS_QT_DIR`        | 自动发现                      | Qt 前缀；指定后写入 `CMakeCache.txt`                                   |
| `PS_DEPLOY_QT`     | `ON`                          | Windows：构建后 `windeployqt` 拷 DLL                                   |

取值优先级：命令行 `-D` > `CMakePresets.json` 的 `cacheVariables` > 代码里的默认值。preset 只是"一组默认 -D"，`cmake --preset fast -DPS_BUILD_TESTS=ON` 仍然编测试；要连 preset 一起丢掉用 `--fresh`。

环境变量这一层按变量分别对待：`PS_DEPS_ROOT`、`PS_QT_DIR`、`CCACHE_DIR` 都既是环境变量、也是 CMake 缓存变量，两者同时存在时 `-D` 优先（`PS_DEPS_ROOT` 没有"环境变量压过 `-D`"的例外）。`PS_LIBS_PREFIX` 只有缓存变量一种入口，不读同名环境变量。`CMakePresets.json` 的 `environment` 只改 configure 进程的环境（本仓库只注入 `CCACHE_BASEDIR`），不写 `cacheVariables`，因此不会覆盖你用 `-D` 给的值；`PS_QT_DIR` 只有在本次缓存里没有值时才由 `prepare` 把发现结果 FORCE 写进缓存，显式 `-D` 过的值原样保留。`PATH`、`CMAKE_PREFIX_PATH`、`LD_LIBRARY_PATH` 由 `prepare` 按 `PS_DEPS_ROOT` 与 Qt 前缀算好后导出，命令行不要重复设置。

## 产物与运行

| 产物            | 路径                                                   |
| --------------- | ------------------------------------------------------ |
| GUI（工作台）   | `build/release/src/minimal/code/plotscope-minimal`     |
| CLI（headless） | `build/release/src/minimal/code/plotscope-minimal-cli` |
| 测试            | `build/release/tests/ps_test_*`                        |

```bash
./build/release/src/minimal/code/plotscope-minimal
./build/release/src/minimal/code/plotscope-minimal-cli --help
```

Windows 上两个 GUI 产物链的是 GUI 子系统（`WIN32_EXECUTABLE`），双击不挂控制台窗口；从终端启动时入口首行调 `routeStdioToConsole(false)` 接回父控制台（逐条对位 Chromium `base::RouteStdioToConsole`，Electron 在 `wWinMain` 里同样以 false 调用），`--version` / `--help` 因此显示在当前终端而不是被丢掉。stdout/stderr 已被重定向到文件或管道时保持原重定向（ctest 抓输出依赖这一点）；设 `PS_NO_ATTACH_CONSOLE=1` 可跳过接回（对位 Electron 的 `ELECTRON_NO_ATTACH_CONSOLE`）。命令行能力仍以 `plotscope-cli` / `plotscope-minimal-cli` 为准。Linux / macOS 没有子系统这一层，行为不变。

无显示器环境跑 GUI 冒烟：

```bash
QT_QPA_PLATFORM=offscreen ./build/release/src/minimal/code/plotscope-minimal --smoke
```

测试用 `assert` 驱动，Release 会定义 `NDEBUG`；`tests/CMakeLists.txt` 对 MSVC 统一加 `/UNDEBUG`，保证 Release 也是真断言。副作用不要写进 `assert`——Release 会把整段编译掉。

## 出发布包

发布脚本已切到单一入口 `plotscope`（`tools/pack/pack-linux.sh` / `pack-deb.sh` / `pack-appimage.sh` 与 macOS / Windows 打包脚本同名产出），包内不再有 `plotscope-gui`。本地验证跑 `--smoke`、`--help` 即可。

## 设置存储

`App` 构造时接收 `settingsPath`：为空则设置只存内存，进程退出即失；传入 JSON 路径则读写该文件。GUI 内「导出设置」可导出 `plotscope-settings.json`；CLI 的 `--record` / `--run` 场景用 `data.workspace.save` 保存工作区配方。

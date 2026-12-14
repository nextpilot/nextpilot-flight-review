# 构建加速：依赖镜像与编译缓存

## 为什么要镜像

本工程的源码依赖（zlib / zstd / lz4 / nanoarrow / sqlite3）在缺失时由 CMake `FetchContent` 拉源码编译。
直接从上游（GitHub release / 官方站点）下载在国内网络环境下经常超时或拿到 0 字节文件，
表现为「配置阶段卡住」或「下载成功但解压失败」。

解决办法是把这些依赖镜像到 Gitee 的 `nphelper` 组织下，构建时从 Gitee 拉包：

| 依赖      | 镜像仓库                       | 拉取形态                       |
| --------- | ------------------------------ | ------------------------------ |
| zlib      | `gitee.com/nphelper/zlib`      | `repository/archive/<tag>.zip` |
| zstd      | `gitee.com/nphelper/zstd`      | 同上                           |
| lz4       | `gitee.com/nphelper/lz4`       | 同上                           |
| nanoarrow | `gitee.com/nphelper/nanoarrow` | 同上                           |

## 镜像仓库的建法

以 nanoarrow 为例，镜像 = 上游仓库的 tag 归档，不含任何本地改动：

```bash
# 1. 按 tag 浅克隆（不要 --depth，否则 tag 可能取不到）
git clone --depth 1 --branch apache-arrow-nanoarrow-0.9.0 \
    https://github.com/apache/arrow-nanoarrow.git nanoarrow

cd nanoarrow
git checkout -b master apache-arrow-nanoarrow-0.9.0
git branch -a && git tag          # 确认 tag 已被带上来

# 2. 在 gitee.com/nphelper 下新建同名空仓库（public，默认分支 master）

# 3. 推分支与 tag（tag 必须推，archive/<tag>.zip 依赖它）
git remote add gitee https://gitee.com/nphelper/nanoarrow.git
git push gitee master
git push gitee --tags
```

要点：

- **tag 必须推上去**。`repository/archive/<tag>.zip` 靠 tag 定位，只有分支推上去会得到 404。
- **默认分支用 `master`**，与 zlib/zstd/lz4 现状一致。
- 镜像内容与上游 release tarball 的差异只有 `python/subprojects/arrow-nanoarrow`（Python 打包子项目，
  git 里是 submodule、release 包里是完整目录）。C/C++ 源码两者逐字节相同，CMake 构建路径不受影响。

## nanoarrow 的下载配置

`cmake/Dependencies.cmake` 里 nanoarrow 有两个候选 URL，CMake 依次尝试、第一个成功的即被采用：

```cmake
set(PS_DEPS_NANOARROW_URL
    "https://gitee.com/nphelper/nanoarrow/repository/archive/apache-arrow-nanoarrow-0.9.0.zip"
    "https://github.com/apache/arrow-nanoarrow/releases/download/apache-arrow-nanoarrow-0.9.0/apache-arrow-nanoarrow-0.9.0.tar.gz"
    CACHE STRING "nanoarrow 源码包")
```

第二个 URL 是上游 GitHub release，作为镜像未同步时的兜底。

### 哈希校验的坑

`PS_DEPS_NANOARROW_SHA256` **默认留空**（与 zlib/zstd/lz4 一致，那三个本来就没有哈希校验）。原因是：

- 多个候选 URL 共用同一个 `URL_HASH`，CMake 会对**实际下载到的那个文件**校验；
- Gitee 归档 zip 是服务端重新打包的，与上游 release tar.gz 哈希不同；
- 填上游 tar.gz 的哈希 → 走镜像时下载成功但校验失败，构建中断。

镜像同步完成后，若要开启校验，需填入 **Gitee zip 的实际哈希**，且必须保证镜像与该哈希一一对应；
否则宁可留空。`FetchContent_Declare` 侧已改为条件追加 `URL_HASH`，留空时不会生成校验参数。

## 编译缓存

`PS_DEPS_FETCH` 之外还有两层加速：

| 手段         | 开关 / 入口                 | 说明                                                                                                      |
| ------------ | --------------------------- | --------------------------------------------------------------------------------------------------------- |
| ccache       | `PS_USE_CCACHE`（默认 ON）  | 根 `CMakeLists.txt` 裸 `find_program(ccache)`，命中即设 `CMAKE_CXX_COMPILER_LAUNCHER`；探测不到就静默直连 |
| 测试目标裁剪 | `PS_BUILD_TESTS`（默认 ON） | 关闭后不编测试目标，显著缩短日常迭代构建；此时 ctest 无用例可跑，属预期                                   |

ccache 本身由 `python3 tools/setup/setup.py install cmake ninja ccache` 安装（自包含目录落
`~/.ps-deps/toolchain/ccache/`）。因为 `CMakeLists.txt` 里的探测靠 shell 的 `PATH`，
换机器后重跑一次脚本即可，不需要改仓库配置。

### 配置分三层（按"是否与路径绑定"划分）

ccache 的配置**不要堆在 shell 环境变量里**。环境变量优先级高于 `ccache.conf`，
一旦 `~/.bashrc` 里 export 了策略项，就只有 source 过脚本的终端生效，IDE / CI /
直接调 `ccache` 的场景会用另一套值。按下面三层放，所有入口读同一份：

| 配置项                                                 | 放哪里                                                                                              | 理由                                                                                                                                                                                          |
| ------------------------------------------------------ | --------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `CCACHE_DIR`                                           | `-DCCACHE_DIR=` 一次性 / 环境变量（`env.sh` / `env.ps1` 写入）/ 缺省 `<PS_DEPS_ROOT>/caches/ccache` | 决定缓存物理位置。configure 取值顺序 `-D` > 环境变量 > 缺省，然后导出到本次进程与 env 文件，IDE / CI 的子进程跟着走。**不放进 preset**：preset 写死根路径就会破坏自定义 `PS_DEPS_ROOT` 的用户 |
| `max_size` / `depend_mode` / `hash_dir` / `sloppiness` | `$CCACHE_DIR/ccache.conf`（脚本生成）                                                               | 纯策略、与路径无关；持久、团队一致、CI 也认                                                                                                                                                   |
| `CCACHE_BASEDIR`                                       | `CMakePresets.json` 的 `environment`（`${sourceDir}`）                                              | 与仓库绝对路径绑定，必须随仓库版本化；IDE / CI / `cmake --preset` 都读                                                                                                                        |

**为什么 `CCACHE_DIR` 不写进 conf、也不写进 preset**：`ccache.conf` 只在 `CCACHE_DIR` 指向该目录时才会被读到，
所以 conf 里再写一份 `cache_dir` 属于自我指涉，换了机器反而互相打架；正确做法是让 conf 只放纯策略，
物理位置由 configure 解析后**导出到进程环境**（`set(ENV{CCACHE_DIR})`），`cmake --build`、IDE 编译按钮这些
不 source env.sh 的入口也继承同一份值，策略（尤其 `sloppiness=pch_defines`）才不会失效——与 PCH 共存时
策略丢失会把所有编译判为 Uncacheable。preset 只注入 `CCACHE_BASEDIR`，不注入 `CCACHE_DIR`。

**两层校验，别混为一谈：**`python3 tools/setup/setup.py check` 只检查工具实际安装路径是否存在、
版本是否达标；它不判断当前 shell 的 PATH，也不做编译验证。`cmake configure`（内部跑 `prepare`）面向
“这次构建”，会检查解析出的 `CCACHE_DIR` 是否存在且可写、`CCACHE_DISABLE` 是否关闭，并用生成器最终
选中的编译器实编两次验证命中；Linux 本地 `PS_REQUIRE_CCACHE` 默认 ON，不通过直接失败。

内核写的 `ccache.conf`（`install` 时确保它存在；**`depend_mode` 按平台区分，IL2L1I**）：

```ini
max_size = 5G
# POSIX（GCC/Clang）——CMake 默认给 CXX 加 -MD -MT，编译器把依赖写进 .d：
depend_mode = true    # 用编译器依赖信息判命中，跳过完整预处理
# Windows/MSVC——依赖信息走 /showIncludes（stdout 文本），不是 -MD/.d：
depend_mode = false   # 实测 direct hit 可能不回放包含链，Ninja depfile 缺头文件依赖
hash_dir = false      # 工作目录不进哈希（本项目不用 __FILE__，无正确性风险）
sloppiness = pch_defines,time_macros
```

**为什么 `depend_mode` 按平台区分**：POSIX 下它是纯收益（8 文件最小工程实测，
二次全命中从 90ms 降到 65ms，命中判断不再跑完整预处理）。但 MSVC 的依赖信息
走 `/showIncludes`（stdout 文本解析）而非 `-MD/.d`，实测 ccache direct hit 命中时
可能不回放包含链，CMake/Ninja 的头文件依赖缺项——**改接口头文件不触发重编，
陈旧 TU 虚表槽位错位直接崩溃**（IL2K1T，见下文变体二）。正确性优先于命中速度，
Windows 下显式关闭；老机器上按旧模板生成的 conf 会被 `write_conf` 自动迁移。

**为什么 `base_dir` 不进 conf**：它与 checkout 的绝对路径绑定，写死在
`$CCACHE_DIR/ccache.conf`（本地、跨仓库共享）会串味。放进 preset 用 `${sourceDir}`
才能随仓库版本化。实测：两份不同 checkout 路径、各自 `CCACHE_BASEDIR=自身根`，
同一份源码 **8 hit / 0 miss**——换机器、换目录仍能命中。

**一个要澄清的误区**：`hash_dir=false` / `CCACHE_NOHASHDIR` **不能**让 Release 与
Debug 共享缓存。实测 `-O2` 编完再 `-O2 -g`，开不开 `NOHASHDIR` 都是 8 miss——
两者编译参数不同，哈希本就不同。切 preset 之所以"从零编"，主因是 `-O2`/`-g`
参数差异，不是工作目录。`hash_dir` 只在"同参数、仅工作目录不同"时有用
（实测 `-g` 跨 CWD：开则 8 miss，关则 8 hit）。

### MSVC：ccache 的依赖前缀必须与 cl 一致

ccache 用 `msvc_dep_prefix` 识别 `cl /showIncludes` 的输出行，默认值是英文
`Note: including file:`；中文版 MSVC 的 cl 输出 `注意: 包含文件:`。两边对不上时 ccache
**不把头文件依赖写进缓存条目**，命中回放时也不吐 `/showIncludes`，Ninja 于是把该 obj 的
依赖记成 0 条 —— 之后改头文件不触发重编，产出 ABI 不一致的二进制。

2026-12-14 Windows 本机实测：`build-local` 646 个 obj 里 465 个依赖记录为空；改
`editorService.h` 后 `explorerViewlet.cpp.obj` 不重编，双击资源管理器里的文件即
`0xC0000005`（旧 obj 按旧虚表槽位调 `openEditor`，落到 `EditorPaneRegistry::getEditorPane`）。

根 `CMakeLists.txt` 把 CMake 自己探测到的 `CMAKE_CL_SHOWINCLUDES_PREFIX` 透给 launcher，
不写死中文字面量——换英文系统时探测值自动变英文，与 ccache 默认天然一致。

**旧缓存条目不会自动修复**（条目里本来就没存依赖）。配置修好后要一次性重生成：

```bash
python3 tools/ci/check-build-deps.py --build-dir build   # 列出 #deps 为 0 的 obj
ninja -t clean && CCACHE_RECACHE=1 cmake --build build   # 强制真编一遍，重写条目
```

日常自检：`tools/ci/check-build-deps.py` 在 ci 阶段把"依赖记录为空的 obj"当硬失败。

### 多 worktree 并行开发：缓存必须落持久盘，`base_dir` 取公共父目录

并行开发时每个分支一个 worktree（`wt-c6` / `wt-c7` / `wt-c9` …），每个 worktree 有自己的
build 目录。若不做下面两件事，**每开一个新 worktree 都是百分百冷构建**，缓存工具形同虚设。

#### 两个真实故障

1. **`CCACHE_DIR` 在非交互 shell 里不生效。** 我们最初把 `CCACHE_DIR` 写在 `~/.bashrc`，
   构建脚本跑在非交互 shell 中，不读 `.bashrc` → 变量为空 → ccache 回退到
   `XDG_CACHE_HOME`（本机为 `/runtime/cache/user`，overlay 临时层，**环境回收即清空**）。
   表象是"缓存目录只有 1.8MB、`Hits` 恒为 0"，一路以为是"没命中"，其实是**根本没走那个目录**
   ——盘上那份 31MB / 1623 文件的真缓存从未被用过。
2. **`CCACHE_BASEDIR` 取仓库根，兄弟 worktree 不归一化。** 若 `base_dir` 指到
   `/home/user/nextpilot/nextpilot-flight-review`，而实际编译在 `/home/user/wt-c9`，
   两者的 `-I` / `-o` 绝对路径都不在 base 之下，无法折算成相对路径 → 跨 worktree 永远 miss。

#### 正确配置

```bash
export CCACHE_DIR=/home/user/.ps-deps/caches/ccache   # 持久盘（/home/user 卷），重置不丢
export CCACHE_BASEDIR=/home/user                     # worktree 的**公共父目录**，不是仓库根
export CCACHE_MAXSIZE=5G
```

- `base_dir` 取**所有 worktree 的共同祖先**（`/home/user`），这样 `wt-a/build`、`wt-b/build`
  里的路径会被折算成同一套相对路径，条目可互相复用。
- `CCACHE_BASEDIR` 直接写进 `CMakePresets.json` 的 `environment`（`${sourceDir}` 随仓库走）；`CCACHE_DIR` 不要硬编码，
  交给 `-DCCACHE_DIR=` 或 `env.sh`（由 `PS_DEPS_ROOT` 推导），非交互构建脚本里显式 export 一次即可。
- 校验：`ccache -p | grep -E "cache_dir|base_dir"` 不得出现 `/runtime`、`/tmp`、`/var/tmp`。

#### 实测：同仓库多 worktree 的命中率

| 场景                       | 配置                             |                  命中率 |
| -------------------------- | -------------------------------- | ----------------------: |
| c7 全新 build 目录（首次） | 默认目录（落 `/runtime`）        |       **0 / 114（0%）** |
| c7 同目录续编              | 持久目录 + `base_dir=/home/user` |       26 / 335（7.76%） |
| c8 全量                    | 同上                             | **132 / 652（20.25%）** |
| **c9 全新 worktree 首轮**  | 同上                             | **338 / 911（37.10%）** |

最后一行是关键判据：**全新 worktree、全新 build 目录的首轮就能命中三分之一**，
说明条目确实跨 worktree 复用（这些 TU 在 `wt-c8` 编过）。缓存体积随之从 1.8MB 长到 53MB。

反过来若首轮命中率仍是 0%，先查两件事：`ccache -s` 的 `cache_dir` 是不是临时层、
`base_dir` 是不是取成了仓库根。

#### 仍会 miss 的部分（与上述配置无关）

- **改 build 目录名**（如 `build/release` → `build/ninja`）：编译命令里带
  `-ffile-prefix-map=<binaryDir>=build`，目录名进了哈希，**条目全部失效**。
  `base_dir` 和 `hash_dir=false` 都救不回来——这一点在选生成器/换目录时必须有清醒预期。
- `3rdparty`（`saribbon` / `lua` / `ads`）：各自源目录不同、参数不同，命中率天然偏低。
- 改公共头文件：包含它的 TU 全部失效，这是正确行为，不是缓存失效。

### 预热缓存（手动跑一次）

ccache 的收益要等缓存里真有过东西才兑现。换机器、清过缓存目录、CI 冷 runner
都是空缓存，此时第一次全量构建仍然要跑满全程。

```bash
cmake --preset default && cmake --build --preset default   # 填满 Release 缓存
cmake --preset debug && cmake --build --preset debug       # 填满 Debug 缓存
```

不预热也不会坏，只是第一次构建仍是冷构建。环境脚本不再自动判定预热结果：
需要确认时自己看 `ccache --print-stats` 的 `cache_size_kibibyte`
（本仓库一次全量构建约产生 16.5MB，低于这个量级说明还是空缓存）。

注意缓存是全局共享的：别人留下的几百 MB 缓存也会让体积看着达标，
但里面未必有本仓库的条目——那种情况下日常构建照样 miss。

预热必须遵守三条，否则等于白烧几分钟（详见"配置分三层"与下方实测）：

1. **用 preset 本身** configure+build（`cmake --preset default`），不手拼 `-G` /
   `-DCMAKE_BUILD_TYPE`。preset 锁定了生成器（Unix Makefiles）和全部参数，
   手拼会与日常构建不一致，哈希对不上。
2. **build 目录就是 preset 的 `binaryDir`**（default→`build/release`，debug→`build/debug`）。
   绝不能另开 `build-warm/`——ccache 哈希含 `-I`/`-o` 的绝对路径，换目录就 miss；
   `CCACHE_BASEDIR` / `hash_dir=false` 只归一化工作目录，救不了 `-I`/`-o` 路径。
3. **Release 与 Debug 分别预热**。`-O2` 与 `-g` 是两套哈希，`build/release/` 暖了不代表
   `build/debug/` 暖。实测两套各约 220s。

### 实测基线

环境：5 核 / 8.2 GiB / 无 swap / Ubuntu 22.04 / GCC + Ninja。

| 场景                        |      耗时 |
| --------------------------- | --------: |
| 真冷构建（缓存为空）        |    227.8s |
| 预热后删 build 目录全量重建 | **14.8s** |
| 预热后改一个 .cpp 增量重编  |  **7.2s** |
| 预热命令本身（缓存已满时）  |      1~4s |

"删 build 目录全量重建"这轮打印了 **386 条 `Building CXX object`**，但 ccache
计数是 **418 hits / 0 misses**——即全部命中，没有一条真正编译。386 这个数字
反映的是 ninja 调度了多少个编译单元，不是实际编译量；判断是否真编译要看
ccache 的命中计数，不是看 make/ninja 打印了多少条。

### PCH 默认关闭

`PS_USE_PCH`（预编译头）默认 **OFF**。真实工程实测（5 核 / Ninja / 每组独立缓存）：

| 配置                | 冷构建 | 删 build 全量重建 |     增量 | 缓存体积 |
| ------------------- | -----: | ----------------: | -------: | -------: |
| **PCH 关 + ccache** | 194.4s |         **14.8s** | **2.6s** |   16.5MB |
| PCH 开 + ccache     | 246.0s |            245.6s |     5.8s |   1416MB |

PCH 在这个工程里是**纯负收益**：冷构建更慢（+27%），缓存体积涨 86 倍，
增量也慢一倍。所以默认关闭。PCH 的实验开关与实现由构建加速的另一条工作提供
（默认 `PS_USE_PCH=OFF`），仅供"没有 ccache、且反复全量重编"的场景显式开启。

用 8 文件最小工程做了机制验证（秒级，与真实工程结论一致）：

| 配置                             | 删 build 重建 | 命中                      | 缓存  |
| -------------------------------- | ------------: | ------------------------- | ----- |
| PCH 关 + ccache                  |         0.09s | hit=8 miss=16             | 0.2MB |
| PCH 开 + ccache（无 sloppiness） |         1.55s | **hit=0, uncacheable=18** | 0MB   |
| PCH 开 + ccache（有 sloppiness） |         0.21s | hit=9                     | 5.6MB |

**关键机制**：PCH 不是与 ccache"硬冲突"——配上 sloppiness 后能正常命中。
真正致命的是 `CCACHE_SLOPPINESS` 缺 `pch_defines,time_macros`：此时 ccache 报
`could_not_use_precompiled_header`，那些 TU 完全绕过缓存（最小例 18/18 全废），
缓存看着在涨实际每次都在重编。环境脚本已统一写入这两个 sloppiness 项。

`-fpch-preprocess` 实测无必要（加与不加命中数相同 9/9，缓存体积相同 5.6MB），
CMake 用 `-include` 引入 PCH 已满足 ccache 要求，故不加。
同时**不要**加 `include_file_mtime`/`include_file_ctime`——那会忽略头文件时间戳，
改过头文件的 TU 命中旧缓存、编出过期代码（最小例已验证改 `pch.h` 后 9 个 TU 全部正确重编）。

### 自查

```bash
ccache --print-stats | grep -E "direct_cache_hit|preprocessed_cache_hit|cache_miss|could_not_use_precompiled_header"
```

注意 `ccache -s` 里的 Hits/Misses 是**累计值**（自上次 `ccache -z` 起），
不是单轮。要看单轮数据，先 `ccache -z` 再构建。

## 工具安装镜像（rustup / pip / Qt / apt）

源码依赖走构建期的 `FetchContent` 镜像（上文）；而**工具本身**的安装由 `tools/setup/setup.py` 负责，
下载地址集中在各 Tool 类的 `urls`（代码常量）。每个工具给一组 URL，脚本按顺序轮询、第一个可达的即用：

| 工具   | 注入方式                                                | 镜像列表（节选，国内在前、官方兜底）         |
| ------ | ------------------------------------------------------- | -------------------------------------------- |
| rustup | `RUSTUP_DIST_SERVER` / `RUSTUP_UPDATE_ROOT` + installer | USTC `rust-static` → `sh.rustup.rs`          |
| pip    | `pip --index-url`（未显式配源时）                       | 阿里云 → 清华 → `pypi.org`                   |
| Qt     | `aqt --base`                                            | USTC `qtproject` → 阿里云 → `download.qt.io` |
| apt    | 临时 sources.list（仅 Ubuntu，不改系统源）              | USTC → 阿里云 → `archive.ubuntu.com`         |

**轮询机制**：6s 超时逐个探测，某源慢/不可达自动跳下一个，全部不可达用第一个并报真实错误。
这直接解决国内网络下 rustup 卡在下载 toolchain、pip/Qt/apt 官方源超时的问题
（实测 `static.rust-lang.org`、`pypi.org`、`archive.ubuntu.com` 在国内环境均超时，镜像全通）。
换源或调优先级只改对应 Tool 类的数组顺序，脚本无需改。
pip 用户在 `pip.conf` 显式配过 index 时脚本不覆盖；apt 仅对 Ubuntu 生成临时源。

### 增量构建目录过期：随机段错误 / LNK2019

切分支、`git rebase`、`git reset --hard` 之后复用同一个 build 目录，ninja 偶尔不会把
「头文件里结构体布局变了」传导到所有使用它的 TU。结果是二进制里混了一批按旧布局编出来的
目标文件：轻微时链接报未定义符号，严重时运行期随机段错误（读坏 `QString` / `std::function`
只字段即崩）。

实测过一次（`cc6fc053` 给 `IWebviewEditor` 加 `canSupportResource` 字段之后）：

| 现象                                                                            | 干净重建后 |
| ------------------------------------------------------------------------------- | ---------- |
| `openWithPicker.candidates` / `openDoesNotPersist` 两条用例 SegFault 1.2s       | 5/5 全过   |
| `ps_test_editor_multiview` 链接失败：`LNK2019` 找不到 4 参 `EditorService` 构造 | 链接通过   |

崩溃点落在 `EditorResolverService::declare` 里的一句结构体拷贝上，看着像空指针，实际是
`doc.customEditors` 的元素按新布局解释、而 `declare` 所在的静态库成员还是旧布局。

处置：**删掉 build 目录重建**，不要沿着崩溃栈去改代码。

```bash
rm -rf build            # Windows: 直接删或改名
cmake --preset default && cmake --build --preset default
```

有 ccache 时这一步通常只有十几秒（见上文实测），比逐条排查"疑似空指针"快得多。
判断依据：**同一份 main 上 CI 全绿、只有本机某个旧 build 目录崩**，且删目录重建即消失，
就是这个问题，不是代码回归。别用改断言、删用例、`#ifdef` 的方式绕过去。

#### 变体二：虚表槽位错位（IL2K1T，Windows 双击文件 AV）

同一根因的另一种表现，比字段布局错位更隐蔽——崩在虚函数调用而非结构体拷贝。

`IEditorService` 里有重载的虚方法 `openEditor`：双击文件走两参版
`openEditor(const QString&, const IResourceEditorInput&)`。当在虚表中间插入新的重载
（`openEditor(const EditorInputPtr&)`，typed input 路径）时，**两种方法在 vtable 里的槽位整体后移**。
若 `explorerViewlet.cpp` 所在的 TU 还是插入前编译的旧目标文件，它发出的 `call [vtable+N]`
就会落到新虚表的另一个 `openEditor` 重载上，参数语义完全错位——`QString` 被当成
`shared_ptr<EditorInput>` 解释，进而在 `getEditorPane` → `input->typeId()` 处对垃圾指针打虚调用，
表现为 `call qword ptr [rax+8]` 的 AV，故障地址恒定（同一处机器码）。

现象特征（与字段错位变体一致）：

| 现象                                                                     | 干净重建后 |
| ------------------------------------------------------------------------ | ---------- |
| 双击**任意**文件（含本不该崩的 `.txt`）1~2s 内进程消失，`0xc0000005`     | 全部正常   |
| 故障地址恒定 `exe+0x1d4124`                                              | 不再出现   |
| Windows 本地陈旧 `build-local` 崩；CI / Linux 干净构建 40 次压力跑零崩溃 | 一致通过   |

为什么头的改动没触发重编：本机 `ccache` 包装 `cl.exe`，direct hit 命中时不重新产出
`/showIncludes` 的包含链，CMake/Ninja 的头文件依赖因此缺项，`ninja -n` 显示"无需重编"，
旧 TU 就被一直复用。这是**构建缓存与本仓增量依赖的耦合**，不是 openEditor 的代码缺陷。

配置层根治（issue IL2L1I）：`tools/setup/setup.py` 的 ccache 模板已按平台拆分——
Windows/MSVC 下显式 `depend_mode = false`（正确性优先于命中速度），POSIX 保持 `true`；
老机器上按旧模板生成的 conf 属模板产物，`write_conf` 会自动迁移，真手工定制仍保留。

取证与处置（issue IL2K1T §⑤）：

1. **先删 build-local 全量重建**——绝大多数情况到这一步即消失，别沿崩溃栈改代码。
2. 需要在原陈旧目录上拿符号栈时，用 `tools/diag/relink-with-pdb.ps1` 对**同一批 .obj**
   原地重链出带 `/DEBUG:FULL` 的 exe（不重编译、不重 configure，保留错位现场），再 cdb
   `sxe av` 抓栈。
3. 回归保障：offscreen 用例 `file_explorer.il2k1t double-click open does not crash`
   （连续双击 + 事件循环推进）在干净构建下必须通过。

切勿因为"CI 全绿无法复现"就判定"没有 bug"或反过来去改 `openEditor` 的参数/断言——
虚表错位下任何源码层修补都是错的落点。

## 排查

| 现象                                                         | 原因与处理                                                                                       |
| ------------------------------------------------------------ | ------------------------------------------------------------------------------------------------ |
| `run install rust` 卡在下载 toolchain                        | 检查 `rust` 源 `mirrors` 数组里各 `dist_server` / `update_root` 的可达性；轮询会自动跳过不可达项 |
| `install` 下载慢但没失败                                     | 轮询会逐个试，前面的源超时（6s）会拖慢；把最快的源调到数组首位即可                               |
| 配置阶段卡在下载                                             | 走了上游 URL。确认镜像仓库已推 tag，且 `PS_DEPS_NANOARROW_URL` 首项是 Gitee 地址                 |
| 解压后找不到 `CMakeLists.txt`                                | tag 没推上去，404 后被当成 zip 解压失败。`git ls-remote --tags <mirror>` 确认                    |
| `rcc: error while loading shared libraries: libQt6Core.so.6` | 跑构建时 `LD_LIBRARY_PATH` 没包含 Qt 的 lib 目录，与依赖镜像无关                                 |
| `Could not find the Qt platform plugin "offscreen"`          | 同上，需额外设 `QT_QPA_PLATFORM_PLUGIN_PATH` 指向 Qt 的 `plugins/platforms`                      |
| 哈希校验失败                                                 | 填的哈希与实际下载源不匹配。清空 `PS_DEPS_NANOARROW_SHA256` 或填入对应源的哈希                   |
| 只有本机旧 build 目录崩 / 链接报未定义符号                   | 增量目录里混了旧布局的目标文件，删 build 目录重建（见「增量构建目录过期」）。别当代码回归查      |

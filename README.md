# PlotScope

时序日志的桌面绘图与分析工具。读飞行日志、车端总线、台架测量、卫导语句与普通 CSV，对齐时间轴、叠加绘图、导出结果。

[![lint](https://github.com/ComerLater/nextpilot-advance-plotscope/actions/workflows/lint.yml/badge.svg?branch=main)](https://github.com/ComerLater/nextpilot-advance-plotscope/actions/workflows/lint.yml)
[![build-and-test](https://github.com/ComerLater/nextpilot-advance-plotscope/actions/workflows/build-and-test.yml/badge.svg?branch=main)](https://github.com/ComerLater/nextpilot-advance-plotscope/actions/workflows/build-and-test.yml)
[![pack-release](https://github.com/ComerLater/nextpilot-advance-plotscope/actions/workflows/pack-release.yml/badge.svg?branch=main)](https://github.com/ComerLater/nextpilot-advance-plotscope/actions/workflows/pack-release.yml)
![platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS-0b7285)
![C%2B%2B17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-6.8-41CD52?logo=qt&logoColor=white)
![Rust](https://img.shields.io/badge/kernel-Rust-000000?logo=rust&logoColor=white)
![license](https://img.shields.io/badge/license-BSD--3--Clause-blue)

> CI 徽章与 Actions 链接指向 GitHub 镜像仓（Actions 仅在镜像侧运行）；主仓托管于 Gitee。

![PlotScope 主界面](docs/screenshots/PlotScope-Overview.png)

| 多曲线与游标                                    | FFT 频谱                              | 脚本工作台                                       |
| ----------------------------------------------- | ------------------------------------- | ------------------------------------------------ |
| ![多曲线](docs/screenshots/plot-multicurve.png) | ![FFT](docs/screenshots/plot-fft.png) | ![脚本](docs/screenshots/script-app-control.png) |

| 实时流与暂停                                   | 画布网格拆分                             | 协议编辑器                                          |
| ---------------------------------------------- | ---------------------------------------- | --------------------------------------------------- |
| ![实时流](docs/screenshots/live-streaming.png) | ![网格](docs/screenshots/split-grid.png) | ![协议编辑器](docs/screenshots/protocol-editor.png) |

## Features

- **格式覆盖**：PX4 ULog、ArduPilot DataFlash、Vector BLF、MDF4、rosbag2、CSV/TSV、NMEA·UBX、自定义顺序协议。
- **百万点级**：数据在 Rust 内核按列存储，绘图走 min/max LOD 金字塔，内存随画布像素宽、不随行数增长。
- **多源对齐**：源别名、起/中/末对齐、手动偏移，多架次叠加于同一画布。
- **统一入口**：GUI、CLI、Lua 脚本、MCP 代理均经同一条意图管道，可录制、可回放、可 headless 批跑。
- **领域可插拔**：解析器、面板、脚本、报告模板按领域打包在 `toolbox/`，增删领域包不需改动宿主。

产品形态参考 [PlotJuggler](https://github.com/facontidavide/PlotJuggler) 与 [LabPlot](https://labplot.kde.org/)，取舍偏向嵌入式日志与 headless。

## 支持范围

| 类别   | 内容                                                                  |
| ------ | --------------------------------------------------------------------- |
| 文件   | ULog / DataFlash / BLF / MDF4 / rosbag2 / CSV / NMEA·UBX / 自定义协议 |
| 实时   | MAVLink UDP、NovAtel OEM7、内置仿真                                   |
| 输出   | `.psl` 工作区、MCAP、原始字节，报告导出                               |
| 未支持 | 3D 曲面、GPS 地图、浅色主题（进行中）、CAN DBC（规划中）              |

## 安装

- **Linux**：`.AppImage` / `.deb` / `.tar.gz`；deb 的依赖由 ELF 的 SONAME 推导。
- **Windows**：`*-setup.exe`（NSIS）或 `*-portable.zip`。
- **macOS**：`.dmg`，arm64 与 x86_64 各一份。

发布包内附 `LICENSE`、`THIRD_PARTY_NOTICES.md` 与 `licenses/` 许可全文。产物由 CI 构建并冒烟：装完查许可落位、GUI 以 offscreen 启动、便携包内容核对、DMG 挂载后跑 CLI 与 GUI。

## 构建

依赖 CMake ≥ 3.24、Qt 6.8+（Core/Widgets/Gui/Svg）、C++17 编译器、Rust 工具链。只保留原生 CMake 入口。

```bash
# Linux
tools/psc/psc install
cmake --preset default && cmake --build --preset default -j
ctest --test-dir build --output-on-failure
```

```powershell
# Windows
tools\psc\psc.cmd install
cmake --preset default; cmake --build --preset default -j
ctest --test-dir build --output-on-failure
```

`install` 会把工具链装进 `~/.ps-deps` 并注册终端环境，新开终端即生效；之后直接用 PATH 上的 `psc`。裸机在这之前没有 Python 也行——入口壳会先下受管解释器。细节见[编译与构建](docs/develop/building.md)。

## 使用

PlotScope 入口 `plotscope` 直接启动是图形界面；带参数则不进交互界面，只跑那项检查再退出。工作台壳另有 `plotscope-minimal` 与 `plotscope-minimal-cli` 两个入口。

四个入口共用一份命令行解析（对位 VSCode `parseCLIProcessArgv`），内置命令集对称；差异只在是否带 contrib（贡献命令随链接面增长）与是否建 GUI：

| 入口                    | 范围              | GUI  |
| ----------------------- | ----------------- | ---- |
| `plotscope-minimal`     | 纯 minimal        | 带   |
| `plotscope-minimal-cli` | 纯 minimal        | 不带 |
| `plotscope`             | minimal + contrib | 带   |
| `plotscope-cli`         | minimal + contrib | 不带 |

```bash
plotscope                                  # 启动图形界面
plotscope --smoke                          # 离屏自检，退出码 0 即通过
plotscope --status                         # 进程与环境诊断（-s 别名；Version/OS/Memory/Process，对齐 VSCode --status 字段）
plotscope --contributions                  # 进程级贡献清单（本地扩展，VSCode 无此命令）
plotscope --plot-types                     # 绘图 contrib 贡献的命令（仅 contrib 产物有）
plotscope --extensions-dir DIR --list-extensions   # 列出外部扩展
plotscope --help                           # 全部选项
```

`--status` 字段对齐 VSCode `diagnosticsService.ts`；GPU/进程树/Workspace Stats 依赖 Electron 多进程，单进程应用不输出也不造假。`--plot-types` 演示 contrib 注册 CLI 命令：命令集随链接面增长，minimal 产物看不到。

## 文档

[用户手册](docs/manual/README.md) · [快速上手](docs/manual/getting-started.md)

## 架构

```text
src/
├── minimal/       通用最小工作台：base · platform · workbench · code
├── contrib/       Workbench Contribution 与业务包
├── toolbox/       官方内置 Extension（legacy）
├── plugin/        第三方 Extension（规划）
└── 3rdparty/      Qt-ADS · SARibbon · Lua 5.4 · MAVLink
```

依赖方向自上而下；反向查表或发意图。目录归属、依赖矩阵与架构设计见 [`docs/design/architecture.md`](docs/design/architecture.md)。

## 贡献

- 从 main 切分支，PR 合入，rebase 不 squash。
- 一个 issue 做一件事，对应一个 PR。
- PR 触发 AI 评审，阻断项处理完再请求合并。
- 动手前读 [AGENTS.md](AGENTS.md) 与架构设计记录。

## 许可与致谢

BSD-3-Clause，见 [LICENSE](LICENSE)；三方组件许可见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

内置 [Qt-Advanced-Docking](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System)（LGPL-2.1）、[SARibbon](https://github.com/czy1121/SARibbon)（MIT）、[Lua 5.4](https://www.lua.org/)（MIT）、[MAVLink](https://mavlink.io/)（MIT）。

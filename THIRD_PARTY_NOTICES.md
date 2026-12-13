# 第三方组件与许可

本项目自身采用 **BSD-3-Clause**，全文见 [LICENSE](LICENSE)。

发布包（AppImage / deb / tar.gz / NSIS 安装器 / macOS DMG）内一并附带本文件与 `licenses/` 目录，
目录下是各第三方组件的完整许可文本。**改依赖时要同步这张表**：加组件就加一行 + 一份文本，
删组件就删行（`tools/ci/check-licenses.py` 会拦住“表里有、包里没有”的漂移）。

## 运行时组件

| 组件                                      | 版本 / 基线                     | 许可（SPDX）                                       | 分发形态                               | 文本                               |
| ----------------------------------------- | ------------------------------- | -------------------------------------------------- | -------------------------------------- | ---------------------------------- |
| Qt（Core/Gui/Widgets/Network/Charts 等）  | 6.8.3                           | LGPL-3.0                                           | `lib/libQt6*.so*`，动态链接            | `licenses/LGPL-3.0-Qt.txt`         |
| Qt-Advanced-Docking-System（ADS）         | 5.1.1 之后（`edba03d`）         | LGPL-2.1                                           | `lib/libads.so*` / `ads.dll`，动态链接 | `licenses/LGPL-2.1-ADS.txt`        |
| SARibbon                                  | 2.9.7（`959e20491`）            | MIT                                                | 静态编入应用                           | `licenses/MIT-SARibbon.txt`        |
| Lua                                       | 5.5.1                           | MIT                                                | 静态编入应用                           | `licenses/MIT-Lua.txt`             |
| Scintilla                                 | 5.6.9                           | HPND                                               | 静态编入应用                           | `licenses/HPND-Scintilla.txt`      |
| Lexilla                                   | 5.6.0                           | HPND                                               | 静态编入应用                           | `licenses/HPND-Lexilla.txt`        |
| MAVLink（生成的 C 头文件）                | upstream 生成物                 | MIT（生成代码；生成器本身 (L)GPLv3，未随产品分发） | 静态编入应用                           | `licenses/MAVLink-COPYING.txt`     |
| zlib                                      | 1.3.1                           | Zlib                                               | 静态编入应用                           | `licenses/Zlib.txt`                |
| zstd                                      | 1.5.7                           | BSD-3-Clause                                       | 静态编入应用                           | `licenses/BSD-3-Clause-Zstd.txt`   |
| lz4                                       | 1.10.0                          | BSD-2-Clause                                       | 静态编入应用                           | `licenses/BSD-2-Clause-Lz4.txt`    |
| nanoarrow                                 | 0.9.0                           | Apache-2.0                                         | 静态编入应用                           | `licenses/Apache-2.0.txt`          |
| SQLite                                    | 3.46.1（amalgamation）          | Public Domain                                      | 静态编入应用                           | `licenses/SQLite-PublicDomain.txt` |
| Seti 文件类型图标（`:/icons/filetype_*`） | seti-icons 0.0.4 / VS Code Seti | MIT                                                | SVG 资源编入 qrc                       | `licenses/MIT-Seti.txt`            |

版本号以 `cmake/Dependencies.cmake` 的 `PS_VER_*`、`toolchain.json` 的 `toolchains.qt.require`、
`src/3rdparty/*/VENDOR.md` 的基线为准；本文件只做汇总，不另立版本来源。

## LGPL 组件说明（Qt / ADS）

两者都以**动态库**形式随包分发（`lib/`、`ads.dll`），未静态链接进可执行文件，因此适用 LGPL 的
“动态链接 + 可替换库”路径：

- 包内保留原始 `.so` / `.dll` 文件名与 SONAME，不重命名、不剥离符号表，用户可用同版本
  兼容实现替换后重新运行；
- 完整许可文本随包附带（见上表），源码可从上游获取（Qt：<https://code.qt.io/>；
  ADS：<https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System>）；
- 未对 LGPL 组件做任何修改；本仓对 ADS 的本地改动仅一处 `src/DockManager.cpp` 的
  空指针修复，已登记在 `src/3rdparty/ads/VENDOR.md` 并同步提交上游。

## 只在构建期出现、不随产品分发的工具

`setup.py` 管理的工具链（CMake / Ninja / ccache / Rust / Python / actionlint）、
`tools/codegen` 的生成脚本、CI 用的 GitHub Actions 均只在构建期使用，不进入发布包。

## 只在测试期出现、不随产品分发的依赖

| 组件    | 版本   | 许可（SPDX） | 分发形态                     | 文本                       |
| ------- | ------ | ------------ | ---------------------------- | -------------------------- |
| doctest | 2.4.11 | MIT          | 单头文件，仅测试目标静态编译 | `licenses/MIT-doctest.txt` |

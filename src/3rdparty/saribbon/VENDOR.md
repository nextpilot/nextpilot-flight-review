# SARibbon vendoring 说明

上游：<https://github.com/czyt1988/SARibbon>（MIT，见 `LICENSE`）。

## 基线

- 基线提交：`959e20491`（tag `v2.9.7`，2026-11-20）
- 上一版是 `v2.9.6`（`2fe6a2998`）；升级时上游已合入本仓此前两条修复（应用面板构造即隐藏、`setApplicationWidget` 绑定后隐藏），因此本地补丁从 3 条降到 1 条。

## 与本仓的差异

- `src/`：除下表两条补丁外，其余文件与 `959e20491` 逐字节一致（含新增的 `src/SARibbonBar/SARibbonParamGrid.{h,cpp}`）。
- 裁剪掉的上游顶层项：`docs/`、`example/`、`pyqt6/`、`pyside6/`、`pyexamples/`、`project.py`、`pyproject*.toml`、`MANIFEST.in`、`mkdocs.yml`、`requirements-docs.txt`、`.github/`、`.gitignore` 等文档与绑定产物。
- 额外裁剪：`src/SARibbonBar/3rdparty/`（`qwindowkit` 子模块占位 `CMakeLists.txt` + `cmd-build-example.sh`）。该目录只在 `SARIBBON_USE_FRAMELESS_LIB=ON` 时使用，本仓该选项为 OFF；示例脚本无 shebang，会触发 shellcheck SC2148。
- 本仓保留的 `cmake/`、`readme-cn.md`、`build.md`、`LICENSE` 与基线一致。`CMakeLists.txt` 里只有版本号属上游内容，另加了一条本仓补丁（见下表）。

## 本地补丁

| 文件 | 改动 | 出处 |
| ---- | ---- | ---- |
| `CMakeLists.txt` | `configure_file` 生成 `SARibbonBarVersionInfo.h` 时加 `NEWLINE_STYLE DOS`：上游没写这个参数，CMake 只在 Windows 转 CRLF、Linux 写 LF，于是每次 configure 都把已跟踪的源码树文件改成整文件换行 diff。显式 DOS 后各平台产出一致，与上游 tarball 里的 CRLF 字节对齐 | 本仓 |
| `src/SARibbonBar/SARibbonGallery.cpp` | `showMoreDetail()`：弹窗锚到整条 Ribbon 下方（原来锚在图库左上角会覆盖 Ribbon）；宽度按内容 `sizeHint` 展开（原来按图库宽度，而弹窗禁止横向滚动，内容被裁）；下方空间不足翻到上方（原来只做高度截断，`maxH` 无下限，可算出 0/负高度导致弹窗不可见） | 本仓 IKYPKQ；上游 PR [#165](https://github.com/czyt1988/SARibbon/pull/165) |

`SARibbonBarVersionInfo.h` 是 `configure_file` 生成后回写源码树的文件，上游 tarball 里本身就是 CRLF，台账按入库 CRLF 字节计哈希（`063772e8…`）。仓库 `.gitattributes` 对该文件钉了 `-text`，禁止 Git 归一化、也禁止 Windows 上的 `core.autocrlf` 改写换行，否则哈希会随检出环境漂移。因此不要在台账里把它改成 LF 口径。

`SARibbonGallery.cpp` 的行尾是本仓的 LF（上游为 CRLF），因此整文件哈希与上游不同；判定时按补丁项处理。

上游合并 #165 后，升级时删除 `SARibbonGallery.cpp` 这条补丁；`CMakeLists.txt` 那条不随上游合并消失，只在库里不再回写源码树时才能去掉。

## 基线自检

```bash
tools/ci/check-3rdparty-vendoring.py --lib saribbon           # 离线
tools/ci/check-3rdparty-vendoring.py --lib saribbon --gen     # 联网取基线 tarball，重算清单
```

## 升级步骤

1. 改本节顶部的基线提交，跑 `--lib saribbon --gen` 重算清单。
2. 覆盖 `src/`（含 `src/SARibbonBar/CMakeLists.txt` 的源文件列表），再裁掉 `src/SARibbonBar/3rdparty/`。
3. 重放「本地补丁」表；已被上游合入的条目删除，并同步删掉清单里的 `patch` 行（跑 `--gen`）。
4. 回归：`ps_workbench_browser`、`ps_architecture` 全绿。

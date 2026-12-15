# Scintilla vendoring 说明

上游：<https://www.scintilla.org/>（HPND，见 `LICENSE`）。

## 基线

- 基线版本：`5.6.9`（站点 2026-11-02；上游包 `scintilla569.zip`）。
- 来源：官方站 GET 被 CDN 拦截，实际经 SourceForge 镜像节点断点续传取得；与官方 HEAD 的 `content-length=1904549` 一致，前后两段前 64KB 的 MD5 相同，`unzip -t` 全绿。
- Lexilla 是独立版本线（见 `../lexilla/VENDOR.md`），不随 Scintilla 版本号走。

## 纳入范围（裁剪）

- `include/`：Scintilla 公共头（`Scintilla.h` / `ILexer.h` / `ScintillaMessages.h` 等），原样。
- `src/`：核心 33 个 `.cxx` + 全部 `.h`，原样。
- `qt/ScintillaEditBase/`：`PlatQt` / `ScintillaQt` / `ScintillaEditBase` 及 `.pro`，与上游逐字节一致。

未纳入：上游 `gtk/` / `cocoa/` / `win32/` / `test/` / `doc/` / `scripts/` / `bin/` / `call/`，以及需要 `WidgetGen.py` 生成的 `ScintillaEdit/`（本产品直接用 `ScintillaEditBase` 的 `send()` 消息接口）。

## 本地补丁

本仓约定：vendored 源码逐字节保持上游内容，补丁以旁路文件实现，不改上游源码。

- **QTextCodec 兼容**：Qt6 把 `QTextCodec` 移入可选模块 `Qt6Core5Compat`，本仓未引入。Scintilla Qt 端口仅在非 UTF-8 文档分支用它（本仓文档统一 UTF-8，属死代码）。`compat/QTextCodec` 提供最小同名实现（`QString::fromUtf8` / `toUtf8`），编译时将 `compat/` 置于 include 路径最前，上游源码不改一字。

## 本地文件（上游没有，清单记为 local）

- `CMakeLists.txt`：嵌入本仓构建的版本（CMake 静态库 + Qt6 链接 + compat include 路径）。
- `LICENSE`：上游根名为 `License.txt`，本仓统一改名 `LICENSE`（内容逐字节一致，见文首）。
- `compat/QTextCodec`：QTextCodec 兼容旁路头文件。
- `VENDOR.md`、`vendor.sha256`：本说明与校验清单。

## C++ 标准

上游 makefile 标 `--std=c++17`（`ScintillaEditBase.pro` 为 `c++1z`）。已实测核心 + Qt 端口全部源码在 `g++ -std=c++17` 下 `-fsyntax-only` 通过。

## 基线自检

清单 `vendor.sha256` 由 `--gen` 生成，勿手改：

```bash
tools/ci/check-3rdparty-vendoring.py --lib scintilla           # 离线，只算本地哈希
tools/ci/check-3rdparty-vendoring.py --lib scintilla --gen     # 取 5.6.9 发行包，重算清单
```

失败条件：与基线不同且未登记、新增文件未登记、补丁被上游内容覆盖、清单与本文基线不一致。校验在 `tools/ci/preflightcheck.py` 的 vendoring 段与 CI 的 `vendoring` workflow（matrix 含 scintilla）两处跑。

## 升级步骤

1. 改本文基线版本号，用新发行包的 `include/` / `src/` / `qt/ScintillaEditBase/` 覆盖同名目录。
2. 重放 `compat/QTextCodec` 旁路，确认上游源码零改动。
3. 跑 `--lib scintilla --gen` 重算清单，连跑两次确认幂等。
4. 同步 `CMakeLists.txt` / `THIRD_PARTY_NOTICES.md` 的版本号，编译与回归全绿后再提交。
5. 升级单独开卡，不与功能改动混在一个 PR。

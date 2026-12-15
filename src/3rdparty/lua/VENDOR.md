# lua vendoring 说明

上游发行包：<https://www.lua.org/ftp/>（MIT，见 `README-upstream.md` 的版权声明）。

## 基线

- 基线版本：`5.5.1`（官方发行包 `lua-5.5.1.tar.gz`，README 记 released 24 Jul 2026）
- 认源口径：一律以 lua.org 发行包为准。GitHub `lua/lua` 的 tag 与发行包并不等价（v5.4.4 tag 缺 `luac.c`），不作为比对基准。

## 与本仓的差异

- `src/`：63 个文件按相对路径与发行包 `lua-5.5.1/src/` 逐字节一致，**零本地补丁**。
- 裁剪：发行包的 `doc/`、根 `Makefile`、根 `README` 不收。
- `src/Makefile`：**未入库**。`src/.gitignore` 有一条全树 `Makefile` 规则把它吃掉了，上游那一份只用于 `make` 构建，本仓走 CMake，不参与编译；门禁按 `git ls-files` 取文件集合，因此它不在清单内，本地存在也不影响判定。
- 本地文件（`vendor.sha256` 里的 `local` 行，均在上表登记）：
  - `CMakeLists.txt`：嵌入本仓构建的版本（`file(GLOB)` 收 `*.c`、排除 `lua.c|luac.c`、Linux 加 `LUA_USE_LINUX`、MSVC `/W0`）
  - `README.md`：本仓使用说明（来源、1:1 口径、升级与自检命令）
  - `README-upstream.md`：官方根 `README` 原样另存（路径与上游不同，故记为 local）

## 基线自检

清单 `vendor.sha256` 由 `--gen` 生成，勿手改：

```bash
tools/ci/check-3rdparty-vendoring.py --lib lua           # 离线，只算本地哈希
tools/ci/check-3rdparty-vendoring.py --lib lua --gen     # 联网取 lua.org 发行包，重算清单
```

失败条件：与基线不同且未登记、新增文件未登记、补丁被上游内容覆盖、清单与本文基线不一致。

校验在两个地方跑：`tools/ci/preflightcheck.py` 的「2b)」段（仅当本目录或脚本本身有改动时触发），以及 CI 的 `vendoring` workflow。

## 升级步骤

1. 改本节顶部的基线版本，跑 `--lib lua --gen` 重算清单。
2. 用发行包 `src/` 覆盖 `src/`，补收此前裁剪的构建必需文件（如 `lua.hpp`、`src/Makefile`）。
3. 同步 `README.md`、`CMakeLists.txt` 首行注释里的版本号。
4. 编译与回归：`ps_test_lua_engine`、`ps_test_lua_script_library`、`ps_test_marker_engine`、`ps_test_transform*` 全绿。
5. `--gen` 连跑两次确认幂等，再提交。

## 维护约定

- lua 源码不接受无登记的手改：内容与发行包不同就必须在本文留行，门禁会拦。
- 升级 lua 单独开卡，不与功能改动混在一个 PR。

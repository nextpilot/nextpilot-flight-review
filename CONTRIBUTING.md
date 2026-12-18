# 参与开发

## 环境

不要手装 Qt / Rust / Ninja 到系统里。用受管环境：

```bash
tools/setup/ubunt.sh install      # Linux/macOS；Windows 用 tools\setup\windows.bat install
tools/setup/ubunt.sh check        # 体检；缺件按提示补
```

装完新开终端（或 source `~/.ps-deps/env.sh`），再 `cmake --preset default`。
版本只在 `toolchain.json` / `versions.env` / `src/plotscope/dataengine/common/model/kernel/rust-toolchain.toml` 里，
不要写死在脚本或 workflow 里。

## 一件事一张卡

- 一个 issue 对应一个 PR，不把多件事塞进一张卡
- 分支名 `type/short-name`（`feat/` `fix/` `chore/` `docs/` `ci/`）
- 提交信息用 Conventional Commits，正文带 `Refs: #IKxxxxx`
- 合并用 rebase（不 squash）；合并前同一 PR 的多条提交先压成一条
- 卡片在合并后由作者回填完成记录并显式关单，不靠 `Closes #`

## 推送前

```bash
python3 tools/ci/preflightcheck.py --stage push   # 推前：格式、脚本、workflow、mypy、许可台账
python3 tools/ci/preflightcheck.py --stage ci    # 全量：双构建 + ctest + clang-tidy 增量
```

Windows PowerShell 下把 `python3` 换成 `py`（或 `python`）。

`pre-push` hook 会自动跑 `--stage push`；`SKIP_PREFLIGHT=1` 只用于删除分支这类不碰代码的操作。

## 改动面约定

- `src/3rdparty/**` 是 vendored 上游代码：改它必须登记进该库的 `VENDOR.md` 并跑
  `tools/ci/check-3rdparty-vendoring.py --lib <lib> --gen`，否则 CI 的 vendoring 门禁会红
- 打包脚本改动会在 PR 上跑 `pack-dryrun`（Linux 干跑）；三平台回归推
  `*-workflow-packaging` 分支跑 `pack-release`
- 新增第三方组件：更新 `THIRD_PARTY_NOTICES.md` 并把许可文本放进 `licenses/`

## 文档

- 面向用户的使用说明在 `docs/manual/`
- 面向开发者的构建/打包/门禁在 `docs/develop/`
- 架构与设计约束见 `docs/design/architecture.md`；VSCode 命名对位见 `docs/design/vscode-alignment.md`

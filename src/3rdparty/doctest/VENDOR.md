# doctest vendoring 说明

上游：<https://github.com/doctest/doctest>（MIT，见 `LICENSE.txt`）。

## 基线

- 基线版本：`2.4.11`
- 认源口径：GitHub release tag `v2.4.11` 的源码 tarball（`codeload`），只取单头文件与许可证。

## 与本仓的差异

- `doctest/doctest.h`、`LICENSE.txt`：与上游 tag 逐字节一致，零本地补丁。
- `VENDOR.md`：本仓登记文件（local）。
- 仅测试目标使用，不进入产品分发；不新增 CMake 库目标。

## 基线自检

清单 `vendor.sha256` 由 `--gen` 生成，勿手改：

```bash
tools/ci/check-3rdparty-vendoring.py --lib doctest
tools/ci/check-3rdparty-vendoring.py --lib doctest --gen
```

## 升级步骤

1. 改本节基线版本，替换 `doctest/doctest.h` 与 `LICENSE.txt`。
2. 跑 `--lib doctest --gen`，确认清单幂等。
3. 编译并跑 `ps_instantiation`。

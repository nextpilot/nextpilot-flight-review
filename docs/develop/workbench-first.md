# 工作台优先：先只有工作台，再逐个接扩展

产品默认是**工作台**。业务扩展（`application/modules/*`、`toolbox/*`、`toolbox/**` 下的解析器）目录原位保留，但默认不进构建、不进测试。

## 开关

`PS_WORKBENCH_ONLY`（`src/CMakeLists.txt`，默认 `ON`）：

- `ON`：跳过 `application/modules/*`、`toolbox/*` 子目录。装配层把 `PS_PRODUCT_MODULES` 清空，于是
  `plotscope-gui` = `ps_app` + `ps_gui` + `ps_gui_theme` + `ps_widgets` + libs（`ps_gui` 自身只链 libs + Qt，
  不链 `ps_assembly`）；CLI `plotscope` 的业务链接清单（`_ps_cli_product_targets`）同步清空，不再出现
  `-lps_module_*`；`application/tools`（bench，显式链全部模块）随业务一起不进构建；业务测试不注册。
- `OFF`：恢复全量装配，用于验证接入后的整体。

```bash
cmake -S . -B build-shell -DPS_WORKBENCH_ONLY=ON     # 工作台
cmake -S . -B build-full  -DPS_WORKBENCH_ONLY=OFF    # 全量
```

`PS_DISABLE_MODULE`（`src/workbench/services/assembly/CMakeLists.txt`）保留，用于全量模式下做逐模块反证。

## 工作台守卫

`tools/ci/check-workbench-guard.py` 已挂进 `preflightcheck.py`（push 阶段也跑）。四条判据：

1. 整个 `src/application/gui`（`shell/` + `parts/` + `views/` + 任何新增子目录，只扫 `*.cpp`/`*.h`）不 include 业务头；
2. 同上范围无业务模块 id 字面量，**无白名单**——"恢复现场"改由组合根注入的 `setWorkspaceDataRestorer` 执行；
3. `ps_gui` 链接清单无 `ps_module_*` / `ps_toolbox_*` / `ps_parser_*` / `ps_assembly` / `ps_app`；
4. 工作台内无业务 op 分派表。

## 与主 CI 的关系（口径）

`PS_WORKBENCH_ONLY` 默认 `ON`，现有主 CI（`build-test.yml`）**不改**：它跟着默认值走，configure 不传该开关，
于是主 CI 从 M5 起也按工作台构建、跑工作台测试。代价是业务回归测试（31 个目标）在 CI 上暂停——这是有意接受的，
不是遗漏：它们随扩展逐个接回来时按下面第 3 步恢复，恢复一个绿一个。

- 工作台模式的权威校验在 `shell-only` workflow（configure 断言 + build + ctest + 工作台守卫）。
- 全量校验要么本地显式 `-DPS_WORKBENCH_ONLY=OFF` 手工跑，要么等扩展接回后由主 CI 自然覆盖。

## 接入一个扩展

一次只接一个，接完跑绿再下一个：

1. 该模块目录从 `src/CMakeLists.txt` 的跳过段挪到 `if(PS_WORKBENCH_ONLY)` 之外（或给该模块单独开关）；
2. `src/workbench/services/assembly/CMakeLists.txt` 把该 target 加回 `PS_PRODUCT_MODULES`；
3. `tests/CMakeLists.txt` 去掉该模块测试块外层的 `if(NOT PS_WORKBENCH_ONLY)`；
4. `python3 tools/ci/check-workbench-guard.py` + `preflightcheck.py` + 该模块测试 + 工作台测试；
5. 文档本页登记状态。

## 状态

| 顺序 | 扩展                       | 状态               |
| ---- | -------------------------- | ------------------ |
| —    | 工作台（gui/parts + libs） | 默认构建，守卫已挂 |
| 1    | data                       | 待接入             |
| 2    | plot                       | 待接入             |
| 3    | script                     | 待接入             |
| 4    | protocol                   | 待接入             |
| 5    | analysis                   | 待接入             |
| 6    | settings                   | 待接入             |
| 7    | report                     | 待接入             |
| 8    | workspace                  | 待接入             |
| —    | toolbox / 解析器           | 待接入             |

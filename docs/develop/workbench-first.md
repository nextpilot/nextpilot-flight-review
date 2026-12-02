# minimal 工作台

当前 GUI 产品只有 `plotscope-minimal`。它自带工作台壳、设置、文件资源管理器、编辑器、命令面板与内置贡献；业务扩展默认不进产品。

## 构建

```bash
cmake -S . -B build-minimal -G Ninja \
  -DPS_WORKBENCH_ONLY=ON -DPS_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-minimal --target plotscope-minimal plotscope-minimal-cli
```

产物：

- `build-minimal/src/minimal/code/plotscope-minimal`
- `build-minimal/src/minimal/code/plotscope-minimal-cli`

## 构建边界

`PS_WORKBENCH_ONLY` 默认 `ON`：

- 编译 `src/minimal/{base,platform,workbench,code}`。
- 编译 `src/contrib/examples/hello` 示例扩展库。
- 跳过 `src/contrib` 其余业务模块与 `src/toolbox`；目录保留，代码不编译、测试不注册。
- 不再有 `src/product`、`plotscope-gui` 或 `PS_WORKBENCH_ONLY=OFF` 全量产品路径。

壳内建功能在 `src/minimal/workbench/contrib`：`files`、`settings`、`quickaccess`、`keybindings`、`output`、`diagnostics`。外部扩展走 `--extensions-dir` 的 `package.json` 扫描与 native 加载，不改壳。

## 守卫

`tools/ci/check-workbench-guard.py` 挂在 `preflightcheck.py`，检查：

1. `src/minimal` 不 include 业务扩展头；
2. 工作台内无业务模块 id 字面量；
3. `ps_gui` 与 `plotscope-minimal` 的链接闭包无 `ps_contrib_*`、`ps_toolbox_*`、`ps_parser_*`；
4. 工作台内无业务 op 分派表。

## 接回一个扩展

一次只接一个，接完跑绿再下一个：

1. 从 `src/CMakeLists.txt` 的跳过段移出该模块目录；
2. 把 target 接入产品组合根或扩展 catalog；
3. 去掉测试块外层的 `if(NOT PS_WORKBENCH_ONLY)`；
4. 跑 `preflightcheck.py`、该模块测试、工作台测试与 `plotscope-minimal --smoke`。

旧 `src/contrib` / `src/toolbox` 代码若依赖已删除的 `src/product` 头文件，先按当前 `src/minimal` 契约改造，不恢复旧装配层。

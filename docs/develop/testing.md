# 测试

首次搭建环境：

```bash
python3 tools/setup/setup.py check
python3 tools/setup/setup.py install
```

跑完新开终端即可；未跑脚本时手工设置 `PS_QT_DIR` 与 `LD_LIBRARY_PATH`。

## 运行

```bash
cmake -S . -B build-minimal -G Ninja \
  -DPS_WORKBENCH_ONLY=ON -DPS_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-minimal -j"${PS_JOBS:-$(nproc)}"
QT_QPA_PLATFORM=offscreen ctest --test-dir build-minimal --output-on-failure
```

只跑一组：

```bash
QT_QPA_PLATFORM=offscreen ctest --test-dir build-minimal -R 'workbench|settings|instantiation' --output-on-failure
```

日常迭代可以 `-DPS_BUILD_TESTS=OFF` 只编产品；验收前改回 `ON` 增量重编。

## 当前测试面

| 类型           | 目标                                                                                  | 说明                                                              |
| -------------- | ------------------------------------------------------------------------------------- | ----------------------------------------------------------------- |
| 基础机制       | `ps_test_actions` / `ps_test_command` / `ps_test_contribution_parser`                 | 命令、动作、贡献解析                                              |
| DI             | `ps_test_instantiation`                                                               | doctest；注册、typeTag、owner 撤销、child 回退、descriptor 所有权 |
| platform 服务  | `ps_test_platform_services` / `ps_test_theme_service`                                 | workspace/environment/notification/dialogs/telemetry 与主题       |
| 编辑器         | `ps_test_editor_part` / `ps_test_text_editor`                                         | 编辑器部件与文本编辑                                              |
| 工作台         | `ps_test_workbench_startup` / `ps_test_workbench_extensions` / `ps_minimal_workbench` | 启动、扩展注册、内置贡献、Settings 落盘                           |
| 文件资源管理器 | `ps_file_explorer`                                                                    | 视图、文件打开、多视图同步                                        |
| GUI 行为       | `ps_test_settings_qtest`                                                              | QTest：活动栏齿轮 → 命令面板 → Settings 页签                      |
| 冒烟           | `plotscope-minimal_smoke`                                                             | `--smoke`：`warnings=0 criticals=0 rc=0`                          |
| CLI            | `plotscope-minimal-cli_version` / `_help`                                             | 版本与帮助                                                        |

覆盖度：

| 范围                | 当前状态 | 入口                                                            |
| ------------------- | -------- | --------------------------------------------------------------- |
| 基础机制            | 必跑     | `ps_test_actions` / `ps_test_command` / `ps_test_instantiation` |
| 工作台启动          | 必跑     | `ps_test_workbench_startup` / `ps_test_workbench_extensions`    |
| Settings            | 必跑     | `ps_test_settings_qtest` / `ps_minimal_workbench`               |
| 文件资源管理器      | 必跑     | `ps_file_explorer`                                              |
| 端到端冒烟          | 必跑     | `plotscope-minimal --smoke`                                     |
| 旧完整产品 GUI 契约 | 暂停     | `tests/test_gui.cpp`、`tests/test_architecture.cpp`             |
| UI 自动化驱动       | 暂停     | `tests/ui_driver.cpp`，用于目检与场景复现                       |

暂停项不在 `PS_WORKBENCH_ONLY=ON` 下构建，业务扩展接回后再逐个恢复，不能作为当前必跑用例。

## 新增测试

- 加到 `tests/CMakeLists.txt`；只链当前 minimal 的机制库，不链已跳过业务模块。
- Qt Widgets 测试需要 `QApplication`；headless 测试不链 Widgets。
- 格式夹具放 `tests/fixture/`，不提交大日志。
- 新增 doctest 目标复用 `ps_test_main`，用 `ps_doctest_discover_tests` 注册用例。

## 断言框架

现有测试以各文件自定义 `CHECK` 为主，CTest 入口不变。doctest 只用于 `tests/test_instantiation.cpp`，依赖 vendored `src/3rdparty/doctest`（v2.4.11，MIT，许可证见 `licenses/MIT-doctest.txt`）。QTest 只用于 Settings 入口的 `tests/test_settings_qtest.cpp`。

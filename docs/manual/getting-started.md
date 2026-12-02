# 快速开始

## 启动

当前 GUI 产品是 `plotscope-minimal`。源码构建：

```bash
cmake -S . -B build-minimal -G Ninja -DPS_WORKBENCH_ONLY=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-minimal --target plotscope-minimal
./build-minimal/src/minimal/code/plotscope-minimal
```

可选参数：

```bash
plotscope-minimal --folder <目录>          # 启动时打开工作区目录
plotscope-minimal --extensions-dir <目录>  # 扫描外部扩展
plotscope-minimal --list-extensions        # 列出扫描/校验/加载结果
plotscope-minimal --contributions          # 打印视图/编辑器声明与 owner
plotscope-minimal --smoke                  # 无扩展冒烟，输出 warnings/criticals/rc
```

## 当前能力

- 文件资源管理器：打开文件、文本编辑、保存。
- 命令面板：`Ctrl+Shift+P` 命令、`Ctrl+P` 快速打开。
- Settings：活动栏齿轮或 `workbench.action.openSettings`，配置落盘到应用配置目录。
- 状态栏、输出、诊断面板与内置贡献。
- 外部扩展：按 `package.json` 扫描并登记 native 扩展。

数据加载、绘图、协议、分析、报告与工具箱等业务扩展默认未接回，相关旧手册内容不适用于当前 minimal 工作台。

## CLI

`plotscope-minimal-cli` 是 headless 入口：

```bash
plotscope-minimal-cli --help
plotscope-minimal-cli --version
plotscope-minimal-cli --list-extensions --extensions-dir <目录>
plotscope-minimal-cli --status
```

## 设置

`plotscope-minimal` 使用 `QStandardPaths::AppConfigLocation/settings.json`，保存窗口、布局与 UI 配置；退出时写入，下次启动恢复。

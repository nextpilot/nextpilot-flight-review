# 快速开始

## 启动

当前 GUI 可执行文件是 `plotscope-minimal`。已拿到构建产物或安装包时直接运行；源码构建见开发文档。

```bash
plotscope-minimal --folder <目录>          # 启动时加载工作区目录
plotscope-minimal --extensions-dir <目录>  # 扫描外部扩展
plotscope-minimal --list-extensions        # 列出扫描/校验/加载结果
plotscope-minimal --contributions          # 打印视图/编辑器声明与 owner
plotscope-minimal --smoke                  # 无扩展冒烟，输出 warnings/criticals/rc
```

不带参数时打开空工作台；用 `--folder` 可以直接进入一个目录。

## 界面

- 顶部是 Ribbon 页签：开始、文件、视图。
- 左侧是 Activity Bar 与侧栏；`Ctrl+B` 显示或隐藏左栏，`Ctrl+Alt+B` 显示或隐藏辅助栏。
- 中央是编辑器页签；`Ctrl+Tab` 切换，`Ctrl+W` 关闭，`Ctrl+\` 拆分编辑器组。
- 底部是输出、诊断等面板；`Ctrl+J` 显示或隐藏。
- 底部状态栏显示当前工作台状态。

## 文件与编辑

在文件资源管理器里点文件即可打开。内置文本编辑器只做查看、修改和保存，不提供补全、符号跳转、代码折叠或 LSP。

`Ctrl+S` 保存当前编辑器。保存失败时错误会写入输出面板和日志。

## 命令面板

- `Ctrl+Shift+P`：命令面板，输入命令名执行。
- `Ctrl+P`：快速切换，按名称打开文件或已打开的编辑器。

## 设置

点 Ribbon「文件 → 设置」，或按 `Ctrl+,`，会打开 Settings 编辑器页签。设置写进 `QStandardPaths::AppConfigLocation/settings.json`，退出时落盘，下次启动恢复。

「文件 → 导出设置」可导出 JSON 存档；「文件 → 恢复已保存的布局」重放上次保存的布局。

## 布局

「文件 → 保存布局」保存当前窗口、面板和编辑器布局，「恢复已保存的布局」重新应用。布局属于本机运行态，不随工作区目录走。

## 命令行

`plotscope-minimal-cli` 是 headless 入口：

```bash
plotscope-minimal-cli --help
plotscope-minimal-cli --version
plotscope-minimal-cli --list-extensions --extensions-dir <目录>
plotscope-minimal-cli --status
```

## 当前不包含

数据加载、绘图、协议编辑、分析、报告、Lua 脚本工作区和 `.psl` / `.psw` 工作区文件尚未接回当前构建。旧版手册里的格式、绘图、变换和脚本章节已删除，避免把未实现的功能写成现有能力。

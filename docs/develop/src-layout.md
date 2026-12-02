# src 目录

当前物理布局按 VSCode 的 `base / platform / workbench / code` 分层，产品根只有 `src/minimal`。VSCode 参考基线固定为 tag `1.148.0`；宿主是 Qt/C++，不引入 Node / Electron。

```text
src/
├── readme.md          人类阅读入口：目录、扩展类别、当前状态
├── minimal/           通用最小工作台（可独立发布）
│   ├── base/          通用基础设施
│   ├── platform/      平台服务（commands/configuration/instantiation/workspace/…）
│   ├── workbench/
│   │   ├── browser/   Workbench、Parts、Layout
│   │   ├── common/    跨层契约与接口
│   │   ├── contrib/   内建功能（files/settings/quickaccess/…）
│   │   └── services/  工作台服务（editor/extensions/statusbar/theme/…）
│   └── code/
│       ├── electron-browser/workbench/gui_main.cpp
│       └── node/cli_main.cpp
├── contrib/           Workbench Contribution；当前只编 scripting 与 examples/hello
├── toolbox/           官方内置 Extension（legacy，当前不进构建）
├── plugin/            第三方 Extension（规划，尚未建立）
└── 3rdparty/          vendored 第三方源码
```

## 对位

| VSCode                               | 本仓库                                        |
| ------------------------------------ | --------------------------------------------- |
| `vs/base`                            | `src/minimal/base`                            |
| `vs/platform`                        | `src/minimal/platform`                        |
| `vs/workbench`                       | `src/minimal/workbench`                       |
| `vs/workbench/contrib`               | `src/minimal/workbench/contrib`               |
| `vs/code/electron-browser/workbench` | `src/minimal/code/electron-browser/workbench` |
| `vs/code/node`                       | `src/minimal/code/node`                       |

`src/contrib` 是 Workbench Contribution 层；当前只编 `scripting` 与 `examples/hello`，其余包跳过构建。`src/toolbox` 是官方内置 Extension 的 legacy 源码，当前不进构建、禁止新增代码；`src/plugin` 是第三方 Extension 的规划目录，尚未建立。接回时按各自 `AGENTS.md` 的契约逐个恢复。

## 产物

| 目标 | 路径                                                   |
| ---- | ------------------------------------------------------ |
| GUI  | `build-minimal/src/minimal/code/plotscope-minimal`     |
| CLI  | `build-minimal/src/minimal/code/plotscope-minimal-cli` |
| 测试 | `build-minimal/tests/ps_test_*`                        |

`src/product`、`plotscope-gui` 等旧装配层已删除；当前 GUI 入口是 `plotscope-minimal` 与复用同一入口的 `plotscope`。

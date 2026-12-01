# src 目录按 VSCode 架构重排（方案稿）

> 状态：方案，待 owner 决策（标注「待决策」的 4 条）。
> 2026-12-01 实施调整：最小工作台入口落在 `src/minimal/code/`，顶层 `src/code/` 已删除；
> 本文将 `src/code` 作为当时的迁移目标描述，不再代表当前物理布局。
> 目标：让 `src/` 的层级与命名能被"看过 VSCode 源码的人"一眼认出来；无法对齐的地方显式标注，不自造等价物。

## 1. 术语先对齐

| 我们原来的说法    | VSCode 正名                        | 说明                                                                                                                                                                                                                      |
| ----------------- | ---------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 空工作台 / 工作台 | **Workbench**（工作台）            | VSCode `src/vs/workbench/`；装配入口 `workbench.ts`（`vs/code/electron-browser/workbench/workbench.ts`）。`shell` 在 VSCode/Electron 里指系统 API（`shell.openExternal`），与界面骨架无关，本仓库不再使用"工作台"这个词。 |
| 工作台模式        | **bare workbench**（空工作台）     | 只有 parts + 装配，无 contrib。开关建议由 `PS_WORKBENCH_ONLY` 改为 `PS_WORKBENCH_ONLY`（待决策 D5）。                                                                                                                     |
| 组合根            | **entry point / composition root** | GUI 入口对位 `vs/code/electron-browser/workbench/workbench.ts`；CLI 入口对位 `vs/code/node/cli.ts`。两者都应落在 `vs/code` 这一层、彼此平级。                                                                             |
| 模块              | **contrib**（内建功能）            | VSCode 的 `workbench/contrib/*`，随产品编译，不是可安装扩展。                                                                                                                                                             |
| 工具箱            | **contrib/toolbox**                | VSCode 无"toolbox"概念，按 contrib 处理（待决策 D2）。                                                                                                                                                                    |

## 2. VSCode 的五层（作为标尺）

```text
src/vs/
├── base/        通用基础设施：无服务依赖（事件、生命周期、异步、URI、平台判断）
├── platform/    平台服务：每个服务一个目录（commands/configuration/storage/files/instantiation/…）
├── editor/      编辑器内核（Monaco），可被 workbench 与 code 共用
├── workbench/   工作台
│   ├── browser/parts/    六个 Part（titlebar/activitybar/sidebar/panel/editor/statusbar）
│   ├── browser/          workbench 装配（workbench.ts）、layout、grid
│   ├── contrib/          内建功能（files/search/debug/markers/terminal/…）
│   ├── services/         工作台服务（host/editor/views/statusbar/theme/…）
│   └── common/           跨层契约与接口
└── code/        应用外壳与入口（electron-main / workbench 启动 / node cli）
```

## 3. 目标结构（本仓库）

```text
src/
├── base/                          ← 现 libs/foundation、libs/instantiation
├── platform/                      ← 现 libs/command、libs/intent、libs/context、libs/registry、libs/uischema、libs/widget
│   └── …（+ 领域能力服务，见 D1）
├── workbench/
│   ├── common/                    ← 现 libs/workbench（服务接口契约层）
│   ├── browser/
│   │   ├── parts/                 ← 现 application/gui/parts
│   │   ├── parts/views/           ← 现 application/gui/views
│   │   ├── theme/ actions/ resources/  ← 现 application/gui/{theme,actions,resources}
│   │   ├── assembly/              ← 现 workbench/services/assembly（装配积木，无 main）
│   │   └── workbench.cpp/.h       ← 现 application/gui/shell（MainWindow/ViewsService/命令装配）
│   ├── services/
│   │   └── host/                  ← 现 application/host
│   └── contrib/
│       ├── data/ plot/ script/ protocol/ analysis/ settings/ report/ workspace/
│       │                          ← 现 application/modules/*
│       └── toolbox/{common,autopilot,automotive,gnss,robotics}
│                                  ← 现 toolbox/*（待决策 D2）
└── code/                          ← 现 application/app
    ├── electron-browser/workbench/workbench_main.cpp   ← 现 workbench/services/assembly/gui_main.cpp
    ├── node/cli_main.cpp                               ← 现 application/app/cli/cli_main.cpp
    └── bare/bare_main.cpp                              ← 现 application/bare
```

三个可执行目标（`plotscope` CLI、`plotscope-gui`、`bare`）都落在 `src/code/`，彼此平级。

## 4. 逐项映射

| 现路径                                                                     | 目标路径                                                 | VSCode 对位                                       | 状态                                |
| -------------------------------------------------------------------------- | -------------------------------------------------------- | ------------------------------------------------- | ----------------------------------- |
| `src/application/gui/parts`                                                | `src/workbench/browser/parts`                            | `vs/workbench/browser/parts`                      | ✅ 可直接对齐                       |
| `src/application/gui/views`                                                | `src/workbench/browser/parts/views`                      | `parts/views`                                     | ✅                                  |
| `src/application/gui/shell`                                                | `src/workbench/browser/`（装配类）                       | `vs/workbench/browser/workbench.ts`               | ✅（类名 `MainWindow` 保留，见 D6） |
| `src/application/gui/theme`                                                | `src/workbench/browser/theme`                            | `vs/workbench/browser/parts/theme`（近似）        | ⚠️ 近似                             |
| `src/application/gui/actions`                                              | `src/workbench/browser/actions`                          | `vs/workbench/browser/actions`                    | ✅                                  |
| `src/workbench/services/assembly`                                          | `src/workbench/services/assembly`                        | `workbench.ts` 的装配段                           | ✅                                  |
| `src/application/host`                                                     | `src/workbench/services/host`                            | `vs/workbench/services/*`                         | ✅                                  |
| `src/application/modules/*`                                                | `src/workbench/contrib/*`                                | `vs/workbench/contrib/*`                          | ✅                                  |
| `src/application/app`                                                      | `src/code`                                               | `vs/code`                                         | ✅                                  |
| `src/application/bare`                                                     | `src/code/bare`                                          | 无直接对位（测试入口）                            | ⚠️                                  |
| `src/application/gui_main.cpp`（现 `assembly/gui_main.cpp`）               | `src/code/electron-browser/workbench/workbench_main.cpp` | `vs/code/electron-browser/workbench/workbench.ts` | ✅                                  |
| `src/application/app/cli/cli_main.cpp`                                     | `src/code/node/cli_main.cpp`                             | `vs/code/node/cli.ts`                             | ✅                                  |
| `src/libs/foundation`、`instantiation`                                     | `src/base`                                               | `vs/base`                                         | ✅                                  |
| `src/libs/command`、`intent`、`context`、`registry`、`uischema`、`widget`  | `src/platform/…`                                         | `vs/platform/…`                                   | ✅                                  |
| `src/libs/workbench`                                                       | `src/workbench/common`                                   | `vs/workbench/common`                             | ✅                                  |
| `src/libs/dataset`、`recording`、`parser`、`protocol`、`arrow`、`fastplot` | 见 D1                                                    | **无对位**                                        | 已决：归 `platform/dataset/kernel`  |
| `src/toolbox/*`                                                            | 见 D2                                                    | VSCode 的 `extensions/`（在 `src` 之外）          | 待决策                              |
| `src/contrib/data/common/dataset/kernel/`（Rust）                          | 见 D3                                                    | **无对位**                                        | 已决：归 `platform/dataset/kernel`  |
| `src/3rdparty`                                                             | 见 D4                                                    | VSCode 用 `node_modules` / `build/`               | 待决策                              |
| `src/application/tools`                                                    | `src/workbench/contrib/tools`                            | 无对位                                            | ⚠️                                  |

## 5. 待决策项（附我的推荐）

**D1 领域内核（dataset / recording / parser / protocol / arrow / fastplot）放哪？**
VSCode 没有"领域数据 + 绘图内核"这一层；它的 `vs/editor` 是可复用内核层，可类比但语义不同（Monaco 是文本编辑器）。

- 推荐 A：`src/platform/{dataset,recording,parser,protocol,chart}`（chart = fastplot + arrow）。理由：它们是被多个 contrib 共用的**能力服务**，走接口消费，符合 `platform` 的"服务层"语义；不新增层名。
- 备选 B：单开 `src/plotcore/` 并标 ⚠️ 无对位。缺点：新层名，违反"不自造名词"。

**D2 `toolbox/*` 放哪？**

- 推荐：`src/workbench/contrib/toolbox/{common,autopilot,automotive,gnss,robotics}`。理由：它们是随产品编译的内建功能，不是可安装扩展；VSCode 的 `extensions/` 是独立安装单元，我们还没到那一步。

**D3 Rust `kernel/` 放哪？（已决：`platform/dataset/kernel`）**

- 推荐：移到仓库根 `kernel/`（与 `src/` 平级）。理由：独立语言栈、独立构建产物（`libps_kernel`），不属于 `src/vs` 那套 C++/Qt 编译单元；放根级更接近 VSCode 把非 TS 产物（`build/`、原生模块）放仓库根的做法。

**D4 `src/3rdparty` 是否移出 `src/`？**

- 推荐：移到根 `3rdparty/`（与 `src/` 平级）。理由：vendored 源码不是我们的架构层，留在 `src/` 会让"目录即架构"的读法失真。

**D5 开关改名 `PS_WORKBENCH_ONLY` → `PS_WORKBENCH_ONLY`？**

- 推荐：改。牵动 `src/CMakeLists.txt`、`assembly`、`app`、`tests/CMakeLists.txt`、`tools/ci/check-workbench-guard.py`、`preflightcheck.py`、`.github/workflows/workbench-only.yml`、文档共约 20 处，单独立一笔提交。

**D6 装配类 `MainWindow` 是否改名 `Workbench`？**

- 现状：`MainWindow` 是 `SARibbonMainWindow` 子类，承担 workbench 装配（对位 VSCode `Workbench` 类）。
- 推荐：**暂不改**。`libs/workbench` 已有命名空间 `nextpilot::plotscope::workbench`，再引入同名类会造成阅读歧义；先保留 `MainWindow` 并在对位表标 ⚠️，等 `libs/workbench` 归位到 `workbench/common` 后再评估。

## 6. 迁移分笔（每笔独立可编译、可回归）

1. **入口对称**：`assembly/gui_main.cpp` → `code/electron-browser/workbench/workbench_main.cpp`；`plotscope-gui` target 移入 `src/application/app`（后续随目录成为 `src/code/CMakeLists.txt`）。`assembly` 从此无 `main`。
2. **application 层重排**：`gui` → `workbench/browser`、`modules` → `workbench/contrib`、`host` → `workbench/services/host`、`app` → `code`、`bare` → `code/bare`、`tools` → `contrib/tools`。
3. **libs 归层**：`foundation/instantiation` → `base`；`command/intent/context/registry/uischema/widget` → `platform`；`workbench`（接口） → `workbench/common`；D1 决策落地。
4. **出 src / 改名**：D3、D4 落地；D5 开关改名；文档（`docs/develop/layers.md`、各 `AGENTS.md`、`vscode-alignment.md`）同步。

每笔都要求：`preflightcheck.py --stage push` FAIL=0、工作台（bare workbench）ctest 全绿、全量 `plotscope` + `plotscope-gui` 编译通过。

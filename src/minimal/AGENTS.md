# AGENTS.md · src/minimal

`src/minimal` 是参考 VSCode `1.148.0` 的**通用最小工作台**，不是 PlotScope 产品。它只做工作台：区域、页签、命令、通知、设置宿主、编辑器宿主，可独立发布并复用于其他应用。

## 铁律：严禁自创，全面对齐 VSCode

基准：`microsoft/vscode` tag `1.148.0`（commit `661626d0`）。路径按 `vs/...` 原路径写，不按 `main` 对齐。

### 要求（全部必须满足）

`src/minimal` 中不存在 VSCode 没有的东西：基准里没有的即自创，默认禁止。豁免的唯一正当理由是**客观上无法绝对 1:1**（基准有对位物但 C++/Qt 承载做不到，或基准无对应机制而本仓不可缺）；不得以"实现成本""更简洁""owner 同意"等作为豁免理由——同意不是豁免的授权来源，owner 只核实"是否真的无法 1:1"这一事实。基准是唯一裁决依据，把「这样写对不对」变成对着基准原文可核对的客观判断，不留给每个实施者自行裁量；1:1 是硬约束，不是可权衡的偏好。以下六组全部必须满足。

#### 结构

1. **分层**：目录层级与依赖方向按 `base` → `platform` → `workbench/common` → `workbench/browser` → `contrib`；依赖只向下，不新增层。
2. **落位**：目录与文件名与基准一致；文件内容按本仓需要可裁剪，但不得新增基准没有的内容，除非有特殊理由，并经 `docs/design/vscode-alignment.md` 例外表登记。

#### 机制

1. **实现机制**：服务注入、注册表、贡献点、生命周期钩子、配置项与持久化路径按基准原机制；不另造 registry、manager、dispatcher。
2. **功能边界**：基准有的能力按它的形态与边界实现；基准没有的不新增。

#### 命名

1. **名字**：类名、接口名、事件名、命令 id、配置键一律用基准原名，同一域不出现第二个名字。

#### 契约

1. **接口签名**：方法名、参数、返回值语义、事件与回调时机按基准；不合并、不裁剪、不"顺手优化"。
2. **内部实现**：成员划分、调用时序、依赖持有方式与基准一致；只换名字不算对齐，按未完成处理。

#### 裁决

1. **唯一裁决依据**：判断"这样做是否符合 1:1"只认基准原文，不得以"实现成本""层依赖得不偿失""更简洁""owner 同意"等理由自行裁量或放宽。豁免只允许一种：客观无法绝对 1:1，并按「可豁免」第 4 条举证、登记；"有人同意"不构成豁免理由，理由不是"无法 1:1"的一律按违规处理。实施者不得自造豁免，owner 的同意也不使一个本可 1:1 的实现获得豁免。
2. **禁止自造承载形式**：字符串协议前缀、私有 id、硬编码映射表等基准中不存在的承载形式一律禁止；概念沿用基准原名与形态，不以"功能等价"为由换一套机制。
3. **单一真相**：同一对象只允许一份事实来源；文档声明必须能在代码中指认到对应实现，声明超出程序事实按漂移处理，不得两句并存（一句说已删除、另一句说仍在）。

#### 文档与残留

1. **不虚标**：文档、注释、提交信息不得宣称超出程序现状的能力或状态（如"已注册""已接入""生产枢纽"）；宣称必须有可指认的代码与测试支撑。
2. **删除须彻底**：删除类、接口或编辑器时，连同其字符串 id、配置键、注释引用、文档条目一并清除，不留死字符串与死 id。
3. **不留私有代号**：文档与注释不写无法从公开渠道溯源的任务代号、轮次号、审核编号；引用一律写基准 `vs/<path>:<line>` 或真实 issue/PR 链接。
4. **能力缺失如实标注**：基准有而本仓未实现的能力，只能如实写"未实现"并指明缺失的服务或依赖，不得包装成"对位裁剪""豁免""用户同意省略"或画空壳假 UI 冒充已实现；"本仓没有某服务"是能力缺失，不是"无法 1:1"的豁免理由。

### 可豁免（仅限以下，不得扩大解释）

1. **第三方基座**：ADS（Qt Advanced Docking System，承载 docking）、SARibbon（承载顶部 ribbon）、Scintilla（承载文本编辑器，对位基准 Monaco / CodeMirror 编辑器内核）。豁免其类名与内部实现，不豁免其接入方式。
2. **Qt / QtWidgets**：平台插件、渲染、事件循环。豁免其 API 形态，不豁免在 VSCode 契约之上再包一层自造抽象。
3. **无 Node / Electron**：不实现 JS extension host 与 Node RPC，扩展加载走原生动态库或进程内 Contribution；扩展清单与贡献点结构仍按基准（`contributes` 的键与语义不变）。
4. **基准确无对应机制、且 Qt 形态无法照搬**：这是唯一需人工举证的豁免类，理由必须是"客观无法绝对 1:1"——写清基准为何没有对位物、Qt/C++ 为何做不到、此处为何不可缺、被否的 1:1 替代方案，登记到 `docs/design/vscode-alignment.md` 例外表并附 owner 对"确实无法 1:1"的核实结论。不得以"已获同意"代替举证；只要存在 1:1 实现路径，即便有人同意也不得豁免。未经登记或理由不是"无法 1:1"，按违规处理。
5. **暂缓项**：`namespace` 到 C++ 命名空间的映射暂不处理，不影响其余要求。

6. **C++ / Qt 语言差异**：只豁免**实现形式**（TS 泛型联合类型 → C++ 模板重载 + `void*`/`typeTag`、`IDisposable`/`DisposableStore` → RAII 析构、`Map` → `QHash`、`unique_ptr` 所有权）；**功能与结果必须一致**：同名入口接受的实参形态、参数语义、返回值、注册/取用/dispose 时序、重复登记行为、错误分支都要对得上（JS 无运行时重载，TS 的多签名只描述同一个实现体，按 `instanceof SyncDescriptor` 之类的运行时分支判定；C++ 模板重载是同一分支的等价表达）。可以用一个输入跑一遍基准语义来判定，结果不同就不是"形式差异"，是没对齐。

豁免的共同边界：只豁免被点名的这一项，不扩散到同类机制，也不构成"先自创、以后再改"的许可；每一条豁免的唯一正当理由是客观无法绝对 1:1，须举证并登记，事后补登无效。任何"用户豁免""经用户同意豁免""owner 裁定同意"的注释措辞都不构成豁免依据，一律视为虚标并清除；owner 的角色仅是核实"确实无法 1:1"，不是批准破例。

## 参考基线

- 架构、原理、机制与命名以 `microsoft/vscode` tag `1.148.0` 为准；路径引用写 `vs/...` 原路径，不拿 `main` 当参照。
- **不引入 Node 和 Electron**：宿主是 Qt/C++ 进程，扩展加载走原生动态库或进程内 Contribution，不实现 JS extension host / Node RPC。
- ADS 承载 docking，SARibbon 承载顶部 ribbon，Scintilla 承载文本编辑器（对位 VSCode 的 Monaco / CodeMirror 编辑器内核），明确引入并保持现有实现；不按 VSCode 的 grid/titlebar 替换，不把 ADS/SARibbon/Scintilla 的类名当 VSCode 对位。

## 目录

- `base/`：无业务、无平台装配的基础契约与小工具（VSCode `vs/base` 对位）。
- `platform/`：可注入服务（instantiation、commands、configuration、theme、log、product、workspace 等）。
- `workbench/common`：工作台契约与服务接口；`workbench/browser`：Parts、Layout、Workbench；`workbench/contrib`：壳内置功能。
- `code/`：工作台装配入口 `code/electron-browser/workbench/workbench.cpp` 与 CLI 入口 `code/node/cli.cpp`。

## 对位取证（施工纪律）

- 动任何类之前先读基准原文（`661626d0` 对应 `vs/...` 文件），把构造函数、成员、注册时序、所有权一句一句抄清楚，再落 C++；不凭印象。
- 每处对位在注释里写基准 `vs/<path>:<line>`；提交信息写同一路径。指不出基准文件行号的改动，视为未取证，不得提交。
- 基准行为与本仓现状冲突时（例如基准是进程级单例、仓里是 per-instance），以基准为准；冲突原因写进提交信息，不静默选边。
- 同一类改多次仍红，停手回读基准整体机制（不是单点补丁），再动手。

## 硬线

- 壳不知道 PlotScope：不出现业务 id 字面量、不 include 任何业务头文件（含 `src/contrib`）、不链任何 `ps_contrib_*`、不写业务 op 分派表。
- `plotscope-minimal` 闭包只含 `ps_minimal` + 外壳库；业务包一个都不许进。
- `plotscope` 复用同一份工作台装配入口 `code/electron-browser/workbench/workbench.cpp`，产品差异只在链接面；不定义 `PS_PRODUCT_PLOTSCOPE`、不新增产品分支。
- 中央区只认 editor：新入口统一 `IEditorService::openEditor`，输入是 `IResourceEditorInput`；`viewsContainers.area` 不接受 `central`。
- 设置只有单一 Settings editor（`workbench.editor.settings2`）；owner 只声明 `contributes.configuration`，壳负责渲染与持久化。
- 公开面是 `ps_minimal`；扩展只链它，不逐个链 `ps_workbench_browser` / `ps_workbench_theme`。

## 壳内功能怎么登记

- 行为型内置：`core.settings`、`core.workbench.files` 走 `IWorkbenchContributionsRegistry::registerWorkbenchContribution(id, ctor, phase)`；`initialize()` 自己 `declare()` 并注册 provider，`dispose()` 自己撤销。
- 声明型内置：`core.workbench.shell`、`core.workbench` 走 `registerBuiltinExtension(description, factory)`；manifest 的 `contributes` 由 binder 挂载。
- 进程级登记用 `registerWorkbenchContribution2(id, ctor, phase)`；`ctor` 是 `WorkbenchContributionCtor`（入参 ServicesAccessor 的工厂 callable，对位 VSCode 构造签名），`phase` 用 `WorkbenchPhase`。重复 id 拒绝，诊断带 id。

## 守卫

- `tools/ci/check-architecture-contract.py`、`cmake/ArchitectureContractGuard.cmake`、`cmake/LayerContractGuard.cmake`、`cmake/ArchitectureGuard.cmake` 在 configure / preflight 强制上述边界；规则数据只有 `tools/ci/architecture_contract.py` 一份，只加严，不为绕过加豁免。
- `src/minimal` 可产 lib/dll/object/exe 供第三方复用；外围 CMake 负责把 minimal 与 contrib 编在一起，不反向改 minimal 源码。

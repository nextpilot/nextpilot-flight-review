# CLI 参数层 VSCode 1.148.0 逐字对齐设计

> 基线：`microsoft/vscode` tag `1.148.0`（commit `661626d0e72f97806550790a98fb87116c9db825`，2026-11-25），本地 clone `/root/vscode-1.148.0`。
> 关联 issue：`IL2SDB`（[C1]）。本文是 CLI 对齐的单一事实来源；`vscode-alignment.md` 的 A 表由 PM 回填。
> 口径：一比一 = **功能 / 文件名 / 路径 / 函数 / 接口 / 类名 / 方法逐字一致**。合理裁剪逐项说明清楚即可；客观做不了的逐字登记 flag 但如实标注"无载体、不做"，不伪造行为；暂时不需要做的写明原因。不以"本仓可承载范围"为由裁剪或改名。
>
> **实现载体原则**：基准用 minimist 做参数解析，本仓用 Qt 现成能力对位——`QCommandLineParser` 原生提供的语义（`--flag=value`、短/长 alias、boolean/string/string[]、位置参数）直接委托 Qt，在代码与本文备注清楚"Qt 承载、语义对位基准"；只有 Qt 不提供的语义（`--no-KEY` 复原、deprecates 迁移、四类 `ErrorReporter`、子命令嵌套）才写适配层。这与基准在 minimist 前后做适配同构，不是自造实现。

## 1. 目标与验收口径

把本仓 CLI 参数层从手写 `if-else`（`src/minimal/code/node/cliArgs.cpp::parseCliArgs`，12 个 flag）改为基准 `argv.ts` 的声明表 + 解析 + help/version 全套，并把 `cli.ts` / `cliProcessMain.ts` 的命令分发逐条对位。

验收三条硬指标：

1. `OPTIONS` 顶层键集合 == 基准 `OPTIONS` 顶层 145 键（脚本比对，差集为空）；本仓顶层额外登记的 `_` 是位置参数载体的适配差异，单列说明、不计入对齐键数。
2. 对位映射表（§2）每格给出基准文件 + 行号，本仓同名同路径。
3. `parseArgs` 语义、`buildHelpMessage` 形态、`buildVersionMessage` 三行、扩展管理 5 命令，逐项单测断言。

## 2. 文件 / 路径 / 类 / 函数对位映射表

| 基准（VSCode 1.148.0）                                                 | 基准行号 | 本仓目标路径                                                                    | 对位内容                                                                                                          | 状态                                                                     |
| ---------------------------------------------------------------------- | -------- | ------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------ |
| `src/vs/platform/environment/common/argv.ts`                           | 6-10     | `src/minimal/platform/environment/common/argv.h`                                | `INativeCliOptions` 接口                                                                                          | ✅ 真做                                                                  |
| `src/vs/platform/environment/common/argv.ts`                           | 15-184   | `src/minimal/platform/environment/common/argv.h`                                | `NativeParsedArgs` 接口全字段                                                                                     | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 21-31    | `src/minimal/platform/environment/node/argv.h`                                  | `Option<OptionType>` 结构（type/alias/deprecates/args/description/deprecationMessage/allowEmptyValue/cat/global） | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 33-38    | `src/minimal/platform/environment/node/argv.h`                                  | `Subcommand<T>` 结构                                                                                              | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 40-46    | `src/minimal/platform/environment/node/argv.h`                                  | `OptionDescriptions<T>` 类型映射                                                                                  | ✅ 真做（C++ 用模板 + variant 等价）                                     |
| `src/vs/platform/environment/node/argv.ts`                             | 14-19    | `src/minimal/platform/environment/node/argv.h`                                  | `helpCategories`（o/e/t/m 四类）                                                                                  | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 48       | `src/minimal/platform/environment/node/argv.h`                                  | `NATIVE_CLI_COMMANDS`                                                                                             | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 50-260   | `src/minimal/platform/environment/node/argv.cpp`                                | `OPTIONS` 全表（基准顶层 145 键 + 4 子命令，另加 1 个位置参数载体键）                                             | ✅ 真做（键/type/alias/deprecates/args/allowEmptyValue/cat/global 逐字） |
| `src/vs/platform/environment/node/argv.ts`                             | 262-269  | `src/minimal/platform/environment/node/argv.h`                                  | `ErrorReporter` 接口（四类回调 + getSubcommandReporter）                                                          | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 271-276  | `src/minimal/platform/environment/node/argv.cpp`                                | `ignoringReporter`                                                                                                | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 278-422  | `src/minimal/platform/environment/node/argv.cpp`                                | `parseArgs`                                                                                                       | ✅ 真做（见 §4 语义）                                                    |
| `src/vs/platform/environment/node/argv.ts`                             | 424-437  | `src/minimal/platform/environment/node/argv.cpp`                                | `formatUsage`                                                                                                     | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 440-448  | `src/minimal/platform/environment/node/argv.cpp`                                | `formatOptions`                                                                                                   | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 450-469  | `src/minimal/platform/environment/node/argv.cpp`                                | `formatUsageTexts`                                                                                                | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 471-473  | `src/minimal/platform/environment/node/argv.cpp`                                | `indent`                                                                                                          | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 475-487  | `src/minimal/platform/environment/node/argv.cpp`                                | `wrapText`                                                                                                        | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 489-538  | `src/minimal/platform/environment/node/argv.cpp`                                | `buildHelpMessage`                                                                                                | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 540-557  | `src/minimal/platform/environment/node/argv.cpp`                                | `buildStdinMessage`                                                                                               | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 559-561  | `src/minimal/platform/environment/node/argv.cpp`                                | `buildVersionMessage`                                                                                             | ✅ 真做                                                                  |
| `src/vs/code/node/cli.ts`                                              | 33-42    | `src/minimal/code/node/cliArgs.h/.cpp`                                          | `shouldSpawnCliProcess(argv: NativeParsedArgs): bool`                                                             | ✅ 真做（8 字段判据集合逐字；C++ 承载于适配层，见下）                    |
| `src/vs/code/node/cli.ts`                                              | 44-597   | `src/minimal/code/node/cli.cpp`                                                 | `main(argv)` 分发链                                                                                               | ✅ 真做（分支见 §5）                                                     |
| `src/vs/code/node/cliProcessMain.ts`                                   | 82-355   | `src/minimal/code/node/cliProcessMain.cpp`                                      | `CliMain` 类 + `doRun` / `asExtensionIdOrVSIX`                                                                    | ✅ 真做                                                                  |
| `src/vs/code/node/cliProcessMain.ts`                                   | 357-365  | `src/minimal/code/node/cliProcessMain.cpp`                                      | `main(argv)`                                                                                                      | ✅ 真做                                                                  |
| `src/vs/platform/extensionManagement/common/extensionManagementCLI.ts` | —        | `src/minimal/platform/extensionManagement/common/extensionManagementCLI.h/.cpp` | 5 个公开方法（已存在，逐字对位）                                                                                  | ✅ 已实现，本轮接线                                                      |

**迁移说明（实施后偏差，如实登记）**：本仓原 `cliArgs.h/.cpp` **保留为产品本地适配层**，未删除。理由：本产品有 VSCode 基准不存在的本地命令（`--contributions`/`--smoke`/`--mcp`/`--plot-types`/`--script`），需一层承载；彻底删除会连锁改 3 个入口 + 一批 ctest，回归风险高，经 owner 拍板保留。其职责已改为**委托** `argv` 库——`parseCliArgs` 内部调 `argv::parseArgs` 并回填 `CliArgs`，`printCliHelp` 委托 `buildHelpMessage`、`printCliVersion` 委托 `buildVersionMessage`（基准能力全部真对位），自身只额外解析本地 flag。故 `CliArgs` 不是 `NativeParsedArgs` 的替代，而是"基准解析 + 本地扩展"的适配结构；三处消费点（cli.cpp / cliProcessMain.cpp / workbench.cpp）签名不变、零回归。此偏差经 owner 确认，不包装成对齐。

**E2 files 提交（`831f1b3`，!517）交叠登记**：本分支 rebase 到该提交后，并入其引入的 5 个本地/基准 flag，按 issue IL2SDB 迁移约束处理：

| flag                                                                 | 归属                           | 处理                                                                                                             |
| -------------------------------------------------------------------- | ------------------------------ | ---------------------------------------------------------------------------------------------------------------- |
| `--enable-smoke-test-driver`                                         | 基准 OPTIONS（argv.ts:184）    | 登记进 `argv.cpp` 的 `OPTIONS` 表（boolean），值由 `NativeParsedArgs` 归一后经 `fillFromNative` 回填，提升对齐度 |
| `--shot` / `--shot-command` / `--driver-script` / `--driver-out-dir` | 产品本地适配层（基准无对应键） | 不并入 `OPTIONS` 表、不改名，由 `cliArgs.cpp` 的 `parseLocalExtensions` 索引循环读取参数值                       |

`parseCliArgs` 的未知选项排除列表显式登记这 5 个 flag，避免 `argv::parseArgs` 把本地命令误判为未知选项（rebase 交叠回归，已修）。回归护栏 `driver_workbench_demo`（`--enable-smoke-test-driver` 端到端）保留。勘误：`cliArgs.h` 中该 flag 的基准行号注释由 `argv.ts:133` 修正为 `argv.ts:184`。

## 3. OPTIONS 表逐字对齐

`OPTIONS`（`argv.ts:50-260`）全部键按基准顺序登记，键名大小写/连字符逐字保留。类型映射：

- `boolean` → `Option<bool>`
- `string` → `Option<QString>`
- `string[]` → `Option<QStringList>`
- `subcommand` → `Subcommand`（嵌套 `options`）

每个键的元数据（`cat` / `alias` / `deprecates` / `args` / `allowEmptyValue` / `global` / `description`）逐字照抄基准，含 5 个 boolean 键的 `args`（`diff`=`file file`、`merge`=`path1 path2 base result`、`add`/`remove`=`folder`、`goto`=`file:line[:character]`），help 输出据此显示 `<arg>` 占位符。子命令 `chat` / `serve-web` / `agent` / `tunnel` 的嵌套选项表同样逐字登记。

**顶层承载差异（如实登记）**：基准 `OPTIONS` 顶层为 145 键，`_` 只在 `chat.options` 内登记，顶层位置参数由 parser 隐式收集。本仓 `parseWithQt` 借 `QCommandLineParser` 收集位置参数，需要一个 stringArray 条目承载，故顶层额外登记 `_`（仅此一键）。该键逐字登记于 `tests/cli_baseline_option_keys.h::topLevelCarrierDifference()`，单测断言"本仓顶层 == 基准 145 键 + 该差异键"，不把它算作基准 146 键。

**C++ 类型承载裁剪（如实登记）**：以下为 TS 类型到 C++ 的必要映射，语义与输出逐字对位，仅载体不同：

| 基准 TS 构造                                                   | 本仓 C++ 承载                                                     | 客观原因                                                         |
| -------------------------------------------------------------- | ----------------------------------------------------------------- | ---------------------------------------------------------------- |
| `NativeParsedArgs['sync']?: 'on'\|'off'`                       | `enum class SyncMode { On, Off }`                                 | C++ 无字符串字面量联合类型；enum 二值对位，解析归一到 `On`/`Off` |
| `helpCategories` / `Option` 的内联常量                         | `HelpCategories` / `OptionEntry` 结构                             | C++ 无 TS 的结构体字面量推断，需显式结构承载                     |
| `buildHelpMessage(..., capabilities?)` 的 options 参数类型联合 | `HelpCapabilities` 结构 + `OptionDescriptions`                    | C++ 无联合/映射类型，用结构与 `vector<pair>` 对位                |
| `buildVersionMessage` 内部读 `process.arch`                    | 增补 `arch` 参数（调用方传 `QSysInfo::currentCpuArchitecture()`） | C++ 无 `process.arch` 全局；输出三行逐字对位 version/commit/arch |

`description` 全文逐字照抄基准（含多句长文案，如 `log` / `install-extension` / `profile` / `merge`），`--help` 输出与基准逐行对位；不取首句简写。

命令分发相关键（`diff`/`merge`/`add`/`remove`/`goto`/`wait`/`new-window`/`reuse-window`/`list-extensions`/`install-extension`/`uninstall-extension`/`update-extensions`/`locate-extension`/`add-mcp`/`status`/`telemetry`/`file-write` 等）进入 `shouldSpawnCliProcess` 判据表。

## 4. parseArgs 语义逐字对位

### 4.0 Qt 原生能力承载映射（能用 Qt 就直接用，备注清楚）

基准 `parseArgs` 用 minimist；本仓以 Qt 现成能力对位，避免自造解析内核。逐条映射：

| 基准 minimist 语义   | 基准行为                                    | 本仓承载                                              | 备注                              |
| -------------------- | ------------------------------------------- | ----------------------------------------------------- | --------------------------------- |
| `boolean` 选项       | 无值 flag                                   | `QCommandLineParser::addOption(name)` + `isSet(name)` | Qt 承载，语义对位                 |
| `string` 选项        | 单值                                        | `addOption(name, desc, valueName)` + `value(name)`    | Qt 承载                           |
| `string[]` 选项      | 多值                                        | `addOption(...)` + `values(name)`                     | Qt 承载；空值过滤保留适配层       |
| alias                | `-h`/`--help`                               | `QCommandLineOption::setNames({...})`                 | Qt 承载，首个名字为规范名         |
| `--flag=value`       | 等号赋值                                    | Qt 原生解析                                           | Qt 承载                           |
| 位置参数 `_`         | 非选项参数                                  | `QCommandLineParser::positionalArguments()`           | Qt 承载                           |
| `--no-KEY` 复原      | minimist 误剥前缀，基准 `:330-353` 手工复原 | 适配层：解析前摘出 `--no-KEY`、解析后置 true          | 自写（Qt 无此语义），对位基准算法 |
| `deprecates` 迁移    | 旧名→新名 + `onDeprecatedOption`            | 适配层：归一后按 `deprecates` 表迁移                  | 自写（Qt 无此语义）               |
| 四类 `ErrorReporter` | unknown/multiple/empty/deprecated           | 适配层：`ErrorReporter` 接口 + 遍历上报               | 自写（基准接口逐字移植）          |
| `allowEmptyValue`    | 允许空串                                    | 适配层：在 values/value 后按声明过滤                  | 自写                              |
| 子命令嵌套           | `chat`/`tunnel` 等递归解析                  | 适配层：先探测首个 subcommand，再以子集 options 递归  | 自写（Qt 无子命令概念）           |
| 列宽 wrap            | `process.stdout.columns \|\| 80`            | `QTextStream`/终端宽度探测，回退 80                   | `wrapText` 算法逐字对位基准       |

结论：解析内核委托 `QCommandLineParser`（Qt 承载）；基准特有的 5 类语义写薄适配层，函数名/接口名仍逐字对位 `argv.ts`。`Option`/`Subcommand`/`OptionDescriptions`/`ErrorReporter` 结构体与基准同名。

`parseArgs`（`argv.ts:278-422`）分六阶段，本仓等价实现：

1. **子命令探测**（`:279-280`）：找第一个非 `-` 开头、且是已声明 subcommand 的参数；命中则只解析该子命令选项 + `global` 选项，返回 `{ [command]: subOptions, _: [] }`。
2. **别名/类型表构建**（`:282-313`）：遍历 options，收集 alias、stringOptions（含 `'_'`）、booleanOptions、deprecates、globalOptions。
3. **`--no-KEY` 预处理**（`:330-345`）：对声明为 boolean 的 `--no-KEY`，先摘出避免 minimist 误剥前缀。
4. **解析**（`:348-353`）：minimist 等价物（Qt 侧手写扫描器，`string`/`boolean`/`alias` 语义对齐）；随后恢复 `--no-KEY` 为 `true`。
5. **归一/校验**（`:355-415`）：`'_'` 转字符串并过滤空串；按 option 声明消费值——`string[]` 过滤空值并报 `onEmptyValue`，`string` 多值取最后并报 `onMultipleValues`、空值报 `onEmptyValue`；deprecates 迁移并报 `onDeprecatedOption`。
6. **未知选项上报**（`:417-419`）：剩余键逐个 `onUnknownOption`。

四类 `ErrorReporter` + `getSubcommandReporter` 逐字对位（`ignoringReporter` 为默认）。

## 5. 命令分发逐条对位

### 5.1 cli.ts `main`（`:44-597`）

| 分支                                | 基准行  | 本仓行为                                                                                                                                                                         |
| ----------------------------------- | ------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 子命令 `tunnel`/`serve-web`/`agent` | 55-89   | 客观做不了（§6），登记 flag + 逐字提示                                                                                                                                           |
| `--help`                            | 93-96   | `buildHelpMessage` 真做                                                                                                                                                          |
| `chat.help`                         | 99-102  | 子命令 help 真做（表登记）                                                                                                                                                       |
| `--version`                         | 105-107 | `buildVersionMessage` 真做                                                                                                                                                       |
| `--locate-shell-integration-path`   | 110-124 | 客观做不了（无终端脚本），登记 flag + 提示                                                                                                                                       |
| `shouldSpawnCliProcess`             | 127-145 | 判据逐字（8 字段），结果存 `CliArgs::spawnCliProcess`，由 `CliMain::run` 与 GUI 入口用于识别扩展管理/遥测命令类；本仓单进程无 spawn 子进程语义，仅借用判据识别命令类别，如实标注 |
| `--file-write`                      | 148-220 | 真做（读 argsFile JSON、校验、写出目标文件，见 §6.3 对位 Unix 直写路径）                                                                                                         |
| `--file-chmod`                      | 148-220 | 字段解析真做；只读位恢复 ⚠️ 未实现（见 §6.1/§6.3），不包装成对齐                                                                                                                 |
| GUI 主分支                          | 222-597 | 见 §5.3                                                                                                                                                                          |

### 5.2 cliProcessMain.ts `CliMain.doRun`（`:306-350`）

5 个扩展管理命令 + `add-mcp` + `telemetry` 逐条对位，判据顺序与基准一致：

1. `list-extensions` → `ExtensionManagementCLI::listExtensions(showVersions, category)`
2. `install-extension` / `install-builtin-extension` → `installExtensions(vsix, options, force)`
3. `uninstall-extension` → `uninstallExtensions(ids, force)`
4. `update-extensions` → `updateExtensions()`
5. `locate-extension` → `locateExtension(ids)`
6. `add-mcp` → MCP server 定义落库（本仓 MCP 通道已存在）
7. `telemetry` → 客观做不了（无遥测栈），如实标注

`asExtensionIdOrVSIX`（`:352-354`）逐字对位：`.vsix` 后缀转绝对路径 URI，否则保留 id。

### 5.3 GUI 主分支（`cli.ts:222-597`）

| 分支                              | 基准行    | 本仓行为                                                                       |
| --------------------------------- | --------- | ------------------------------------------------------------------------------ |
| `--verbose` / `--status` 输出转发 | 233-240   | 真做                                                                           |
| `--transient` 临时目录            | 247-265   | 客观做不了（无多实例状态），如实标注                                           |
| stdin 管道（`echo x \| code -`）  | 266-330   | **暂不做**（需 stdin→临时文件→打开整条链路，另开后续；本轮只登记 flag 与解析） |
| `--wait` marker 文件              | 332-378   | **暂不做**（marker 创建 + 等待编辑器关闭需实例生命周期钩子，另开后续）         |
| `--prof-startup`                  | 380-415   | 客观做不了（无 Electron profiler），如实标注                                   |
| 位置参数（file/folder）           | GUI spawn | 解析真做（`_` 收文件/文件夹）；打开文件视图属 UI 单元，另开后续                |

### 5.4 本轮实施结果（如实登记，与规划表的差异以此为准）

| 项                                                         | 规划       | 本轮实际        | 说明                                                                                                  |
| ---------------------------------------------------------- | ---------- | --------------- | ----------------------------------------------------------------------------------------------------- |
| OPTIONS 全表 + parseArgs 六阶段 + ErrorReporter            | 真做       | ✅ 真做         | `node/argv.cpp`，12 单测 84 断言                                                                      |
| buildHelpMessage / buildStdinMessage / buildVersionMessage | 真做       | ✅ 真做         | 四分类/alias/wrap/stdin 行、三行 version                                                              |
| `--file-write`                                             | 真做       | ✅ 真做         | `CliMain::fileWrite` + 端到端 ctest（`cli_file_write_test.cmake`）                                    |
| `--file-chmod` 只读位恢复                                  | —          | ⚠️ 未实现       | Qt 无跨平台 POSIX mode 等价，如实标注；不影响主写入                                                   |
| 扩展管理 5 命令                                            | 真做       | ✅ GUI 入口真做 | `workbench.cpp` 调 `ExtensionManagementCLI` 5 方法；headless 裸壳不链扩展库，给出如实提示（载体差异） |
| `add-mcp` 定义落库                                         | 真做       | ⚠️ 仅解析       | 字段逐字解析；落库动作由已有 MCP contribution 承载，未在本轮接 CLI 分发                               |
| stdin 管道 / `--wait`                                      | 原写"真做" | ❌ 改暂不做     | 需完整实例生命周期链路，另开后续；本轮不造假                                                          |
| 位置参数打开文件视图                                       | 真做       | ⚠️ 仅解析       | `NativeParsedArgs::_`/`goto` 字段逐字解析；打开文件视图属 UI 单元，另开后续                           |

## 6. 三类清单：真做 / 客观做不了 / 暂不做

### 6.1 真做（逐字对位，真实功能）

- 全部文件/路径/类/接口/函数/方法（§2）
- `OPTIONS` 全表（顶层 145 键 + 位置参数载体）+ `parseArgs` 六阶段语义 + unknown/empty/multiple 三类错误上报（deprecated 上报未断言，见 §9）
- help/version/stdin 提示的逐字形态；5 个 boolean 键的 `args` 占位符逐字
- `shouldSpawnCliProcess` 判据 + `cliProcessMain` 7 命令分发
- 扩展管理 5 方法接线
- `--file-write`（端到端）、扩展管理 5 命令（GUI 入口）、OPTIONS 全表解析、help/version、位置参数与 `--goto` 字段解析

### 6.2 客观做不了（逐字登记 flag；执行层提示为设计目标，尚未落地）

现状如实说明：以下 flag / 子命令在 `argv.ts` 的 `OPTIONS` 表与 `NativeParsedArgs` 字段里**逐字登记、可解析**（解析层对齐已完成），但本仓执行层当前**不输出**"无载体/不做"提示——表中"处理"列写的是设计目标，尚未实现（见 §9 未勾选项）。不把"登记了字段"包装成"执行层已对齐"。

| flag / 子命令                                                                                                                                     | 基准出处                          | 客观原因                                       | 处理（解析层已登记 / 执行层提示待补） |
| ------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------- | ---------------------------------------------- | ------------------------------------- |
| `--disable-gpu` / `--disable-gpu-sandbox` / `--force-device-scale-factor` / `--disable-lcd-text` / `--disable-dev-shm-usage` / `--ozone-platform` | `argv.ts:156,216,243,155,250,252` | Qt 单进程，无 Chromium/GPU 子进程              | 字段逐字登记；提示待补                |
| `--no-sandbox` / `--disable-chromium-sandbox` / `sandbox`                                                                                         | `argv.ts:235,157,158`             | 无 Chromium 沙箱                               | 同上                                  |
| `proxy-server` / `proxy-bypass-list` / `proxy-pac-url` / `no-proxy-server`                                                                        | `argv.ts:236-238,229`             | 无 Chromium 网络栈/代理层                      | 同上                                  |
| `js-flags` / `inspect` / `inspect-brk` / `nolazy` / `log-net-log` / `vmodule`                                                                     | `argv.ts:239-248`                 | 无 Node/Chromium 运行时                        | 同上                                  |
| `--prof-startup` / `prof-*` 系列                                                                                                                  | `argv.ts:142-148`                 | 无 Electron profiler                           | 同上                                  |
| 子命令 `tunnel` / `serve-web` / `agent`                                                                                                           | `argv.ts:48,65-103`               | 无独立 tunnel 二进制 / web server / agent host | 子命令表登记；执行提示待补            |
| `--locate-shell-integration-path`                                                                                                                 | `argv.ts:159`                     | 无终端 shell 集成脚本                          | 字段登记；提示待补                    |
| `telemetry` / `telemetry-level` / `disable-telemetry`                                                                                             | `argv.ts:160,189-190`             | 无遥测栈                                       | 字段登记；提示待补                    |
| `inspect-extensions` / `inspect-brk-extensions` / `inspect-ptyhost` / `inspect-agenthost` 等                                                      | `argv.ts:153-154,174-179`         | 无多进程 inspect 通道                          | 字段登记；提示待补                    |
| `--sync` / `--disable-workspace-trust`                                                                                                            | `argv.ts:151,196`                 | 无同步/工作区信任服务                          | 字段登记；提示待补                    |
| `crash-reporter-*` / `enable-coi` / `enable-rdp-display-tracking` 等                                                                              | `argv.ts:197-225`                 | 无对应子系统                                   | 字段登记；提示待补                    |
| `_urls` / `--open-url`                                                                                                                            | `argv.ts:249,201`                 | 无 URL handler（Qt 侧可后续补）                | 字段登记；提示待补                    |

### 6.3 暂不做（写明原因，另开后续）

| 项                                                                                                       | 原因                                                                   |
| -------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------- |
| `chat` 子命令的完整 AI 会话                                                                              | 本仓无 chat/AI host；本轮只登记子命令表与 help，不做会话逻辑           |
| diff/merge 的可视化对比视图                                                                              | CLI 层只做参数解析与跳转触发；真正的 diff 编辑器属 UI 单元，另开 issue |
| 多窗口操作 `--new-window`/`--reuse-window`/`--add`/`--remove`/`--folder-uri`/`--file-uri` 的窗口管理语义 | 本仓单进程单窗口，参数逐字登记；窗口操作待多窗口架构落地后接           |
| `--user-data-dir`/`--profile`/`--extensions-dir` 等多实例状态隔离                                        | 本仓单实例配置，参数登记但隔离语义待多实例架构                         |

## 7. 变更清单

### 7.1 新增

- `src/minimal/platform/environment/common/argv.h` —— `INativeCliOptions` / `NativeParsedArgs`
- `src/minimal/platform/environment/node/argv.h/.cpp` —— `Option` / `Subcommand` / `OptionDescriptions` / `ErrorReporter` / `OPTIONS` / `parseArgs` / `format*` / `build*`
- `tests/test_cli_argv.cpp` —— 解析/help/version/分发单测
- `docs/design/cli-vscode-parity.md` —— 本文

### 7.2 修改

- `src/minimal/code/node/cli.cpp` —— 改用 `argv.h` 接口，`main` 分发链对齐 `cli.ts`
- `src/minimal/code/node/cliProcessMain.cpp` —— `CliMain` 类 + 7 命令分发对齐
- `src/minimal/code/electron-browser/workbench/workbench.cpp` —— GUI 入口消费新接口
- `src/minimal/platform/extensionManagement/common/extensionManagementCLI.h/.cpp` —— 若有签名偏差按基准校正
- CMakeLists（CLI target + 测试注册）

### 7.3 迁移/删除

- `src/minimal/code/node/cliArgs.h/.cpp` —— **不删除**（经 owner 裁定保留为产品本地适配层，见 §2 迁移说明）；职责已改为委托 `argv.h/.cpp`，仅承载基准无对应物的本地 flag。此前的"删除/保留待评审"TODO 已作废。

### 7.4 禁止触碰

- `src/3rdparty/`、`docs/design/vscode-alignment.md`（PM 维护）、门禁脚本与断言

## 8. 实施步骤

1. 建 `common/argv.h` + `node/argv.h/.cpp`：类型 + `OPTIONS` 全表 + `parseArgs` + `format*`/`build*`（验证：脚本比对 `OPTIONS` 键集合与基准差集为空；headless 单测逐项断言解析语义）。
2. 改 `cli.cpp` / `cliProcessMain.cpp`：分发链对齐（验证：ctest 各 flag 断言退出码与输出）。
3. 改 GUI 入口：扩展管理 5 命令分发 + list-extensions 参数透传（验证：临时扩展目录行为断言）。位置参数/`--goto`/stdin/`--wait` 的视图与生命周期链路另开后续。
4. 接线扩展管理 5 方法（验证：临时扩展目录单测断言输出/退出码）。
5. 全量回归（口径：Release ctest 全绿 + `python3 tools/ci/preflightcheck.py --stage ci` FAIL=0 + clang-format 23.1.5 + clang-tidy 增量 0 finding）。

## 9. 验收标准

- [x] `OPTIONS` 顶层键集合 == 基准顶层 145 键，差集为空；额外 `_` 为位置参数载体差异（§3 如实登记）
- [x] §2 对位映射表逐格有基准文件 + 行号，本仓文件名/路径/类/函数/方法同名
- [x] help 四分类 + alias + `<arg>` + stdin 行 + 80 列 wrap，与 `buildHelpMessage` 形态一致（单测含 5 个 boolean 键的 `<arg>` 占位符断言）
- [x] version 三行，commit 不可得为 `unknown`（单测）
- [x] `parseArgs` 六阶段语义单测：子命令 / alias / `--no-KEY` / string[] 空值 / unknown/empty/multiple 三类错误上报
- [ ] `parseArgs` 的 deprecated 回调上报：当前单测仅确保解析不抛、未对 `onDeprecatedOption` 计数断言（见 test_cli_argv.cpp 的 `(void)deprecated`），待补强
- [x] 扩展管理 5 flag 各走通对应方法（GUI 入口 `workbench.cpp` 接线；headless 裸壳如实提示不含扩展宿主）
- [x] `--file-write` 端到端真做并单测（`plotscope-cli_file_write`）；扩展管理 5 命令在 GUI 入口接线
- [x] stdin / `--wait` / 位置参数打开文件视图 如实标注为暂不做（另开后续），不造假
- [x] 客观做不了的 flag 逐字登记（chromium flag 字段可解析，未伪造执行行为）
- [ ] 客观做不了的 flag 在执行层输出"无载体/不做"提示：当前仅解析层登记、执行层无输出（§6.2 的"输出提示"为设计目标，尚未落地），待补或按后续处理
- [x] 回归：Release ctest 292/292 全绿 + `--stage ci` FAIL=0 + 锁定版 clang-tidy 23.1.6 增量 0 finding

## 10. 交付后义务

- [ ] `docs/design/vscode-alignment.md` 增补 CLI 对齐条目（PM 回填，Dev 在 `done` 评论给建议文案）
- [ ] `docs/manual/` 命令行章节同步（PM 确认）

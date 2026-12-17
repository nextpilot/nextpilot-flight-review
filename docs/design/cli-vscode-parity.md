# CLI 参数层 VSCode 1.148.0 逐字对齐设计

> 基线：`microsoft/vscode` tag `1.148.0`（commit `661626d0e72f97806550790a98fb87116c9db825`，2026-11-25），本地 clone `/root/vscode-1.148.0`。
> 口径：一比一 = **功能 / 文件名 / 路径 / 函数 / 接口 / 类名 / 方法逐字一致**。合理裁剪逐项说明清楚即可；客观做不了的逐字登记 flag 但如实标注"无载体、不做"，不伪造行为；暂时不需要做的写明原因。不以"本仓可承载范围"为由裁剪或改名。
>
> **实现载体原则**：基准用 minimist 做参数解析，本仓用 Qt 现成能力对位——`QCommandLineParser` 原生提供的语义（`--flag=value`、短/长 alias、boolean/string/string[]、位置参数）直接委托 Qt，在代码与本文备注清楚"Qt 承载、语义对位基准"；只有 Qt 不提供的语义（`--no-KEY` 复原、deprecates 迁移、四类 `ErrorReporter`、子命令嵌套）才写适配层。这与基准在 minimist 前后做适配同构，不是自造实现。

## 1. 对齐范围与判据

CLI 参数层由声明表驱动：`argv` 提供 `OPTIONS` 全表 + `parseArgs` + `format*` / `build*`，`cli.ts` / `cliProcessMain.ts` 的命令分发逐条对位。判据三条：

1. `OPTIONS` 顶层键集合 == 基准 `OPTIONS` 顶层 145 键（脚本比对，差集为空）；本仓顶层额外登记的 `_` 是位置参数载体差异，单列说明、不计入对齐键数。
2. 对位映射表每格给出基准文件 + 行号，本仓同名同路径。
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
| `src/vs/platform/environment/node/argv.ts`                             | 278-422  | `src/minimal/platform/environment/node/argv.cpp`                                | `parseArgs`                                                                                                       | ✅ 真做（语义一致）                                                      |
| `src/vs/platform/environment/node/argv.ts`                             | 424-437  | `src/minimal/platform/environment/node/argv.cpp`                                | `formatUsage`                                                                                                     | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 440-448  | `src/minimal/platform/environment/node/argv.cpp`                                | `formatOptions`                                                                                                   | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 450-469  | `src/minimal/platform/environment/node/argv.cpp`                                | `formatUsageTexts`                                                                                                | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 471-473  | `src/minimal/platform/environment/node/argv.cpp`                                | `indent`                                                                                                          | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 475-487  | `src/minimal/platform/environment/node/argv.cpp`                                | `wrapText`                                                                                                        | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 489-538  | `src/minimal/platform/environment/node/argv.cpp`                                | `buildHelpMessage`                                                                                                | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 540-557  | `src/minimal/platform/environment/node/argv.cpp`                                | `buildStdinMessage`                                                                                               | ✅ 真做                                                                  |
| `src/vs/platform/environment/node/argv.ts`                             | 559-561  | `src/minimal/platform/environment/node/argv.cpp`                                | `buildVersionMessage`                                                                                             | ✅ 真做                                                                  |
| `src/vs/code/node/cli.ts`                                              | 33-42    | `src/minimal/code/node/cliArgs.h/.cpp`                                          | `shouldSpawnCliProcess(argv: NativeParsedArgs): bool`                                                             | ✅ 真做（8 字段判据集合逐字；C++ 承载于适配层，见下）                    |
| `src/vs/code/node/cli.ts`                                              | 44-597   | `src/minimal/code/node/cli.cpp`                                                 | `main(argv)` 分发链                                                                                               | ✅ 真做（分支一致）                                                      |
| `src/vs/code/node/cliProcessMain.ts`                                   | 82-355   | `src/minimal/code/node/cliProcessMain.cpp`                                      | `CliMain` 类 + `doRun` / `asExtensionIdOrVSIX`                                                                    | ✅ 真做                                                                  |
| `src/vs/code/node/cliProcessMain.ts`                                   | 357-365  | `src/minimal/code/node/cliProcessMain.cpp`                                      | `main(argv)`                                                                                                      | ✅ 真做                                                                  |
| `src/vs/platform/extensionManagement/common/extensionManagementCLI.ts` | —        | `src/minimal/platform/extensionManagement/common/extensionManagementCLI.h/.cpp` | 5 个公开方法（已存在，逐字对位）                                                                                  | ✅                                                                       |

**本地适配层（承载差异，如实登记）**：`src/minimal/code/node/cliArgs.h/.cpp` 保留为产品本地适配层，承载基准不存在的本地命令（`--contributions` / `--smoke` / `--mcp` / `--plot-types` / `--script`）。它不是 `NativeParsedArgs` 的替代，而是「基准解析 + 本地扩展」：`parseCliArgs` 调 `argv::parseArgs` 回填 `CliArgs`，`printCliHelp` / `printCliVersion` 分别委托 `buildHelpMessage` / `buildVersionMessage`，自身只额外解析本地 flag。三处消费点（`cli.cpp` / `cliProcessMain.cpp` / `workbench.cpp`）签名保持不变。

本地 flag 与基准 flag 的边界：

| flag                                                                 | 归属                           | 处理                                                                                                 |
| -------------------------------------------------------------------- | ------------------------------ | ---------------------------------------------------------------------------------------------------- |
| `--enable-smoke-test-driver`                                         | 基准 OPTIONS（argv.ts:184）    | 登记在 `argv.cpp` 的 `OPTIONS` 表（boolean），值由 `NativeParsedArgs` 归一后经 `fillFromNative` 回填 |
| `--shot` / `--shot-command` / `--driver-script` / `--driver-out-dir` | 产品本地适配层（基准无对应键） | 不并入 `OPTIONS` 表、不改名，由 `cliArgs.cpp` 的 `parseLocalExtensions` 索引循环读取参数值           |

`parseCliArgs` 的未知选项排除列表登记这 5 个 flag，避免 `argv::parseArgs` 把本地命令误判为未知选项；`cliArgs.h` 里该 flag 的基准行号注释取 `argv.ts:184`。回归护栏 `driver_workbench_demo`（`--enable-smoke-test-driver` 端到端）覆盖这条边界。

## 3. OPTIONS 表逐字对齐

`OPTIONS`（`argv.ts:50-260`）全部键按基准顺序登记，键名大小写/连字符逐字保留。类型映射：

- `boolean` → `Option<bool>`
- `string` → `Option<QString>`
- `string[]` → `Option<QStringList>`
- `subcommand` → `Subcommand`（嵌套 `options`）

每个键的元数据（`cat` / `alias` / `deprecates` / `args` / `allowEmptyValue` / `global` / `description`）逐字照抄基准，含 5 个 boolean 键的 `args`（`diff`=`file file`、`merge`=`path1 path2 base result`、`add`/`remove`=`folder`、`goto`=`file:line[:character]`），help 输出据此显示 `<arg>` 占位符。子命令 `chat` / `serve-web` / `agent` / `tunnel` 的嵌套选项表同样逐字登记。

**顶层承载差异（如实登记）**：基准 `OPTIONS` 顶层为 145 键，`_` 只在 `chat.options` 内登记，顶层位置参数由 parser 隐式收集。本仓 `parseWithQt` 借 `QCommandLineParser` 收集位置参数，需要一个 stringArray 条目承载，故顶层额外登记 `_`（仅此一键）。该键逐字登记于 `tests/cli_baseline_option_keys.h::topLevelCarrierDifference()`，单测断言"本仓顶层 == 基准 145 键 + 该差异键"，不把它算作基准 146 键。

**C++ 类型承载裁剪（如实登记）**：以下为 TS 类型到 C++ 的必要映射，语义与输出逐字对位，仅载体不同：

| 基准 TS 构造                                                   | 本仓 C++ 承载                                                                                                                     | 客观原因                                                                                                                           |
| -------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------- |
| `NativeParsedArgs['sync']?: 'on'\|'off'`                       | `enum class SyncMode { On, Off }`                                                                                                 | C++ 无字符串字面量联合类型；enum 二值对位，解析归一到 `On`/`Off`                                                                   |
| `helpCategories` 的 `const` 对象字面量 / `Option<OptionType>`  | `helpCategories` 常量对象（无名类 + 具名常量，键沿用 `o`/`e`/`t`/`m`）/ `Option` 结构 + `std::variant<Option, Subcommand>` 条目值 | C++ 无对象字面量推断：常量用同形具名对象承载，映射表的条目值联合用 `std::variant` 承载，按变体下标判别（等价基准 `type` 判别字段） |
| `buildHelpMessage(..., capabilities?)` 的 options 参数类型联合 | `HelpCapabilities` 结构 + `OptionDescriptions`                                                                                    | C++ 无联合/映射类型，用结构与 `vector<pair>` 对位                                                                                  |
| `buildVersionMessage` 内部读 `process.arch`                    | 增补 `arch` 参数（调用方传 `QSysInfo::currentCpuArchitecture()`）                                                                 | C++ 无 `process.arch` 全局；输出三行逐字对位 version/commit/arch                                                                   |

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
| 子命令 `tunnel`/`serve-web`/`agent` | 55-89   | 客观做不了，登记 flag + 逐字提示                                                                                                                                                 |
| `--help`                            | 93-96   | `buildHelpMessage` 真做                                                                                                                                                          |
| `chat.help`                         | 99-102  | 子命令 help 真做（表登记）                                                                                                                                                       |
| `--version`                         | 105-107 | `buildVersionMessage` 真做                                                                                                                                                       |
| `--locate-shell-integration-path`   | 110-124 | 客观做不了（无终端脚本），登记 flag + 提示                                                                                                                                       |
| `shouldSpawnCliProcess`             | 127-145 | 判据逐字（8 字段），结果存 `CliArgs::spawnCliProcess`，由 `CliMain::run` 与 GUI 入口用于识别扩展管理/遥测命令类；本仓单进程无 spawn 子进程语义，仅借用判据识别命令类别，如实标注 |
| `--file-write`                      | 148-220 | 真做（读 argsFile JSON、校验、写出目标文件，对位 Unix 直写路径）                                                                                                                 |
| `--file-chmod`                      | 148-220 | 字段解析真做；只读位恢复 ⚠️ 未实现，不包装成对齐                                                                                                                                 |
| GUI 主分支                          | 222-597 | GUI 主分支分发链                                                                                                                                                                 |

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

| 分支                              | 基准行    | 本仓行为                                                       |
| --------------------------------- | --------- | -------------------------------------------------------------- |
| `--verbose` / `--status` 输出转发 | 233-240   | 真做                                                           |
| `--transient` 临时目录            | 247-265   | 客观做不了（无多实例状态），如实标注                           |
| stdin 管道（`echo x \| code -`）  | 266-330   | 暂不做：需 stdin→临时文件→打开整条链路，当前只登记 flag 与解析 |
| `--wait` marker 文件              | 332-378   | 暂不做：marker 创建 + 等待编辑器关闭需实例生命周期钩子         |
| `--prof-startup`                  | 380-415   | 客观做不了（无 Electron profiler），如实标注                   |
| 位置参数（file/folder）           | GUI spawn | 解析真做（`_` 收文件/文件夹）；打开文件视图属 UI 单元，未接    |

## 6. 三类清单：真做 / 客观做不了 / 暂不做

### 6.1 真做（逐字对位，真实功能）

- 全部文件/路径/类/接口/函数/方法
- `OPTIONS` 全表（顶层 145 键 + 位置参数载体）+ `parseArgs` 六阶段语义 + unknown/empty/multiple 三类错误上报（deprecated 上报未断言）
- help/version/stdin 提示的逐字形态；5 个 boolean 键的 `args` 占位符逐字
- `shouldSpawnCliProcess` 判据 + `cliProcessMain` 7 命令分发
- 扩展管理 5 方法接线
- `--file-write`（端到端）、扩展管理 5 命令（GUI 入口）、OPTIONS 全表解析、help/version、位置参数与 `--goto` 字段解析

### 6.2 客观做不了（逐字登记 flag；执行层提示为设计目标，尚未落地）

以下 flag / 子命令在 `argv.ts` 的 `OPTIONS` 表与 `NativeParsedArgs` 字段里**逐字登记、可解析**，但执行层**不输出**「无载体 / 不做」提示——登记字段不等于执行层对齐，二者分开看（缺口见下文清单）。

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

### 6.3 暂不做（写明原因）

| 项                                                                                                       | 原因                                                         |
| -------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------ |
| `chat` 子命令的完整 AI 会话                                                                              | 本仓无 chat/AI host；只登记子命令表与 help，不做会话逻辑     |
| diff/merge 的可视化对比视图                                                                              | CLI 层只做参数解析与跳转触发；diff 编辑器属 UI 单元          |
| 多窗口操作 `--new-window`/`--reuse-window`/`--add`/`--remove`/`--folder-uri`/`--file-uri` 的窗口管理语义 | 本仓单进程单窗口，参数逐字登记；窗口操作待多窗口架构落地后接 |
| `--user-data-dir`/`--profile`/`--extensions-dir` 等多实例状态隔离                                        | 本仓单实例配置，参数登记但隔离语义待多实例架构               |

## 7. 已知缺口

对位判据（三条）已由单测断言；下列是尚未闭合的项，按原因分类，逐条给出当前状态：

| 缺口                               | 当前状态                                         | 原因                         |
| ---------------------------------- | ------------------------------------------------ | ---------------------------- |
| `parseArgs` 的 deprecated 回调上报 | 解析不抛异常，但 `onDeprecatedOption` 无计数断言 | 断言待补                     |
| 客观做不了项的「无载体」提示       | flag 在解析层逐字登记，执行层不输出提示          | 执行层提示未落地             |
| stdin 管道 / `--wait` marker       | 只解析，未接链路                                 | 需完整实例生命周期链路       |
| 位置参数 / `--goto` 打开文件视图   | 字段逐字解析，未接打开动作                       | 打开动作属 UI 单元           |
| `--file-chmod` 只读位恢复          | 未实现                                           | Qt 无跨平台 POSIX mode 等价  |
| `add-mcp` 定义落库                 | 字段逐字解析，落库不在 CLI 分发                  | 落库由 MCP contribution 承载 |

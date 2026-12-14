# Editor 本体路线：vendored Scintilla 承载（editor-qt-parity）

> 状态：决策记录 + 差距盘点 + 分期路线｜基线 `microsoft/vscode` tag `1.148.0`（`661626d0e72f97806550790a98fb87116c9db825`）｜关联 Issue IL2SDB（CLI 层）、`vscode-alignment.md`（A/W 表）、`architecture.md` §目录归属

## 0. 战略决策（owner 确认）

**editor 本体不采用 monaco-editor 嵌入。**

- 排除项一：monaco-editor / 任何 WebView 嵌入（不引入 Web 层与第二渲染管线）。
- 排除项二：`QTextEdit/QTextDocument` 充当编辑器本体（封装过深，无法对位基准 view 层事件流与布局管线）。
- **定案载体：vendored Scintilla + Lexilla**（`src/3rdparty/scintilla`、`src/3rdparty/lexilla`，不改其内部实现），封装层 `src/minimal/editor/browser/{widget,contrib}/scintilla/`（`ps_editor_scintilla`，随产品目标链接）。手写 `QPlainTextEdit` 编辑器整条线已在 W51 退役，产品只有这一份文本编辑器。

> 与 `plot-backends-benchmark.md` 的自绘结论不冲突：**绘图/编辑器外框**自绘，**文本编辑内核**用 Scintilla 消息式承载——二者各按其域选型。

## 1. 对位口径

基准 editor 是**自绘 canvas**；本仓内核是 **Scintilla 消息式（SCI_\*）**。这是铁律允许的**载体差异**，登记规则沿用 `vscode-alignment.md`：

- **机制与命名逐字对位**：命令 id（`actions.find`）、设置键（`editor.minimap.*`）、类名（`ScintillaEditorWidget` 对位 `codeEditor` 层契约）、调用路径（`trigger(source, handlerId, payload)`）与基准一致；
- **内核自带的能力不重复造**：文本缓冲、undo/redo、lexer 高亮、正则查找由 Scintilla/Lexilla 承载（基准对应 `common/model`、`undoRedo`、tokenization、find 前端），本仓只做契约层（`ScintillaTextModel` 对位 `ITextModel` 契约）；
- **内核没有的能力宿主自绘**：minimap 经 `SCI_GETSTYLEDTEXT` 自绘缩略图、sticky scroll 自绘（对位基准 viewParts），语义与基准一致；
- **承载差异如实登记**：JS RegExp→Scintilla POSIX 正则、多选区→单区间、encoding 固定 UTF-8（未接入保存编码转换——记未实现不虚标）。

## 2. 差距盘点（1.148.0 vs 本仓）

基准 `src/vs/editor`（生产代码 ≈725 文件）：core 35 / model 43 / languages 20 / services 34 / browser 154（widget 41）/ contrib 342 / standalone ~29。本仓 `src/minimal/editor` 现有 53 文件：

| 本仓现有 | 对位基准 |
| --- | --- |
| `common/core`（position/range/selection/dimension） | `editor/common/core` 35 文件（子集，语义已对位） |
| `common/model.h` + `ScintillaTextModel` | `editor/common/model`（内核承载 + 契约层） |
| `common/cursor*`、`cursorMoveCommands` | `editor/common/cursor`（子集） |
| `common/symbols`、codeLensModel、outlineModel、Builtin*Provider | `contrib/documentSymbols`、`codeLens`（按需子集） |
| `widget/scintilla`：EditorWidget/FindWidget/Minimap/StickyScroll/Breadcrumbs/ViewModel/LexerFactory | `browser/widget` 41 + `contrib/find`、`minimap`、`stickyScroll`、`breadcrumbs` |
| `contrib/scintilla`：Contribution + Provider | `workbench/contrib/codeEditor/browser`（注册面） |

**结构性空缺**（基准有、本仓无）：suggest/hover/goto-definition/rename、folding、bracket matching（高亮有色化已起步）、inlay hints、diff editor、multi-cursor、snippet、format on type、parameter hints、content widgets/zone widgets 通用设施、`common/services` 服务层（model service/language feature service 等对位）。

## 3. 分期路线（ contrib 逐个移植，同 driver 模式）

- **E0 契约补全（无 GUI，可随时开工）**：`common/services`（34 对位：model service、language service、resolver 等）+ `common/core` 补差集。headless 单测逐字断言。
- **E1 contrib 铺开**：按产品优先级逐个移植，单元独立、验收独立：folding → goto-definition → bracket matching 补全 → hover → suggest → rename。每个单元：同名同路径 + ctest + `--shot` 截图回归（复用 `--shot`/`BrowserWindowDriver`）。
- **E2 diff editor**：Scintilla 双窗格承载基准 `diffEditor`（对位 `contrib/diffEditor`），依赖 E1 的选区/滚动机制成熟。
- **E3 语言生态**：Lexilla lexer 覆盖面扩展 + `common/languages` 契约对位（20），随产品语言需要拉起。

## 4. 反向依赖登记

editor 拉起 contrib 会倒逼 platform 服务补齐（本仓 platform 覆盖 ≈2.5%），按需逐字对位、不预先空壳：`contextkey`（已有）、`theme`、`configuration`（已有）、`keybinding`、`instantiation`（DI）、`notifications`。

## 5. 验收口径（沿用全仓口径）

Release ctest 全绿 + `--stage ci` FAIL=0 + clang-format 23.1.5 + clang-tidy 增量 0 finding；每个移植单元在对位表登记基准文件 + 行号；E1 起每单元附 `tests/automation/*.json` 截图回归。

## 6. 维护约定

本文档只记决策与路线；**逐文件对位表**按 `vscode-alignment.md` A 表口径由 PM 维护，本文档不复制。渲染层已定案（§0），后续变更需回填依据。

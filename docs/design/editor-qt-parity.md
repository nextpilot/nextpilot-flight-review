# Editor 本体路线：vendored Scintilla 承载（editor-qt-parity）

> 状态：决策记录（已定案）＋差距盘点存档（**非当期排期**——owner 2026-12-15 确认：现有 editor 功能已够用，C1–C3 缺项不着急，作为后续按需拉起的底账保留）｜基线 `microsoft/vscode` tag `1.148.0`（`661626d0e72f97806550790a98fb87116c9db825`）｜关联 Issue IL2SDB（CLI 层）、`vscode-alignment.md`（A/W 表）、`architecture.md` §目录归属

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

## 2. 差距盘点（2026-12-15 逐单元审计，1.148.0 vs 本仓）

基准 `src/vs/editor`（生产代码 ≈725 文件）：core 35 / model 43 / languages 20 / services 34 / browser 154（widget 41）/ contrib 60 单元 342 文件 / standalone ~29。本仓 `src/minimal/editor` 现有 53 文件。**Scintilla 内核承载引擎层（文本缓冲 / undo-redo / 正则查找 / lexer 高亮），不需自研；外围机制层逐单元对位。**

### 2.1 已对位（7 单元，真实功能）

find（`ScintillaFindWidget`，四开关对位）、documentSymbols/outline（`outlineModel` + `BuiltinDocumentSymbolProviders`）、codeLens（`codeLensModel` + `BuiltinCodeLensProvider`）、stickyScroll（`StickyScrollWidget`）、breadcrumbs（`BreadcrumbsWidget`/Picker）、tokenization（`languages/supports` 子集 + `LineSymbolScanner`）、core/cursor 子集（position/range/selection/dimension/`cursorMoveCommands`）。

### 2.2 缺项（≈54/60 单元，四档）

| 档 | 单元数 | 内容（括号为基准文件数） | ≈文件数 |
| --- | ---: | --- | ---: |
| **C1 产品需要，应排期** | 23 | folding(13)、hover(26)、suggest(24)、codeAction(12)、gotoSymbol(10)、linesOperations(8)、parameterHints(5)、quickAccess(5)、comment(5)、indentation(5)、gotoError(4)、format(3)、wordOperations(3)、editorState(3)、rename(2)、cursorUndo(2)、multiCursor(2)、links(2)、linkedEditing(2)、bracketMatching 补全（现仅 bracketColorization 着色）、zoneWidget(1)+peekView(1)（浮层设施）、clipboard 对位补全(1) | ~145 |
| **C2 按需/低优先** | 26 | snippet(9)、semanticTokens(7)、smartSelect(4)、wordHighlighter(4)、dnd+dropOrPasteInto(12)、inlayHints(5)、unicodeHighlighter(2)、inPlaceReplace(2)、caretOperations(4)、wordPartOperations(3)、lineSelection(2)、insertFinalNewLine(2)、placeholderText(2)、middleScroll(2)、contextmenu(1)、fontZoom(1)、message(2)、readOnlyMessage(1)、unusualLineTerminators(1)、anchorSelect(1)、sectionHeaders(1)、longLinesHelper(1)、inlineProgress(1)、toggleTabFocusMode(1) | ~73 |
| **C3 大型独立工程** | 3 | diff editor 整线（contrib/diffEditor 3 + structuralDiff 3 + diffEditorBreadcrumbs 1 + workbench 侧 diff 页）、inlineCompletions(69，AI 补全，产品暂无需求)、colorPicker(23) | ~97 |
| **C4 载体差异不适用** | 2 | gpu(1，Qt 无 GPU canvas)、floatingMenu(2，Copilot 浮层) | 3 |

### 2.3 非 contrib 层结构性缺口

- `common/services`：基准 34 文件，本仓仅 `resolverService.h` 1 个——model service / language service / marker service 等全缺；
- `browser/services`：基准 9 文件，本仓仅 `contribution.h` 1 个——codeEditorService 等缺；
- `common/languages`：基准 20 文件，本仓 `languageService` + supports 子集。

## 3. 分期路线（存档，非当期排期）

> 本节仅作为将来按需拉起时的排序参考，当前不投入；触发条件由 owner 届时指定。

- **E0 契约补全（无 GUI，可随时开工）**：`common/services`（34 对位：model service、language service、resolver 等）+ `common/core` 补差集。headless 单测逐字断言。
- **E1 contrib 铺开（C1 档 ~145 文件，23 单元）**：按依赖序逐个移植，单元独立、验收独立：zoneWidget/peekView（浮层设施，多单元的地基）→ folding → gotoSymbol/gotoError → bracketMatching 补全 → linesOperations/wordOperations/cursorUndo/comment/indentation/format（纯消息级，量小先行）→ hover → parameterHints → suggest → rename → codeAction → links/linkedEditing → quickAccess。每个单元：同名同路径 + ctest + `--shot` 截图回归（复用 `--shot`/`BrowserWindowDriver`）。
- **E2 diff editor**：Scintilla 双窗格承载基准 `diffEditor`（对位 `contrib/diffEditor`），依赖 E1 的选区/滚动机制成熟。
- **E3 语言生态**：Lexilla lexer 覆盖面扩展 + `common/languages` 契约对位（20），随产品语言需要拉起。

## 4. 反向依赖登记

editor 拉起 contrib 会倒逼 platform 服务补齐（本仓 platform 覆盖 ≈2.5%），按需逐字对位、不预先空壳：`contextkey`（已有）、`theme`、`configuration`（已有）、`keybinding`、`instantiation`（DI）、`notifications`。

## 5. 验收口径（沿用全仓口径）

Release ctest 全绿 + `--stage ci` FAIL=0 + clang-format 23.1.5 + clang-tidy 增量 0 finding；每个移植单元在对位表登记基准文件 + 行号；E1 起每单元附 `tests/automation/*.json` 截图回归。

## 6. 维护约定

本文档只记决策与路线；**逐文件对位表**按 `vscode-alignment.md` A 表口径由 PM 维护，本文档不复制。渲染层已定案（§0），后续变更需回填依据。

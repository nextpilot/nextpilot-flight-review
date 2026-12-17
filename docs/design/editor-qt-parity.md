# Editor 本体路线：vendored Scintilla 承载（editor-qt-parity）

> 状态：已定案的承载方案 ＋ 逐文件差距审计底账（非当期排期：现有 editor 功能已够用，缺项按需拉起）｜基线 `microsoft/vscode` tag `1.148.0`（commit `661626d0e72f97806550790a98fb87116c9db825`）
>
> 审计方法：基准侧 `git ls-tree -r --name-only 1.148.0 src/vs/editor/**` 全量枚举（*.ts）；本仓侧 `find src/minimal/editor` 全量枚举 + 逐关键词回查排除假命中。文件数为该口径实测，行号级对位由 `vscode-alignment.md` A 表口径承载。

## 0. 战略决策（owner 确认）

**editor 本体不采用 monaco-editor 嵌入。**

- 排除项一：monaco-editor / 任何 WebView 嵌入（不引入 Web 层与第二渲染管线）。
- 排除项二：`QTextEdit/QTextDocument` 充当编辑器本体（封装过深，无法对位基准 view 层事件流与布局管线）。
- **定案载体：vendored Scintilla + Lexilla**（`src/3rdparty/scintilla`、`src/3rdparty/lexilla`，不改其内部实现），封装层 `src/minimal/editor/browser/{widget,contrib}/scintilla/`（`ps_editor_scintilla`，随产品目标链接）。手写 `QPlainTextEdit` 编辑器已退役，产品只有这一份文本编辑器。

> 与 `plot-backends-benchmark.md` 的自绘结论不冲突：**绘图/编辑器外框**自绘，**文本编辑内核**用 Scintilla 消息式承载——二者各按其域选型。

## 1. 对位口径

基准 editor 是**自绘 canvas**；本仓内核是 **Scintilla 消息式（SCI\_\*）**。这是铁律允许的**载体差异**，登记规则沿用 `vscode-alignment.md`：

- **机制与命名逐字对位**：命令 id（`actions.find`）、设置键（`editor.minimap.*`）、类名、调用路径（`trigger(source, handlerId, payload)`）与基准一致；
- **内核自带的能力不重复造**：内核承载映射表列出这些能力；
- **内核没有的能力宿主自绘**：minimap 经 `SCI_GETSTYLEDTEXT` 自绘缩略图、sticky scroll 自绘（对位基准 viewParts），语义与基准一致；
- **承载差异如实登记**：JS RegExp→Scintilla POSIX 正则、多选区→单区间、encoding 固定 UTF-8（未接入保存编码转换——记未实现不虚标）。
- **对位止于契约，不止于实现**：基准 `editor/browser` 的自绘渲染栈（`view`、`viewParts`、`widget`、`gpu`、`controller`、`config`、`services`）与 monaco 入口（`editor.main`、`editor.all`、`editor.worker.start`）是 canvas/DOM 专属管线，Scintilla 载体不复刻其内部实现；这些路径上的本仓文件只为被引用的契约服务，零引用即删，不按件补。2026-12-17 已按此口径清掉 324 个零引用骨架件（含同目录短名 include 解析后剩余的 10 件）。

## 2. 差距总览

基准 `src/vs/editor` 生产代码 ≈725 文件：core 35 / model 43 / languages 20 / services 34 / browser 154（widget 41）/ contrib 60 单元 342 文件 / standalone ~29。本仓 `src/minimal/editor` 现有 400 个 `.h`/`.cpp`：Scintilla 承载层 12 件、其余为契约与贡献件，其中 180 件仍是机械对位生成的契约骨架（首行标注基准锚点，成员以 `std::any` 等保守类型占位，载体差异待各自功能立项时收实）。真实覆盖 **7/60 个 contrib 单元** + core 契约子集 4/35 + services 1/34。

| 层               |             基准 |                                                                                    本仓 |                                    缺项 |
| ---------------- | ---------------: | --------------------------------------------------------------------------------------: | --------------------------------------: |
| contrib          | 60 单元 342 文件 |                                                                                  7 单元 |            ≈54 单元 / ≈315 文件（四档） |
| common/core      |               35 |                                                                                       4 |                            31（逐文件） |
| common/services  |               34 | 4 件承载（resolverService、languageService 合并承载 registry/associations、model 契约） |                            30（逐文件） |
| common/model     |               43 |                                                      契约层（ITextModel/ITextSnapshot） |                  内核承载，仅补契约差集 |
| common/languages |               20 |                                            languageService + supports/tokenization 子集 |                    待产品语言需要时盘点 |
| browser/services |                9 |                                                                     1（contribution.h） |               8（codeEditorService 等） |
| browser/widget   |               41 |                                                                 Scintilla 承载 + 自绘件 | 基准 widget 设施随对应 contrib 一起评估 |

## 3. Scintilla 内核承载映射表（"不自研"的逐项依据）

| 基准能力                                           | 基准落点                                          | 本仓承载                                                                                                             |
| -------------------------------------------------- | ------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------- |
| 文本缓冲/文档模型（piece tree、dispose、语言过滤） | `common/model/*`（43 文件）                       | Scintilla `SC_DOCUMENTOPTION_*` / `SCI_*` 缓冲；本仓 `ScintillaTextModel` 承载 `ITextModel` 契约（`common/model.h`） |
| undo/redo 栈                                       | 基准 `platform/undoRedo`                          | `SCI_UNDO/SCI_REDO`；`ScintillaTextModel::undo/redo`                                                                 |
| 词法高亮                                           | `common/languages` + tokenization 管线            | Lexilla lexer（`ScintillaLexerFactory`）+ `SCI_SETILEXER`                                                            |
| 正则查找内核                                       | `contrib/find` 的匹配计算                         | `SCFIND_MATCHCASE/WHOLEWORD/REGEXP`                                                                                  |
| 行操作/缩进内核                                    | `contrib/linesOperations`、`indentation` 部分计算 | `SCI_LINEDUPLICATE`、`SCI_SETINDENT`、`SCI_SETUSETABS` 等消息                                                        |
| 词边界判定                                         | `core/wordCharacterClassifier`、`wordHelper`      | `SCI_WORDRANGE`/`SCI_WORDLEFT...` 消息族（契约层补全时再对齐基准语义）                                               |
| 视口/滚动/字形度量                                 | `browser/widget`（41）的 view 管线                | Scintilla 视口模型（`SCI_SETXOFFSET`、`SCI_LINESCROLL`…）                                                            |

> 已自绘替代的三个件：minimap（基准 Scintilla 无对应，经 `SCI_GETSTYLEDTEXT` 自绘）、sticky scroll（`StickyScrollWidget`）、breadcrumbs（`BreadcrumbsWidget`/Picker，含 `breadcrumbs.useQuickPick` 装配）。

## 4. 服务层逐文件审计（无 GUI、headless 可测）

### 4.1 `common/core`：31/35 缺

已有（4）：`position.h`、`range.h`、`selection.h`、`2d/dimension.h`（对位 `position.ts`/`range.ts`/`selection.ts`/`2d/dimension.ts`）。

缺项（31），按依赖序分四组：

| 组                             | 文件（基准相对 `editor/common/core/`）                                                                                                                                                                                                          | 说明                                                                                            |
| ------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------- |
| ① 纯数据结构（零依赖，最先补） | `2d/point`、`2d/rect`、`2d/size`、`ranges/offsetRange`、`ranges/lineRange`、`ranges/columnRange`、`ranges/rangeSingleLine`、`ranges/rangeMapping`、`misc/eolCounter`、`misc/rgba`、`misc/textModelDefaults`、`text/textLength`、`stringBuilder` | 13 文件；结构体 + 小算法，逐字移植成本最低                                                      |
| ② 字符/词分类器                | `characterClassifier`、`wordCharacterClassifier`、`wordHelper`、`cursorColumns`                                                                                                                                                                 | 4 文件；CJK/词界判定，含基准全量 Unicode 表                                                     |
| ③ 编辑描述层                   | `editOperation`、`edits/edit`、`edits/textEdit`、`edits/lineEdit`、`edits/arrayEdit`、`edits/lengthEdit`、`edits/stringEdit`                                                                                                                    | 7 文件；Edits 面板、多方编辑的基础类型，依赖①                                                   |
| ④ 文本↔偏移变换                | `text/abstractText`、`text/positionToOffset`、`text/positionToOffsetImpl`、`text/getPositionOffsetTransformerFromTextModel`、`textChange`、`misc/indentation`、`editorColorRegistry`                                                            | 7 文件；依赖①③；`editorColorRegistry` 需先查平台 theme 层是否已有等价（可能有，落位时归并对位） |

### 4.2 `common/services`：30/34 缺

已有 4 件承载：

- `resolverService.h`（对位 `resolverService.ts`）；
- `languageService.{h,cpp}`（489 行）——**合并承载**基准 `languageService.ts`（167 行）+ `languagesRegistry.ts`（367 行）+ `languagesAssociations.ts`（268 行）+ workbench 层 `WorkbenchLanguageService`：registerLanguage / registry / 按扩展名·文件名·MIME·别名反查 / `guessLanguageIdByFilepathOrFirstLine`（plaintext 回落）/ `files.associations` 重建 / icon 声明 / onDidChange，方法名逐条对位基准；
- `common/editorCommon.h` + `common/model.h`——承载基准 `model.ts` 契约子集（ITextModel/ITextSnapshot），本体不重复立文件。

缺项（30），按处理方式分三类：

| 类                          | 文件（基准相对 `editor/common/services/`）                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  | 处理                                                                                                                                                                    |
| --------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **要补（服务层真缺，≈19）** | `modelService`、`inMemoryTextModelService`、`modelUndoRedoParticipant`、`languageFeaturesService`、`languageFeatures`（provider 注册面：suggest/hover/codeAction/rename 接入点，后续接入时补）、`languageFeatureDebounce`、`markerDecorations`、`markerDecorationsService`、`textResourceConfiguration`、`textResourceConfigurationService`、`getIconClasses`、`completionsEnablement`、`findSectionHeaders`、`unicodeTextModelHighlighter`、`semanticTokensDto`、`semanticTokensStyling`、`semanticTokensStylingService`、`semanticTokensProviderStyling`、`editorBaseApi` | headless 单测逐字断言；`getIconClasses` 依赖 theme 层，`semanticTokens*` 依赖语言生态，可滞后到对应 contrib 立项时再补                                                  |
| **载体差异合并承载（≈7）**  | `editorWebWorker`、`editorWebWorkerMain`、`editorWorkerHost`、`editorWorker`、`textModelSync/textModelSync.impl`、`textModelSync/textModelSync.protocol`、`languageFeatureDebounce` 之外的 debounce 承载                                                                                                                                                                                                                                                                                                                                                                    | Qt 单进程无 Web Worker/IPC protocol：worker 系列以同步直调承载（登记差异，不立同名文件或立同名契约头注明同步承载）；textModelSync 依赖 sharing 通道，产品无远端场景暂缓 |
| **不适用（≈4）**            | `treeSitter/treeSitterLibraryService`、`treeSitter/treeSitterThemeService`、`treeViewsDnd`、`treeViewsDndService`                                                                                                                                                                                                                                                                                                                                                                                                                                                           | 无 treeSitter；treeViews DnD 服务归 workbench tree 层，本仓树组件另有承载                                                                                               |

### 4.3 结论

真实工作量 = ①②③④ 四组 core（31 文件）+ A 类 services（≈19 文件，其中可再滞后 4 项）≈ **46 文件**，全部 headless 可测；不触碰 GUI 与内核。这是缺项里性价比最高的一批（纯算法/契约，零 UI 风险），但**按 owner 决策当前不排期**，仅在对应 contrib 立项时按需先补其依赖的组。

## 5. contrib 层四档缺项（60 单元口径）

### 5.1 已对位（2026-12-15 通读代码核实）

| 单元                                     | 本仓落点（文件级）                                                                                                                                                      | 对位基准                                             |
| ---------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------- |
| find                                     | `ScintillaFindWidget`（四开关对位 `findOptionsWidget`）；命令 `actions.find`/`editor.action.startFindReplaceAction`（`editor/contrib/find/browser/findController.cpp`） | `contrib/find`（14）                                 |
| folding（内核+交互）                     | Lexilla `Fold()` 层级 + 7 折叠 marker + 折叠栏点击 `SCI_FOLDLINE` toggle（`ScintillaEditorWidget.cpp:782-823`）；**命令面缺**（foldAll/unfoldAll）                      | `contrib/folding`（13）的内核与交互                  |
| documentSymbols                          | `outlineModel` + `BuiltinDocumentSymbolProviders` + `documentSymbols.h`                                                                                                 | `contrib/documentSymbols`（3）                       |
| codeLens                                 | `codeLensModel` + `BuiltinCodeLensProvider`（annotation 渲染 + 点击 reveal）                                                                                            | `contrib/codelens`（4）                              |
| stickyScroll                             | `StickyScrollWidget` + `stickyScrollModel`                                                                                                                              | `contrib/stickyScroll`（8）                          |
| breadcrumbs                              | `BreadcrumbsWidget`/`BreadcrumbsPickerWidget`/`breadcrumbModel`，含 `breadcrumbs.useQuickPick` 装配与 `breadcrumbs.copyPath`                                            | `contrib/breadcrumbs`                                |
| contextmenu                              | `contextMenuEvent` → EditorContext 菜单 + `showEditorContextMenu`（对位 `contextmenu.ts:145` showContextMenu）                                                          | `contrib/contextmenu`（1）                           |
| clipboard 命令                           | Cut/Copy/Paste/SelectAll 命令 id 逐字注册（`workbench.contribution.cpp:287-296`），走 `trigger(source, handlerId, payload)`                                             | `contrib/clipboard`（1）+ `coreCommands` 四命令      |
| gotoSymbol（部分）                       | `editor.action.revealSymbol`（lens/outline 消费）；**缺** gotoDefinition/Ctrl+Click 链                                                                                  | `contrib/gotoSymbol`（10）                           |
| tokenization（子集）                     | `languages/supports/tokenization` + `LineSymbolScanner`                                                                                                                 | `contrib/tokenization`（1）+ `common/languages` 部分 |
| core/cursor（子集）                      | `common/core` 4 件 + `cursorCommon`/`cursorEvents`/`cursor/cursorMoveCommands`                                                                                          | `common/cursor` + core 子集                          |
| 语言声明                                 | `contributes.languages` 对位完整：22 个内置语言 id/后缀/别名/MIME/Seti 图标（`workbench/contrib/files/browser/files.contribution.cpp`）                                 | 基准内置语言声明                                     |
| 行号/EOL/encoding/缩进                   | `editor.lineNumbers` relative/interval、`setEol/setEncoding/setIndentation` 真实可切换                                                                                  | widget 渲染 + `editorStatus` 交互面                  |
| bracketMatching（着色/跳转/选到/删括号） | `contrib/bracketMatching/browser/bracketMatching.cpp`（indicator 槽 10 + 三动作）                                                                                       | `contrib/bracketMatching`（3）                       |
| wordHighlighter                          | `contrib/wordHighlighter/browser/wordHighlighter.cpp`（光标处词 occurrence 高亮，indicator 槽 11；`editor.action.wordHighlight.next`/`.prev`/`.trigger` 三动作）        | `contrib/wordHighlighter`（4）                       |

### 5.2 缺项四档（≈52 单元 / ≈310 文件）

| 档                   | 单元数 | 内容（括号＝基准文件数）                                                                                                                                                                                                                                                                                                                                                                                                                     | ≈文件数 |
| -------------------- | -----: | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------: |
| **产品需要，应排期** |     20 | hover(26)、suggest(24)、codeAction(12)、gotoSymbol 命令面（gotoDefinition/Ctrl+Click，10）、linesOperations(8)、parameterHints(5)、quickAccess(5)、comment(5)、indentation 命令面（detectIndent/转换，5）、gotoError(4)、format(3)、wordOperations(3)、editorState(3)、rename(2)、cursorUndo(2)、multiCursor(2，单选区承载)、links(2)、linkedEditing(2)、zoneWidget(1)+peekView(1)（浮层设施，多单元地基）、folding 命令面（内核已承载交互） |    ~140 |
| **按需/低优先**      |     24 | snippet(9)、semanticTokens(7)、smartSelect(4)、dnd+dropOrPasteInto(12)、inlayHints(5)、unicodeHighlighter(2)、inPlaceReplace(2)、caretOperations(4)、wordPartOperations(3)、lineSelection(2)、insertFinalNewLine(2)、placeholderText(2)、middleScroll(2)、fontZoom(1)、message(2)、readOnlyMessage(1)、unusualLineTerminators(1)、anchorSelect(1)、sectionHeaders(1)、longLinesHelper(1)、inlineProgress(1)、toggleTabFocusMode(1)           |     ~72 |
| **大型独立工程**     |      3 | diff editor 整线（contrib/diffEditor 3 + structuralDiff 3 + diffEditorBreadcrumbs 1 + workbench 侧 diff 页）、inlineCompletions(69，AI 补全，产品暂无需求)、colorPicker(23)                                                                                                                                                                                                                                                                  |     ~97 |
| **载体差异不适用**   |      2 | gpu(1，Qt 无 GPU canvas)、floatingMenu(2，Copilot 浮层)                                                                                                                                                                                                                                                                                                                                                                                      |       3 |

依赖注记：「产品需要」档里 zoneWidget/peekView 是 hover/gotoError/peek 系的地基，先行；multiCursor 受"多选区→单区间"载体差异约束，逐字对位仅指命令 id/入口，选区语义按单区间登记差异。

## 6. 分期路线（存档，非当期排期）

> 本节仅作为将来按需拉起时的排序参考，当前不投入；触发条件由 owner 届时指定。

- **服务层契约补全（headless）**：服务层的 ≈49 文件；成本最低、零 UI 风险，任何 contrib 立项前先补其依赖组。
- **contrib 铺开（产品需要档 ~145 文件，23 单元）**：zoneWidget/peekView → folding → gotoSymbol/gotoError → bracketMatching 补全 → linesOperations/wordOperations/cursorUndo/comment/indentation/format（消息级小单元先行）→ hover → parameterHints → suggest → rename → codeAction → links/linkedEditing → quickAccess。每单元：同名同路径 + ctest + `--shot` 截图回归（复用 `--shot`/`BrowserWindowDriver`）。
- **diff editor**：Scintilla 双窗格承载基准 `diffEditor`，依赖 contrib 铺开的选区/滚动机制成熟。
- **语言生态**：Lexilla lexer 覆盖面扩展 + `common/languages` 契约对位（20），随产品语言需要拉起。

## 7. 反向依赖登记

editor 拉起 contrib 会倒逼 platform 服务补齐（本仓 platform 覆盖 ≈2.5%），按需逐字对位、不预先空壳：`contextkey`（已有）、`theme`（`getIconClasses`/`editorColorRegistry` 先查此层）、`configuration`（已有）、`keybinding`、`instantiation`（DI）、`notifications`。

## 8. 验收口径（沿用全仓口径）

Release ctest 全绿 + `--stage ci` FAIL=0 + clang-format 23.1.5 + clang-tidy 增量 0 finding；每个移植单元在对位表登记基准文件 + 行号；每单元附 `tests/automation/*.json` 截图回归。

## 9. 维护约定

本文档只记决策、内核承载依据与逐文件缺项底账；**逐文件对位表**（含基准行号）按 `vscode-alignment.md` A 表口径由 PM 维护，本文档不复制。决策与载体差异变更需回填本文档。

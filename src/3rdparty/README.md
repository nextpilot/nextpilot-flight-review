# src/3dparty — 锁版本三方库

- `jkqtplotter/`：JKQTPlotter（submodule + 最小 patch），画布首选（D3）
- `ads/`：Qt Advanced Docking System，`CMakeLists.txt` 改嵌入构建、`DockManager.cpp` 修析构 vptr；门禁在册
- `lua/`：Lua 5.5.1 源码 1:1 引入，零补丁（MIT）；门禁在册
- `saribbon/`：SARibbon 2.9.7（`959e20491`），一条 Gallery 弹窗补丁（上游 PR #165）；门禁在册
- `doctest/`：doctest 2.4.11 单头文件（MIT），仅测试目标使用；门禁在册
- `mavlink/`：`generated/` 是代码生成物，不在门禁内
- `scintilla/`：Scintilla 5.6.9 Qt 端口 + 核心（HPND）；`compat/QTextCodec` 旁路补丁替代 Qt6Core5Compat；工作室内编辑器贡献链接
- `lexilla/`：Lexilla 5.6.0（HPND），仅 Lua / Python lexer + lexlib；与 Scintilla 配套

规则：只收锁版本的库；Qwt / Qt Charts / Qt Graphs / QCustomPlot 不进入（D3b / D12）。入库即登记 `VENDOR.md` + `vendor.sha256`，由 `tools/ci/check-3rdparty-vendoring.py` 校验。
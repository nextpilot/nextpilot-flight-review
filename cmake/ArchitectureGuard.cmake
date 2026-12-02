# ArchitectureGuard.cmake —— 三条铁律的 configure 期硬守卫（A4a）。
#
# 与 LibBoundaryGuard / LayerContractGuard / WorkbenchLinkGuard 互补：那三个查库边界、
# 层契约、工作台链接面；本守卫查**源码级 include 越界与文件夹归属**，专治"纸面合规、
# 源码偷编"的破口（如 LuaEditor 曾靠 ps_context 传递偷编 #include "Dataset.h"）。
#
# 违规一律 FATAL_ERROR——编译还没开始就红，不靠人工纪律。
# 宁可漏报不可误报：先剥离注释再扫描；工作台接口层（minimal/workbench/common/include）
# 只开抽象接口，只有具体业务头与容器实现头才拦。

get_filename_component(_PS_ARCH_GUARD_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# 读取文件并剥离 // 与 /* */ 注释，返回扫描文本。
function(_ps_arch_strip_comments _path _out)
  file(READ "${_path}" _txt)
  string(REGEX REPLACE "//[^\n\r]*" "" _scan "${_txt}")
  string(REGEX REPLACE "/\\*[^\n\r]*\\*/" "" _scan "${_scan}")
  set(${_out} "${_scan}" PARENT_SCOPE)
endfunction()

function(_ps_arch_guard_includes)
  # 规则表：目录 glob → 禁止的 include 正则 → 说明。目录按现结构（minimal/、contrib/）。
  # 1) 空工作台 minimal/**：零业务 include（铁律1）
  # 2) 通用控件库 base/browser/ui：零业务 include（可给第三方复用）
  # 3) 工作台接口层 workbench/common/include：不得 include 业务/容器实现头（铁律2）
  set(_rules
    # 1) 空工作台（铁律1）：minimal/** 全树零业务 include。目录口径按 A0-M7n 的现结构，
    #    历史 application/gui/shell|parts 规则已随目录迁走而失效。
    "minimal/*|Dataset[.]h|空工作台禁止 include Dataset.h（业务数据）"
    "minimal/*|DatasetRegistry[.]h|空工作台禁止 include DatasetRegistry.h（业务数据）"
    "minimal/*|SourceRegistry[.]h|空工作台禁止 include SourceRegistry.h（业务数据）"
    "minimal/*|IngestPipeline[.]h|空工作台禁止 include IngestPipeline.h（业务摄取）"
    "minimal/*|Transform[.]h|空工作台禁止 include Transform.h（业务变换）"
    "minimal/*|IMessageParser[.]h|空工作台禁止 include 解析器接口"
    "minimal/*|Toolbox[.]h|空工作台禁止 include toolbox 头"
    "minimal/*|ExtensionRegistry[.]h|空工作台禁止 include 扩展注册表头（贡献由装配期注入）"
    # 2) 通用控件库 minimal/base/browser/ui：零业务 include（可给第三方复用）
    #    A0-M7n 修正：这里必须带 minimal/ 前缀——它的物理落点也是 src/minimal/ 之下，
    #    写成顶层 base/browser/ui/* 会匹配 0 个文件（规则静默失效，见评审阻断项）。
    "minimal/base/browser/ui/*|Dataset[.]h|通用控件库禁止 include Dataset.h（走能力注入采样）"
    "minimal/base/browser/ui/*|SourceRegistry[.]h|通用控件库禁止 include SourceRegistry.h"
    "minimal/base/browser/ui/*|Transform[.]h|通用控件库禁止 include Transform.h"
    "minimal/base/browser/ui/*|ExtensionRegistry[.]h|通用控件库禁止 include 扩展注册表"
    # 3) 工作台接口层 minimal/workbench/common/include：只开接口，禁止把业务/容器实现拉回来
    "minimal/workbench/common/include/*|DatasetRegistry[.]h|工作台接口层禁止 include 数据集仓库头"
    "minimal/workbench/common/include/*|SourceRegistry[.]h|工作台接口层禁止 include 数据源仓库头"
    "minimal/workbench/common/include/*|ExtensionRegistry[.]h|工作台接口层禁止 include 扩展注册表头"
    "minimal/workbench/common/include/*|TransformHub[.]h|工作台接口层禁止 include 变换 hub 头"
    "minimal/workbench/common/include/*|IngestPipeline[.]h|工作台接口层禁止 include 摄取管道头"
    "minimal/workbench/common/include/*|Toolbox[.]h|工作台接口层禁止 include toolbox 头"
    # 4) 业务扩展包同样的反向硬线：不许伸手到工作台实现（只许链 ps_minimal 公开面）
    "contrib/*|SARibbonMainWindow[.]h|业务包禁止 include 工作台外壳实现（只许 ps_minimal 公开面）"
  )
  set(_scanned_files "")
  foreach(_rule IN LISTS _rules)
    string(REPLACE "|" ";" _parts "${_rule}")
    list(GET _parts 0 _glob)
    list(GET _parts 1 _rx)
    list(GET _parts 2 _why)
    file(GLOB_RECURSE _files
      "${_PS_ARCH_GUARD_ROOT}/src/${_glob}.cpp"
      "${_PS_ARCH_GUARD_ROOT}/src/${_glob}.h")
    # 逐规则计覆盖：任何一条规则映射到 0 个文件，都说明 glob 与现目录脱节。
    # 只看总数会被 `minimal/*` 一条规则掩盖，必须按规则判。
    list(LENGTH _files _rule_files)
    if(_rule_files EQUAL 0)
      message(FATAL_ERROR
        "[架构守卫/include] 规则覆盖为 0 个文件：src/${_glob}.[cpp|h]\n"
        "  规则: ${_why}\n"
        "  这条规则永远不会命中——目录改名/写错时守卫会静默失效。请按现目录修正 glob。")
    endif()
    foreach(_f IN LISTS _files)
      list(APPEND _scanned_files "${_f}")
      _ps_arch_strip_comments("${_f}" _scan)
      if(_scan MATCHES "#[ \t]*include[ \t]*[\"<][^\n\"<>]*${_rx}")
        message(FATAL_ERROR
          "[架构守卫/include] ${_f}\n  ${_why}。\n"
          "  命中禁止模式: ${_rx}")
      endif()
    endforeach()
  endforeach()
  # 扫描文件数为 0 = 规则 glob 未覆盖任何文件（目录改名后规则静默失效），按失效处理。
  if(_scanned_files)
    list(REMOVE_DUPLICATES _scanned_files)
  endif()
  list(LENGTH _scanned_files _n)
  list(LENGTH _rules _nrules)
  set(_ps_arch_includes_scan ${_n} PARENT_SCOPE)
  set(_ps_arch_includes_rules ${_nrules} PARENT_SCOPE)
endfunction()

function(_ps_arch_guard_folder_ownership)
  # 空工作台只允许自己的工作台文件；业务对话框/业务控件一律归 contrib 的扩展包。
  # 用文件名黑名单（这些类已迁出，残留即归属错位）。A0-M7n：glob 从已不存在的
  # application/gui/shell/* 改到现 minimal/** 全树。
  set(_forbidden_names
    "ImportDialog" "ReportExporter" "LuaEditor" "ProtocolEditorDialog"
    "ProtocolInspectorDialog" "TransformEditorDialog" "TransformField"
    "FilterEditorDialog" "TransformScriptDialog")
  file(GLOB_RECURSE _shell_files
    "${_PS_ARCH_GUARD_ROOT}/src/minimal/*.cpp"
    "${_PS_ARCH_GUARD_ROOT}/src/minimal/*.h")
  foreach(_f IN LISTS _shell_files)
    get_filename_component(_name "${_f}" NAME_WE)
    if(_name IN_LIST _forbidden_names)
      message(FATAL_ERROR
        "[架构守卫/归属] ${_f}\n  业务对话框/控件不得留在空工作台（minimal/** 零业务）。"
        "应归 contrib/<扩展包>/gui 或骨架通用控件库。")
    endif()
  endforeach()
  list(LENGTH _shell_files _n)
  set(_ps_arch_folder_scan ${_n} PARENT_SCOPE)
endfunction()

# 判据 6（A2b 工作台层清债硬门）：
#  1) gui 代码不得再出现槽位服务/旧槽位类型残留——读取走 ViewRegistry/MenuRegistry/StatusHub，
#     Parts 自持状态；工作台不再中转槽位。
#  2) ShellBinder 重建/标题动作入口已退场：Part 在 contributes 变化时自刷新。
#  3) 旧 ribbon/<page> 串已作废，MenuId 口径是 menubar/<pageId>。
#  4) 除 MainWindow.cpp 外 shell/*.cpp 不得超 500 行（薄壳）。
function(_ps_arch_guard_a2b_residue)
  # 1) gui 工作台层残留。
  file(GLOB_RECURSE _gui_files
    "${_PS_ARCH_GUARD_ROOT}/src/minimal/workbench/browser/*.cpp"
    "${_PS_ARCH_GUARD_ROOT}/src/minimal/workbench/browser/*.h")
  set(_gui_residue "ISlotsService|IPanelsService|UiSlotHub|SlotKind|UiSlot|m_slots\\b")
  foreach(_f IN LISTS _gui_files)
    _ps_arch_strip_comments("${_f}" _scan)
    if(_scan MATCHES "${_gui_residue}")
      message(FATAL_ERROR "[架构守卫/A2b残留] ${_f}\n  工作台不再中转槽位；读取走 ViewRegistry/MenuRegistry/StatusHub，Parts 自持状态。\n  命中模式: ${_gui_residue}")
    endif()
  endforeach()

  # 2) 已退场的 ShellBinder 重建/标题动作入口。
  file(GLOB_RECURSE _src_files
    "${_PS_ARCH_GUARD_ROOT}/src/**.cpp"
    "${_PS_ARCH_GUARD_ROOT}/src/**.h")
  set(_retired_entries "rebuildRibbon|rebuildActivityBar|setViewTitleActionProvider|viewTitleActionCount")
  foreach(_f IN LISTS _src_files)
    _ps_arch_strip_comments("${_f}" _scan)
    if(_scan MATCHES "${_retired_entries}")
      message(FATAL_ERROR "[架构守卫/退场入口] ${_f}\n  ShellBinder 重建/标题动作入口已退场，Part 在 contributes 变化时自刷新。\n  命中模式: ${_retired_entries}")
    endif()
  endforeach()

  # 3) 旧 ribbon/<page> 字面量作废。
  foreach(_f IN LISTS _src_files)
    _ps_arch_strip_comments("${_f}" _scan)
    if(_scan MATCHES "ribbon/")
      message(FATAL_ERROR "[架构守卫/旧槽位串] ${_f}\n  旧 ribbon/<page> 串已作废，MenuId 口径是 menubar/<pageId>。")
    endif()
  endforeach()

  # 4) shell/*.cpp 行数硬门（MainWindow.cpp 豁免）。
  file(GLOB _shell_cpps "${_PS_ARCH_GUARD_ROOT}/src/minimal/workbench/browser/shell/*.cpp")
  foreach(_f IN LISTS _shell_cpps)
    get_filename_component(_name "${_f}" NAME)
    if(_name STREQUAL "MainWindow.cpp")
      continue()
    endif()
    file(READ "${_f}" _contents)
    string(REGEX MATCHALL "\n" _line_breaks "${_contents}")
    list(LENGTH _line_breaks _line_count)
    math(EXPR _line_count "${_line_count} + 1")
    if(_line_count GREATER 500)
      message(FATAL_ERROR "[架构守卫/薄壳行数] ${_f}: ${_line_count} 行\n  除 MainWindow.cpp 外 shell/*.cpp 不得超 500 行。")
    endif()
  endforeach()
endfunction()

function(_ps_arch_guard_retired_concepts)
  # M4 扩展模型统一：旧"内置模块"模型退役概念一旦回归源码，configure 即红。
  # 只扫 src 代码（.h/.cpp）；注释已剥离，避免历史注释误报。
  set(_retired
    "BuiltinModuleHub"
    "PS_REGISTER_MODULE"
    "ModuleContributions"
    "ModuleInfo")
  file(GLOB_RECURSE _src_files
    "${_PS_ARCH_GUARD_ROOT}/src/**.cpp"
    "${_PS_ARCH_GUARD_ROOT}/src/**.h")
  foreach(_f IN LISTS _src_files)
    _ps_arch_strip_comments("${_f}" _scan)
    foreach(_token IN LISTS _retired)
      if(_scan MATCHES "${_token}")
        message(FATAL_ERROR
          "[架构守卫/退役概念] ${_f}\n"
          "  命中已退役的旧模块模型概念: ${_token}\n"
          "  M4 起内置扩展统一走 ExtensionDescription + ExtensionService（PS_REGISTER_EXTENSION），"
          "旧 BuiltinModuleHub/ModuleInfo/ModuleContributions/PS_REGISTER_MODULE 不得回归。")
      endif()
    endforeach()
  endforeach()
endfunction()

function(ps_arch_guard_contract)
  _ps_arch_guard_includes()
  _ps_arch_guard_folder_ownership()
  _ps_arch_guard_retired_concepts()
  # 清债落地后启用（判据6）：A2b 工作台层清债硬门，gui 残留清完并反证后接回。
  # _ps_arch_guard_a2b_residue()
  # 扫描覆盖为 0 说明规则 glob 又对不上目录（目录改名后守卫会静默通过），按失效处理。
  if(_ps_arch_includes_scan EQUAL 0 OR _ps_arch_folder_scan EQUAL 0)
    message(FATAL_ERROR
      "[架构守卫] 扫描覆盖为 0（include=${_ps_arch_includes_scan} 文件，归属=${_ps_arch_folder_scan} 文件）："
      "规则 glob 未覆盖任何文件，守卫失效。请按现目录修正规则或更新 LAYERS.md。")
  endif()
  message(STATUS
    "[架构守卫] 通过：include 规则 ${_ps_arch_includes_rules} 条全部有覆盖、扫描 ${_ps_arch_includes_scan} 个文件、归属扫描 ${_ps_arch_folder_scan} 个文件、退役概念无违规")
endfunction()

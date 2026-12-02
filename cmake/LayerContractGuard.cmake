# LayerContractGuard.cmake —— configure 期扫描全层依赖方向，违规直接报错。
#
# 契约真源是 LAYERS.md。本守卫只做静态可判定的两件事，宁可漏报不可误报：
#   1. 层级倒挂：上层依赖下层是合法方向，下层依赖上层 FATAL
#   2. 同层横向：module↔module、ext↔module、ext↔ext FATAL
# libs 的另外三条破口（逃逸 include / 单例 / 上层链接）由 LibBoundaryGuard 负责。

get_filename_component(_PS_LAYER_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# 依赖层映射（按 target 名，不按物理目录——共享 UI 库虽在工作台目录但归 L3）。
# L0 foundation / L1 机制库 / L2(空缺,原core) / L3 workbench 契约与服务 / L4 扩展包 / L5 gui / L6 可执行
# （B7 core 消亡：删除 L2 ps_core 映射，ps_context 归入 L1；其余层号保持，大小关系不变）
#
# A0-M7n：补入 minimal/* 与 contrib/* 重构后的现网 target。此前只认 application/libs/toolbox
# 时代的名字，ps_views/ps_workbench/ps_contrib_* 等一律落空，层守卫对现结构形同虚设。
# 新增 target 要么在上面认领层号，要么在 STATUS 的"未映射"清单里出现——后者是漏配信号。
#
# 判定顺序（A0-M7n 评审修正）：精确名最先，其次 L4 业务前缀，最后才走通配。
# 若把 `^ps_.+_service$` 这类通排放到 L4 前缀之前，`ps_contrib_xxx_service` 会被抢先
# 归入 L3，从而绕开 L4 的同层横向禁令与 ps_minimal 门面限制。
function(_ps_layer_of _target _out)
  set(_layer "")
  if(_target STREQUAL "ps_foundation" OR _target STREQUAL "ps_kernel")
    set(_layer 0)
  elseif(_target MATCHES "^ps_contrib_" OR _target MATCHES "^ps_module_" OR
         _target MATCHES "^ps_toolbox_" OR _target MATCHES "^ps_parser_" OR
         _target STREQUAL "ps_data_tablemodel")
    # L4 业务包：`ps_contrib_*` 器官/呈现、`ps_data_tablemodel`（数据集包的表格模型）。
    # `^ps_parser_` 是遗留工具箱里的格式解析器（blf/mdf/rosbag2），属业务，不是 L1 的
    # 契约库 `ps_parser`（精确名，无下划线后缀）——链接关与层号在此保持同一口径。
    set(_layer 4)
  elseif(_target STREQUAL "ps_dataset" OR _target STREQUAL "ps_registry" OR
         _target STREQUAL "ps_intent" OR _target STREQUAL "ps_uischema" OR
         _target STREQUAL "ps_uischema_widgets" OR _target STREQUAL "ps_protocol" OR
         _target STREQUAL "fastplot" OR _target STREQUAL "ps_lua" OR
         _target STREQUAL "ps_context" OR
         _target STREQUAL "ps_instantiation" OR _target STREQUAL "ps_commands" OR
         _target STREQUAL "ps_contextkey" OR _target STREQUAL "ps_keybinding" OR
         _target STREQUAL "ps_theme" OR _target STREQUAL "ps_log" OR
         _target STREQUAL "ps_configuration" OR _target STREQUAL "ps_product" OR
         _target STREQUAL "ps_base_browser" OR _target STREQUAL "ps_parser" OR
         _target STREQUAL "ps_business_registry" OR _target STREQUAL "ps_arrow" OR
         _target STREQUAL "ps_recording")
    set(_layer 1)
  elseif(_target STREQUAL "ps_views" OR _target STREQUAL "ps_workbench" OR
         _target STREQUAL "ps_actions" OR _target STREQUAL "ps_contributions" OR
         _target STREQUAL "ps_workbench_actions" OR _target STREQUAL "ps_statusbar" OR
         _target STREQUAL "ps_host" OR _target STREQUAL "ps_app" OR
         _target STREQUAL "ps_gui_theme" OR _target STREQUAL "ps_widgets" OR
         _target MATCHES "^ps_[a-z]+_service$")
    # L3 工作台契约与服务。`ps_actions`/`ps_contributions` 是 workbench/common 里的
    # 契约面，与本文件 L1 段落时代的旧归类不同：以 LAYERS.md 现表为准（L3）。
    # service 正则收紧到 `^ps_[a-z]+_service$`（现网 workspace/environment/notification/
    # dialogs/telemetry 均全小写单词），避免 `ps_contrib_xxx_service` 之类的命名撞车。
    set(_layer 3)
  elseif(_target STREQUAL "ps_gui" OR _target STREQUAL "ps_minimal")
    set(_layer 5)
  elseif(_target MATCHES "^plotscope")
    set(_layer 6)
  endif()
  set(${_out} "${_layer}" PARENT_SCOPE)
endfunction()

function(_ps_layer_guard_targets)
  # 收集 src 下所有 add_library/add_executable 的 target 名（排除构建目录）。
  file(GLOB_RECURSE _cmakes "${_PS_LAYER_ROOT}/*/CMakeLists.txt")
  set(_targets "")
  foreach(_c IN LISTS _cmakes)
    if(_c MATCHES "/build[^/]*/")
      continue()
    endif()
    file(READ "${_c}" _txt)
    string(REGEX REPLACE "//[^\n\r]*" "" _txt "${_txt}")
    string(REGEX MATCHALL "(add_library|add_executable)[ \t]*\\([ \t]*[A-Za-z0-9_]+" _hits "${_txt}")
    foreach(_h IN LISTS _hits)
      string(REGEX REPLACE "(add_library|add_executable)[ \t]*\\([ \t]*" "" _name "${_h}")
      # 测试/夹具 target 不属任何生产层，不参与层判定，也不占未映射清单
      # （否则每加一个测试都会刷屏，真漏配的生产 target 反而被淹没）。
      if(_name MATCHES "^ps_test_|^ps_fixture_")
        continue()
      endif()
      list(APPEND _targets "${_name}")
    endforeach()
  endforeach()
  list(REMOVE_DUPLICATES _targets)

  set(_violations "")
  set(_unmapped "")
  set(_edges 0)

  foreach(_t IN LISTS _targets)
    _ps_layer_of("${_t}" _from)
    if(_from STREQUAL "")
      if(TARGET ${_t})
        list(APPEND _unmapped "${_t}")
      endif()
      continue()
    endif()
    if(NOT TARGET ${_t})
      continue()
    endif()

    foreach(_prop IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
      get_target_property(_links ${_t} ${_prop})
      if(NOT _links)
        continue()
      endif()
      foreach(_l IN LISTS _links)
        # 跳过非本项目 target：Qt / 第三方 / generator 表达式 / 系统库。
        # 跳过非本项目 target：生成器表达式 / 绝对路径。
        # A0-M7n 复审：不用"全小写名"当跳过条件——`fastplot` 是 L1 真实库，
        # 被 ^[a-z]+$ 整片跳过等于它的依赖边永不判；系统库（m/thread/dl）由下面
        # _ps_layer_of 判空后 continue 兜住。
        if(_l MATCHES "::" OR _l MATCHES "^\\$" OR _l MATCHES "^/")
          continue()
        endif()
        _ps_layer_of("${_l}" _to)
        if(_to STREQUAL "")
          continue()
        endif()
        math(EXPR _edges "${_edges} + 1")

        # 规则 3（架构裁定）：业务扩展只许依赖骨架的公开 API 门面 ps_minimal。
        # 与 VSCode 同构——扩展依赖 vscode API，不链 workbench 实现；ps_minimal 是唯一
        # 导出面（见 LAYERS.md「API 门面」）。除 ps_minimal 外，L4 不得依赖任何 L5 target。
        if(_from EQUAL 4 AND _l STREQUAL "ps_minimal")
          continue()
        endif()

        # 规则 2：L4 同层横向禁止（模块/知识包互不依赖）。
        if(_from EQUAL 4 AND _to EQUAL 4)
          list(APPEND _violations
            "  ${_t}(L4) → ${_l}(L4)：同层横向依赖禁止，器官/知识包之间只经 host 协作")
        endif()

        # 规则 1：层级倒挂——依赖只能向下（to 层号必须小于 from）。
        if(_to GREATER _from)
          list(APPEND _violations
            "  ${_t}(L${_from}) → ${_l}(L${_to})：下层依赖上层，方向倒挂")
        endif()
      endforeach()
    endforeach()
  endforeach()

  if(_violations)
    list(REMOVE_DUPLICATES _violations)
    string(REPLACE ";" "\n" _msg "${_violations}")
    message(FATAL_ERROR
      "[层契约] 检测到跨层依赖违规：\n${_msg}\n"
      "  层定义与允许方向见 LAYERS.md。依赖只能自上而下，同层禁止横向。")
  endif()

  # 空表也要说话：判定边数为 0 说明映射没覆盖到任何 target，属于守卫失效而非"无违规"。
  if(_edges EQUAL 0)
    message(FATAL_ERROR "[层契约] 判定边数为 0：层映射未覆盖任何 target，守卫失效（见 LAYERS.md）")
  endif()
  if(_unmapped)
    list(REMOVE_DUPLICATES _unmapped)
    # 第三方 target（ads/lua 等）不属本仓库任何一层，进白名单；白名单之外的名字一律 FATAL。
    # 只打 STATUS 时，新增生产 target 忘认领会静默漏判它的全部依赖边（A0-M7n 复审改进项）。
    set(_unmapped_ok "ads" "lua")
    set(_unmapped_bad "")
    foreach(_u IN LISTS _unmapped)
      if(NOT _u IN_LIST _unmapped_ok)
        list(APPEND _unmapped_bad "${_u}")
      endif()
    endforeach()
    if(_unmapped_bad)
      message(FATAL_ERROR
        "[层契约] 以下 target 未认领层号：${_unmapped_bad}\n"
        "  新增生产 target 必须先在 _ps_layer_of 认领层号；第三方 target 加进白名单。\n"
        "  否则这些 target 的依赖边不参与倒挂/横向判定（LAYERS.md 是权威）。")
    endif()
    message(STATUS "[层契约] 第三方 target（白名单，不参与判定）: ${_unmapped}")
  endif()
  message(STATUS "[层契约] 已判定 ${_edges} 条跨 target 依赖")
endfunction()

function(ps_layer_guard_contract)
  _ps_layer_guard_targets()
  message(STATUS "[层契约] 守卫通过：无跨层倒挂、无同层横向依赖")
endfunction()

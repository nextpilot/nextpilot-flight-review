# LayerContractGuard.cmake —— configure 期扫描全层依赖方向，违规直接报错。
#
# 契约真源是 tools/ci/architecture_contract.py（经 ArchitectureContract.cmake 加载）；
# docs/design/architecture.md 的层契约一节是给人读的同一份规则的说明。本守卫只做静态可判定的两件事，
# 宁可漏报不可误报：
#   1. 层级倒挂：上层依赖下层是合法方向，下层依赖上层 FATAL
#   2. 同层横向：module↔module、ext↔module、ext↔ext FATAL
# libs 的另外三条破口（逃逸 include / 单例 / 上层链接）由 LibBoundaryGuard 负责。

get_filename_component(_PS_LAYER_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# 层号与 target 映射全部来自唯一真源，禁止在本文件重抄一份。
function(_ps_layer_of _target _out)
  set(_layer "")
  foreach(_entry IN LISTS PS_CONTRACT_LAYER_EXACT)
    string(FIND "${_entry}" "=" _eq)
    string(SUBSTRING "${_entry}" 0 ${_eq} _name)
    math(EXPR _off "${_eq} + 1")
    string(SUBSTRING "${_entry}" ${_off} -1 _num)
    if(_target STREQUAL _name)
      set(_layer "${_num}")
      break()
    endif()
  endforeach()
  if(_layer STREQUAL "")
    foreach(_entry IN LISTS PS_CONTRACT_LAYER_PATTERNS)
      string(FIND "${_entry}" "=" _eq)
      string(SUBSTRING "${_entry}" 0 ${_eq} _rx)
      math(EXPR _off "${_eq} + 1")
      string(SUBSTRING "${_entry}" ${_off} -1 _num)
      if(_target MATCHES "${_rx}")
        set(_layer "${_num}")
        break()
      endif()
    endforeach()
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
      # 排除规则：`ps_test_*` / `ps_fixture_*` 前缀，以及 `*_test` 后缀
      # （fastplot_test / fastplot_api_test / fastplot_instruments_test 是测试，非生产库）。
      if(_name MATCHES "^ps_test_|^ps_fixture_|_test$")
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
        # 导出面（见架构设计记录的「API 门面」）。允许向上链接的名单来自契约真源。
        if(_from EQUAL 4 AND _l IN_LIST PS_CONTRACT_L4_ALLOWED_INTERNAL_LINKS)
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
      "  层定义与允许方向见架构设计记录的层契约。依赖只能自上而下，同层禁止横向。")
  endif()

  # 空表也要说话：判定边数为 0 说明映射没覆盖到任何 target，属于守卫失效而非"无违规"。
  if(_edges LESS PS_CONTRACT_LAYER_MIN_EDGES)
    message(FATAL_ERROR "[层契约] 判定边数为 ${_edges}，低于契约下限：层映射未覆盖 target，守卫失效（见架构设计记录的层契约）")
  endif()
  if(_unmapped)
    list(REMOVE_DUPLICATES _unmapped)
    # 第三方 target（ads/lua 等）不属本仓库任何一层；白名单来自契约真源。
    # 白名单之外的名字一律 FATAL：新增生产 target 忘认领会静默漏判它的全部依赖边。
    set(_unmapped_bad "")
    foreach(_u IN LISTS _unmapped)
      if(NOT _u IN_LIST PS_CONTRACT_UNMAPPED_OK)
        list(APPEND _unmapped_bad "${_u}")
      endif()
    endforeach()
    if(_unmapped_bad)
      message(FATAL_ERROR
        "[层契约] 以下 target 未认领层号：${_unmapped_bad}\n"
        "  新增生产 target 必须先在 tools/ci/architecture_contract.py 的 LAYER_EXACT/LAYER_PATTERNS 认领层号；\n"
        "  第三方 target 加进 UNMAPPED_OK。否则这些 target 的依赖边不参与倒挂/横向判定（架构设计记录的层契约是权威）。")
    endif()
    message(STATUS "[层契约] 第三方 target（白名单，不参与判定）: ${_unmapped}")
  endif()
  message(STATUS "[层契约] 已判定 ${_edges} 条跨 target 依赖")
endfunction()

function(ps_layer_guard_contract)
  _ps_layer_guard_targets()
  message(STATUS "[层契约] 守卫通过：无跨层倒挂、无同层横向依赖")
endfunction()

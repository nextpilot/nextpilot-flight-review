# WorkbenchLinkGuard.cmake —— 链接面守卫（链接关）。
#
# 链接属性只存在于 target 上，所以链接判据全部写在这里：用 target 名与目标前缀，
# 不搬进 tools/ci 的目录契约（那里的词汇是源路径）。
#
# 三条判据：
#   1. ps_guard_shell_links        工作台的直接链接面只许骨架库 + Qt，不许业务包。
#   2. ps_guard_closure_has_no_business  产物传递闭包零业务（OBJECT 库也一并展开）。
#   3. ps_guard_business_no_shell  业务包不许直链外壳实现与产物入口。
#
# 护栏比纪律可靠：后来者把业务包塞回工作台链接面，configure 期即 FATAL_ERROR，
# 编译还没开始就红。

# 业务 target 前缀：工作台链接面见到这些前缀就判违规。
set(PS_BUSINESS_TARGET_PREFIXES ps_contrib_ ps_module_ ps_toolbox_ ps_parser_ ps_plugin_)

# 业务包不许直链的外壳实现与产物入口。
set(PS_SHELL_IMPL_TARGETS
    ps_base_browser
    ps_workbench_browser
    ps_workbench_actions
    ps_workbench_contrib
    ps_cli_core
    ps_headless_services)

function(_ps_is_business_target _name _out)
    set(_is FALSE)
    foreach(_prefix IN LISTS PS_BUSINESS_TARGET_PREFIXES)
        string(LENGTH "${_prefix}" _plen)
        string(LENGTH "${_name}" _nlen)
        if(_nlen GREATER_EQUAL _plen)
            string(SUBSTRING "${_name}" 0 ${_plen} _pre)
            if(_pre STREQUAL _prefix)
                set(_is TRUE)
                break()
            endif()
        endif()
    endforeach()
    set(${_out} "${_is}" PARENT_SCOPE)
endfunction()

function(ps_guard_shell_links _target)
    set(_checked 0)
    foreach(_prop IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(_links ${_target} ${_prop})
        if(NOT _links)
            continue()
        endif()
        foreach(_l IN LISTS _links)
            # 跳过生成器表达式 / 绝对路径 / 系统库：它们不是本仓的 target。
            if(_l MATCHES "^\\$" OR _l MATCHES "^/")
                continue()
            endif()
            math(EXPR _checked "${_checked} + 1")
            _ps_is_business_target("${_l}" _biz)
            if(_biz)
                message(FATAL_ERROR
                    "${_target} 链了业务包 ${_l}：工作台只许依赖骨架库 + Qt"
                    "（链接关），装配权归组合根。")
            endif()
        endforeach()
    endforeach()
    # 链接面为空 = 护栏没有对象可查（target 不存在或退化成无链接的 INTERFACE），
    # 这时打印"无业务包"是假阳性，所以直接判失效。
    if(_checked EQUAL 0)
        message(FATAL_ERROR
            "${_target} 直接链接面为空：链接护栏无对象可查，属失效而非无违规。")
    endif()
    message(STATUS "[shell-guard] ${_target} 直接链接面 ${_checked} 项，无业务包")
endfunction()

# 最小 app 组装闭包护栏（链接关）。
#
# 与 ps_guard_shell_links 的差别：那个只看工作台自己的**直接**链接面，这个走
# 传递闭包——`plotscope-minimal` 自己链的都是骨架库，但某个 lib 一旦 INTERFACE
# 链上了 ps_contrib_*，闭包里就悄悄混进业务代码，"换个产品只换扩展集合"当场失效。
# 验收 20 要的正是"递归断言"，所以这里逐层展开。
#
# 只展开真 target 名；生成器表达式、绝对路径、系统库一律跳过（与另两个护栏同口径）。
# 递归深度靠 visited 集合兜住环形依赖。
function(_ps_walk_closure _lib _visited_var)
    _ps_is_business_target("${_lib}" _biz)
    if(_biz)
        message(FATAL_ERROR
            "最小 app 闭包里出现业务包 ${_lib}（链接关）："
            "业务扩展只能由可执行文件层装配，不许从骨架库传递进来。")
    endif()
    if(_lib MATCHES "^\\$" OR _lib MATCHES "^/" OR NOT TARGET ${_lib})
        return()
    endif()
    set(_visited ${${_visited_var}})
    list(FIND _visited ${_lib} _seen)
    if(NOT _seen EQUAL -1)
        return()
    endif()
    list(APPEND _visited ${_lib})
    set(${_visited_var} ${_visited} PARENT_SCOPE)
    foreach(_prop IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(_links ${_lib} ${_prop})
        if(NOT _links)
            continue()
        endif()
        foreach(_dep IN LISTS _links)
            _ps_walk_closure(${_dep} ${_visited_var})
        endforeach()
    endforeach()
endfunction()

function(ps_guard_closure_has_no_business _target)
    set(_visited "")
    foreach(_prop IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(_links ${_target} ${_prop})
        if(NOT _links)
            continue()
        endif()
        foreach(_dep IN LISTS _links)
            _ps_walk_closure(${_dep} _visited)
        endforeach()
    endforeach()
    list(LENGTH _visited _nodes)
    if(_nodes EQUAL 0)
        message(FATAL_ERROR
            "[closure-guard] ${_target} 闭包展开节点为 0：闭包护栏无对象可查，属失效而非无违规。")
    endif()
    message(STATUS "[closure-guard] ${_target} 传递闭包无业务包（验收 20），展开 ${_nodes} 个节点")
endfunction()

# 业务包直接链接面：不许出现外壳实现与产物入口。
# 业务包允许链哪些骨架库不在这里列清单——允许什么由 include 面
# （tools/ci/architecture-visibility.toml）决定；这里只拦"业务直接挂到外壳实现上"这条反向依赖。
function(ps_guard_business_no_shell _target)
    set(_checked 0)
    foreach(_prop IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(_links ${_target} ${_prop})
        if(NOT _links)
            continue()
        endif()
        foreach(_l IN LISTS _links)
            if(_l MATCHES "^\\$" OR _l MATCHES "^/")
                continue()
            endif()
            math(EXPR _checked "${_checked} + 1")
            list(FIND PS_SHELL_IMPL_TARGETS "${_l}" _hit)
            if(NOT _hit EQUAL -1)
                message(FATAL_ERROR
                    "${_target} 直链了外壳实现 ${_l}（链接关）：业务包只经 ps_minimal 公开面装配。")
            endif()
        endforeach()
    endforeach()
endfunction()

# 逐目录收集本仓定义的 target：不写任何 target 清单，新目录自动纳入。
function(_ps_collect_targets _dir _out)
    get_property(_own DIRECTORY "${_dir}" PROPERTY BUILDSYSTEM_TARGETS)
    set(_all ${${_out}} ${_own})
    get_property(_subs DIRECTORY "${_dir}" PROPERTY SUBDIRECTORIES)
    foreach(_sub IN LISTS _subs)
        _ps_collect_targets("${_sub}" _all)
    endforeach()
    set(${_out} ${_all} PARENT_SCOPE)
endfunction()

# 一次判完全仓业务包：在根 CMakeLists 末尾（所有 add_subdirectory 之后）调用。
function(ps_guard_business_links)
    _ps_collect_targets("${CMAKE_SOURCE_DIR}" _targets)
    set(_judged 0)
    foreach(_target IN LISTS _targets)
        _ps_is_business_target("${_target}" _biz)
        if(NOT _biz)
            continue()
        endif()
        ps_guard_business_no_shell(${_target})
        math(EXPR _judged "${_judged} + 1")
    endforeach()
    if(_judged EQUAL 0)
        message(FATAL_ERROR
            "[business-link-guard] 没找到任何业务 target：护栏无对象可查，属失效而非无违规。")
    endif()
    message(STATUS "[business-link-guard] 业务 target ${_judged} 个，直接链接面均无外壳实现")
endfunction()

# 产物必须链的运行时：Ribbon 与停靠框架是工作台的形态基础，缺了就不是这个产品。
# 判据看传递闭包——门面库（ps_minimal 这类 INTERFACE）把 ADS / SARibbon 导出来也算链上了。
# 广度优先展开在同一个函数作用域里做，靠 _closure 去重，环形依赖不会递归。
function(ps_guard_required_links _target)
    set(_queue "")
    set(_closure "")
    foreach(_prop IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(_links ${_target} ${_prop})
        if(_links)
            list(APPEND _queue ${_links})
        endif()
    endforeach()
    while(_queue)
        list(POP_FRONT _queue _lib)
        list(FIND _closure "${_lib}" _seen)
        if(NOT _seen EQUAL -1)
            continue()
        endif()
        list(APPEND _closure "${_lib}")
        if(_lib MATCHES "^\\$" OR _lib MATCHES "^/" OR NOT TARGET ${_lib})
            continue()
        endif()
        foreach(_prop IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
            get_target_property(_links ${_lib} ${_prop})
            if(_links)
                list(APPEND _queue ${_links})
            endif()
        endforeach()
    endwhile()
    foreach(_required IN LISTS ARGN)
        list(FIND _closure "${_required}" _hit)
        if(_hit EQUAL -1)
            message(FATAL_ERROR
                "${_target} 的链接闭包里没有 ${_required}（链接关）："
                "工作台形态依赖它，缺了不是同一形态。")
        endif()
    endforeach()
    message(STATUS "[required-link-guard] ${_target} 闭包含 ${ARGN}")
endfunction()

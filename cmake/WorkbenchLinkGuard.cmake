# WorkbenchLinkGuard.cmake —— 工作台链接护栏（契约 §11 链接关 / 验收 6）。
#
# 工作台 target（ps_workbench_browser 与最小工作台 plotscope-minimal）的链接依赖**只许**是
# 骨架库（minimal/base|platform|workbench 下的 ps_*）与 Qt；不许出现任何业务扩展
# 包、模块、工具箱、解析器库，也不含 fastplot / ps_protocol——绘图归
# contrib/plotting、协议归 contrib/protocol。装配权上移到组合根（exe / 装配层）。
#
# 业务前缀集合来自唯一真源 tools/ci/architecture_contract.py（ArchitectureContract.cmake
# 已加载 PS_CONTRACT_BUSINESS_TARGET_PREFIXES），不再在本文件另抄一份。
#
# 护栏比纪律可靠：后来者把业务包塞回工作台链接面，configure 期即 FATAL_ERROR，
# 编译还没开始就红。本函数同时罩 ps_workbench_browser 与 plotscope-minimal 两个工作台产物。
function(_ps_is_business_target _name _out)
    set(_is FALSE)
    foreach(_prefix IN LISTS PS_CONTRACT_BUSINESS_TARGET_PREFIXES)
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
            # 跳过生成器表达式 / 绝对路径 / 系统库（与 LayerContractGuard 同口径）。
            if(_l MATCHES "^\\$" OR _l MATCHES "^/")
                continue()
            endif()
            math(EXPR _checked "${_checked} + 1")
            _ps_is_business_target("${_l}" _biz)
            if(_biz)
                message(FATAL_ERROR
                    "${_target} 链了业务包 ${_l}：工作台只许依赖骨架库 + Qt"
                    "（契约 §11 链接关 / 验收 6），装配权归组合根。")
            endif()
        endforeach()
    endforeach()
    # 链接面为空 = 护栏没有对象可查（target 不存在或退化成无链接的 INTERFACE），
    # 这时打印"无业务包"就是第二次假阳性。A0-M7n 复审加这条硬线。
    if(_checked EQUAL 0)
        message(FATAL_ERROR
            "${_target} 直接链接面为空：链接护栏无对象可查，属失效而非无违规。")
    endif()
    message(STATUS "[shell-guard] ${_target} 直接链接面 ${_checked} 项，无业务包")
endfunction()

# 最小 app 组装闭包护栏（契约 §11 链接关 / 验收 20）。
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
            "最小 app 闭包里出现业务包 ${_lib}（契约 §11 链接关 / 验收 20）："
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

# VisibilityGuard.cmake —— 目录可见性（v2）configure 期硬守卫。
#
# 真源是 tools/ci/architecture-visibility.toml，判定逻辑只在
# tools/ci/check-architecture-visibility.py 里写一份，这里只负责在 configure 调它。
# 与 v1 的 ArchitectureGuard / LayerContractGuard 并行运行，v2 稳定后 v1 整体退役。
#
# 关闭方式：-DPS_ARCH_VISIBILITY_GUARD=OFF（只用于临时排障，CI 一律开启）。
# 扫描范围：默认只查本次改动过的文件（秒级）；全量用 -DPS_ARCH_VISIBILITY_FULL=ON，CI 跑全量。

option(PS_ARCH_VISIBILITY_GUARD "启用目录可见性 v2 守卫（configure 期硬失败）" ON)
option(PS_ARCH_VISIBILITY_FULL "目录可见性守卫改跑全量扫描（默认只查本次改动文件）" OFF)

if(NOT PS_ARCH_VISIBILITY_GUARD)
    message(WARNING "目录可见性 v2 守卫已关闭：include 越界不会拦截")
    return()
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)
if(NOT Python3_Interpreter_FOUND)
    message(FATAL_ERROR "目录可见性守卫需要 Python3 解释器，未找到")
endif()

set(_ps_visibility_args "")
if(PS_ARCH_VISIBILITY_FULL)
    list(APPEND _ps_visibility_args --all)
endif()

set(_ps_visibility_script "${CMAKE_SOURCE_DIR}/tools/ci/check-architecture-visibility.py")
if(NOT EXISTS "${_ps_visibility_script}")
    message(FATAL_ERROR "目录可见性守卫脚本缺失：${_ps_visibility_script}")
endif()

execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${_ps_visibility_script}"
            --root "${CMAKE_SOURCE_DIR}"
            --cache "${CMAKE_BINARY_DIR}/architecture-visibility.cache"
            ${_ps_visibility_args}
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    RESULT_VARIABLE _ps_visibility_rc
    OUTPUT_VARIABLE _ps_visibility_out
    ERROR_VARIABLE _ps_visibility_err
)

if(NOT _ps_visibility_rc EQUAL 0 AND NOT _ps_visibility_rc EQUAL 2)
    string(STRIP "${_ps_visibility_out}${_ps_visibility_err}" _ps_visibility_msg)
    message(FATAL_ERROR
        "目录可见性与规则不符，构建终止（退出码 ${_ps_visibility_rc}：1 = 有违规，3 = 契约写错）：\n${_ps_visibility_msg}\n"
        "规则写在 tools/ci/architecture-visibility.toml；默认禁止跨目录引用，"
        "需要放行必须在 toml 里声明（[[public]] / [[allow]] / [[annotation]]）。")
endif()

string(STRIP "${_ps_visibility_out}" _ps_visibility_line)
message(STATUS "${_ps_visibility_line}")

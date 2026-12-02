# ArchitectureContract.cmake —— 从唯一真源加载架构契约数据。
#
# 真源是 tools/ci/architecture_contract.py。configure 时由它生成
# ${CMAKE_BINARY_DIR}/ps-architecture-contract.cmake，三个守卫只消费变量，
# 不再各自维护前缀 / 层号 / 目录规则副本。

include_guard(GLOBAL)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(_ps_contract_generated "${CMAKE_BINARY_DIR}/ps-architecture-contract.cmake")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/tools/ci/architecture_contract.py")

execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/ci/architecture_contract.py"
            --emit-cmake "${_ps_contract_generated}"
    RESULT_VARIABLE _ps_contract_rc
    OUTPUT_VARIABLE _ps_contract_out
    ERROR_VARIABLE _ps_contract_err)
if(NOT _ps_contract_rc EQUAL 0)
    message(FATAL_ERROR
        "[架构契约] 无法从 tools/ci/architecture_contract.py 生成 CMake 数据。\n"
        "${_ps_contract_out}${_ps_contract_err}")
endif()
include("${_ps_contract_generated}")

if(NOT PS_CONTRACT_VERSION)
    message(FATAL_ERROR "[架构契约] 生成的契约数据缺少 PS_CONTRACT_VERSION")
endif()
message(STATUS "[架构契约] 已加载唯一真源：tools/ci/architecture_contract.py（v${PS_CONTRACT_VERSION}）")

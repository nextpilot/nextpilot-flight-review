# 平台策略层：`PolicyValue` / `PolicyDefinition` / `IPolicyService` 契约，加文件策略源与多源聚合。
# 对位 VSCode vs/platform/policy/common：源与头同处 common/，无 include/ 容器。
# 文件读取走 files/common 的 IFileService 契约（纯头承载），失败上报走平台 log 服务。
add_library(ps_policy STATIC
    common/policy.h
    common/filePolicyService.h
    common/filePolicyService.cpp
    common/multiplexPolicyService.h
    common/multiplexPolicyService.cpp
)
target_include_directories(ps_policy PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_policy PUBLIC Qt6::Core ps_foundation ps_log)

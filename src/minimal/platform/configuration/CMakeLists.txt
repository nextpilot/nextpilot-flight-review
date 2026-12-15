# ps_configuration（VSCode platform/configuration 对位）：单一配置存储。
# 对位 VSCode vs/platform/configuration/common：源与头同处 common/，无 include/<mod>/ 容器。
add_library(ps_configuration STATIC
    common/configurationRegistry.h
    common/configurationRegistry.cpp
    common/configuration.h
    common/configurationService.cpp
    common/configurationService.h
    # 设置值校验器（对位 VSCode workbench/services/preferences/common/preferencesValidation.ts
    # createValidator）：已按基准归位到 workbench/services/preferences/common，仍由本 target 编译
    # ——消费本层 IConfigurationPropertySchema，供设置页行控件按类型校验并给出错误文案。
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/preferences/common/preferencesValidation.h
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/preferences/common/preferencesValidation.cpp
)
target_include_directories(ps_configuration PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_configuration PUBLIC Qt6::Core ps_foundation)
set_target_properties(ps_configuration PROPERTIES AUTOMOC ON)

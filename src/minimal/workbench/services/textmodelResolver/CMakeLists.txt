# ps_textmodel_resolver：ITextModelService 通用实现（对位基准
# workbench/services/textmodelResolver/common/textModelResolverService.ts）。
# 领域 contrib 只经 registerTextModelContentProvider 贡献 scheme provider，
# 不得自注册 ITextModelService（注册在 workbench.common.main.cpp，Delayed）。
add_library(ps_textmodel_resolver STATIC
    common/textModelResolverService.cpp
    common/textModelResolverService.h
)
target_include_directories(ps_textmodel_resolver PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# 契约头（editor/common/services/resolverService.h、platform/files、platform/uriIdentity）
# 均 header-only，经 include 根取用；本库只产 resolver 实现，无额外部依赖。
target_link_libraries(ps_textmodel_resolver PUBLIC Qt6::Core Qt6::Gui)
set_target_properties(ps_textmodel_resolver PROPERTIES AUTOMOC OFF)

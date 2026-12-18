add_library(ps_contrib_examples_hello STATIC
    HelloExtension.cpp
    HelloExtension.h
)
target_include_directories(ps_contrib_examples_hello PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_contrib_examples_hello PUBLIC ps_minimal ps_plotscope_base)
target_compile_features(ps_contrib_examples_hello PUBLIC cxx_std_17)
set_target_properties(ps_contrib_examples_hello PROPERTIES AUTOMOC ON)

# ps_doctest_discover_tests(<target>
#     [TEST_PREFIX <prefix>] [TEST_SUFFIX <suffix>]
#     [WORKING_DIRECTORY <dir>])
#
# 把 doctest 目标里的每个 TEST_CASE 注册成一条独立 CTest 记录。
#
# 为什么放在 POST_BUILD：配置期目标还没编译出来，拿不到用例清单；只有构建完才能跑
# `--list-test-cases`。生成的 <target>_tests.cmake 通过 TEST_INCLUDE_FILES 挂到目录上，
# ctest 每次启动都会读它，所以新增用例不必重新 configure。
function(ps_doctest_discover_tests TARGET)
    cmake_parse_arguments(ARG "" "TEST_PREFIX;TEST_SUFFIX;WORKING_DIRECTORY" "" ${ARGN})

    if(NOT ARG_TEST_PREFIX)
        set(ARG_TEST_PREFIX "")
    endif()
    if(NOT ARG_TEST_SUFFIX)
        set(ARG_TEST_SUFFIX "")
    endif()

    get_target_property(_type ${TARGET} TYPE)
    if(NOT _type STREQUAL "EXECUTABLE")
        message(FATAL_ERROR "ps_doctest_discover_tests(${TARGET}): 只接受可执行目标，当前是 ${_type}")
    endif()

    set(_script "${CMAKE_CURRENT_BINARY_DIR}/${TARGET}_tests.cmake")
    # 先落一份占位清单。TEST_INCLUDE_FILES 指向不存在的文件会让 ctest 整体报错
    # （实测 "include could not find requested file"），占位保证"只 configure 不 build"
    # 时 ctest 仍能启动；真实用例清单由下面的 POST_BUILD 覆盖写入。
    # 不做配置期删除：占位若被删，ctest 反而必红。
    if(NOT EXISTS "${_script}")
        file(WRITE "${_script}"
            "# 占位清单：构建后由 ps_doctest_discover_tests 的 POST_BUILD 覆盖为真实用例清单。\n")
    endif()

    # 不注入 PATH。Windows 上把 configure 期的整条 PATH 拼进 POST_BUILD，会被写进
    # post-build.bat 的单行命令里；PATH 一长（CI 上超过 8K 字符）或含空格路径，
    # 批处理直接失败（CI build (Windows) 实测：Batch file failed at line 3）。
    # 构建进程与 ctest 继承同一份环境，Qt bin 本就在 PATH；万一跑不起来，
    # Impl 侧会保留占位清单并告警，不会把构建打红。
    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            -D "TEST_TARGET=${TARGET}"
            -D "TEST_EXECUTABLE=$<TARGET_FILE:${TARGET}>"
            -D "TEST_EXECUTABLE_DIR=$<TARGET_FILE_DIR:${TARGET}>"
            -D "TEST_PREFIX=${ARG_TEST_PREFIX}"
            -D "TEST_SUFFIX=${ARG_TEST_SUFFIX}"
            -D "TEST_WORKING_DIR=${ARG_WORKING_DIRECTORY}"
            -D "SCRIPT_FILE=${_script}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/DoctestDiscoverImpl.cmake"
        VERBATIM
        COMMENT "Discovering doctest cases for ${TARGET}")

    # 本次会话里已有清单（占位或上一轮构建产物）就先读进来，让 ctest -N 立刻可用。
    if(EXISTS "${_script}")
        include("${_script}")
    endif()
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${_script}")
endfunction()

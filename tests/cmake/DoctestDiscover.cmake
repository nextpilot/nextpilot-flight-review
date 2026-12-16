# ps_doctest_discover_tests(<target>
#     [TEST_PREFIX <prefix>] [TEST_SUFFIX <suffix>]
#     [WORKING_DIRECTORY <dir>] [ENVIRONMENT <env>] [RUN_SERIAL])
#
# 把 doctest 目标里的每个 TEST_CASE 注册成一条独立 CTest 记录。
# ENVIRONMENT：透传给每条用例的环境（如 GUI 用例的 QT_QPA_PLATFORM=offscreen）。
# RUN_SERIAL：给该目标的所有用例设 RUN_SERIAL（含性能断言、独占 CPU 的用例）。
#
# 为什么放在 POST_BUILD：配置期目标还没编译出来，拿不到用例清单；只有构建完才能跑
# `--list-test-cases`。生成的 <target>_tests.cmake 通过 TEST_INCLUDE_FILES 挂到目录上，
# ctest 每次启动都会读它，所以新增用例不必重新 configure。
function(ps_doctest_discover_tests TARGET)
    cmake_parse_arguments(ARG "RUN_SERIAL" "TEST_PREFIX;TEST_SUFFIX;WORKING_DIRECTORY;ENVIRONMENT" "" ${ARGN})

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

    # 不把 configure 期的整条 PATH 拼进 POST_BUILD 命令行：会写进 post-build.bat 的
    # 单行命令里，PATH 一长（CI 上超过 8K 字符）或含空格路径，批处理直接失败
    # （CI build (Windows) 实测：Batch file failed at line 3）。
    # 但发现阶段必须能启动目标：它自己依赖的共享运行库（ads.dll、Qt6Sql.dll 等）
    # 部署在目标目录与 <build>/src 两处，缺一就 0xC0000135、发现失败、用例静默丢失
    # 交给 Impl 在进程内补 PATH 前缀，命令行仍是短参数。
    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            -D "TEST_TARGET=${TARGET}"
            -D "TEST_EXECUTABLE=$<TARGET_FILE:${TARGET}>"
            -D "TEST_EXECUTABLE_DIR=$<TARGET_FILE_DIR:${TARGET}>"
            -D "TEST_PATH_DIRS=$<TARGET_FILE_DIR:${TARGET}>;${CMAKE_BINARY_DIR}/src"
            -D "TEST_PREFIX=${ARG_TEST_PREFIX}"
            -D "TEST_SUFFIX=${ARG_TEST_SUFFIX}"
            -D "TEST_WORKING_DIR=${ARG_WORKING_DIRECTORY}"
            -D "TEST_ENVIRONMENT=${ARG_ENVIRONMENT}"
            -D "TEST_RUN_SERIAL=${ARG_RUN_SERIAL}"
            -D "SCRIPT_FILE=${_script}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/DoctestDiscoverImpl.cmake"
        VERBATIM
        COMMENT "Discovering doctest cases for ${TARGET}")

    # 只挂 TEST_INCLUDE_FILES，绝不在 configure 阶段 include() 同一脚本。
    # 两个入口都会执行脚本里的 add_test：configure 期 include 把 add_test 写进
    # CTestTestfile.cmake，ctest 启动又经 TEST_INCLUDE_FILES 再执行一次，
    # 结果每条用例注册两遍（ctest -N 同名用例出现两次，实测）。
    # TEST_INCLUDE_FILES 本身就让 ctest 每次启动读最新清单（占位脚本保证未 build 时
    # ctest 仍能启动），configure 期 include 既多余又是重复注册的根因，故去掉。
    # 同一 target 若在一次 configure 里被重复调用，TEST_INCLUDE_FILES 会被
    # APPEND 多次导致 ctest 重复 include，这里按脚本路径去重。
    get_property(_include_files DIRECTORY PROPERTY TEST_INCLUDE_FILES)
    if(_include_files)
        list(FIND _include_files "${_script}" _idx)
    else()
        set(_idx -1)
    endif()
    if(_idx EQUAL -1)
        set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${_script}")
    endif()
endfunction()

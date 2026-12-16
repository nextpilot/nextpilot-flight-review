# 由 ps_doctest_discover_tests 的 POST_BUILD 调用，只在构建期执行，不参与配置。
#
# 输入（均由 -D 传入）：TEST_TARGET / TEST_EXECUTABLE / TEST_EXECUTABLE_DIR /
# TEST_PATH_DIRS / TEST_PREFIX / TEST_SUFFIX / TEST_WORKING_DIR / SCRIPT_FILE

if(NOT TEST_WORKING_DIR)
    set(TEST_WORKING_DIR "${TEST_EXECUTABLE_DIR}")
endif()

# 发现阶段要先把目标自身跑起来（--list-test-cases）。共享运行库不在 exe 旁边时，
# Windows 只能靠 PATH 找到它们，缺一条就是 0xC0000135：进程直接死，发现失败，
# 用例静默不进 ctest。这里只改本进程的 PATH，构建产物的环境不受影响。
if(TEST_PATH_DIRS)
    # TEST_PATH_DIRS 是 CMake 列表，展开后本身就是以 ; 分隔的 PATH 前缀。
    set(ENV{PATH} "${TEST_PATH_DIRS};$ENV{PATH}")
endif()

# TIMEOUT：发现阶段要跑目标自身。若它在静态初始化里卡死（等锁、等 IO），
# 没有超时会把整个构建挂住，比报错更难查。
execute_process(
    COMMAND "${TEST_EXECUTABLE}" --list-test-cases
    WORKING_DIRECTORY "${TEST_WORKING_DIR}"
    TIMEOUT 30
    RESULT_VARIABLE _result
    OUTPUT_VARIABLE _out
    ERROR_VARIABLE _err
    OUTPUT_STRIP_TRAILING_WHITESPACE)

if(NOT _result MATCHES "^[0-9]+$")
    # 超时（或进程被信号杀掉）时 RESULT_VARIABLE 不是数字串。
    message(WARNING
        "ps_doctest_discover_tests(${TEST_TARGET}): --list-test-cases 超时（上限 30s），"
        "本轮保留占位清单。请检查该目标的静态初始化是否阻塞。")
    return()
endif()

if(NOT _result EQUAL 0)
    # 不让发现失败把构建打红：Windows 首次构建时 DLL 可能尚未部署就绪。
    # 保留占位清单，ctest 仍能启动；该目标本轮没有用例级条目，但有明确告警。
    message(WARNING
        "ps_doctest_discover_tests(${TEST_TARGET}): --list-test-cases 退出码 ${_result}，"
        "本轮保留占位清单。\n${_err}")
    return()
endif()

string(REPLACE "\n" ";" _lines "${_out}")

set(_content "# 由 ps_doctest_discover_tests 生成，请勿手改。\n")
set(_count 0)
foreach(_line IN LISTS _lines)
    string(STRIP "${_line}" _line)
    if(_line STREQUAL "")
        continue()
    endif()
    # 噪声行：doctest 输出头部 "[doctest] ..." 与上下两条 ====== 分隔线。
    if(_line MATCHES "^\\[doctest\\]" OR _line MATCHES "^=+$")
        continue()
    endif()
    # 必须用旧式签名 add_test(<name> <command> <args...>)。CTest 读 TEST_INCLUDE_FILES
    # 时用的是受限解析器，不认 NAME/COMMAND 关键字：写成关键字形式会被理解成
    # "用例名就是可执行文件"，报 Could not find executable <用例名>（已实测）。
    string(APPEND _content
        "add_test(\"${TEST_PREFIX}${_line}${TEST_SUFFIX}\"\n"
        "         \"${TEST_EXECUTABLE}\" \"--test-case=${_line}\")\n")
    if(TEST_ENVIRONMENT)
        string(APPEND _content
            "set_tests_properties(\"${TEST_PREFIX}${_line}${TEST_SUFFIX}\" PROPERTIES ENVIRONMENT \"${TEST_ENVIRONMENT}\")\n")
    endif()
    if(TEST_RUN_SERIAL)
        string(APPEND _content
            "set_tests_properties(\"${TEST_PREFIX}${_line}${TEST_SUFFIX}\" PROPERTIES RUN_SERIAL TRUE)\n")
    endif()
    math(EXPR _count "${_count} + 1")
endforeach()

if(_count EQUAL 0)
    # 必须覆盖旧清单：否则上一轮构建留下的用例会被 ctest 继续跑，
    # 而它们对应的 TEST_CASE 可能已经改名或删除，结果没有意义。
    file(WRITE "${SCRIPT_FILE}" "# 目标 ${TEST_TARGET} 本轮没有发现任何用例。\n")
    message(WARNING
        "ps_doctest_discover_tests(${TEST_TARGET}): --list-test-cases 没有解析到任何用例，"
        "清单已清空。请确认该目标里确实有 TEST_CASE。")
    return()
endif()

file(WRITE "${SCRIPT_FILE}" "${_content}")

# 端到端验证 --file-write（对位 VSCode cli.ts:148-220）。
# 用 cmake -P 生成 argsFile、跑 CLI、比对结果，纯 CMake 跨平台。
set(CLI "${CLI}")
set(TMPDIR "${CMAKE_CURRENT_BINARY_DIR}/cli_file_write")
file(MAKE_DIRECTORY "${TMPDIR}")
file(WRITE "${TMPDIR}/source.txt" "file-write-ok")
file(WRITE "${TMPDIR}/target.txt" "OLD")
file(WRITE "${TMPDIR}/args.json"
    "{\"source\":\"${TMPDIR}/source.txt\",\"target\":\"${TMPDIR}/target.txt\"}")

execute_process(COMMAND "${CLI}" --file-write "${TMPDIR}/args.json"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "file-write failed rc=${rc} err=${err}")
endif()

file(READ "${TMPDIR}/target.txt" content)
if(NOT content STREQUAL "file-write-ok")
    message(FATAL_ERROR "file-write content mismatch: ${content}")
endif()
message(STATUS "file-write end-to-end OK")

cmake_minimum_required(VERSION 3.24)
project(PlotScope VERSION 0.1.0 LANGUAGES C CXX)

# 版本号与告警口径（Version 只读 Git describe，Warnings 只定义 ps_set_warnings 函数）。
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(Version)
include(Warnings)
# 环境根解析（PS_DEPS_ROOT 覆盖 + 按平台缺省）单点定义，ccache 提示等处直接复用。
include(DepsRoot)
include(DevEnvCheck)

# 可复现路径前缀：把源码树与构建目录的绝对路径规整成稳定值。
# 目的有两个：
#   1. ccache 的哈希里带 -I / -o / __FILE__ 的绝对路径。换 checkout 目录、
#      或换 build/release 与 build/debug 时这些前缀就变，缓存立刻全 miss。
#      CCACHE_BASEDIR（见 CMakePresets.json）只能相对化工作目录相关部分，
#      编译期真写进产物的路径仍要靠这里抹平。
#   2. Debug 的 DWARF 不再嵌机器相关前缀，换机器后调试器仍能定位到源码。
# -ffile-prefix-map 同时作用于 __FILE__ 与调试信息（GCC 8+ / Clang 10+）。
# 两个 build 目录统一映射成 "build"，正是为了让 Release 与 Debug 共用缓存条目之外
# 的路径前缀保持一致——注意编译类型不同（-O2 vs -g）仍各是一套哈希，不能互相命中。
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=."
        "-ffile-prefix-map=${CMAKE_BINARY_DIR}=build")
elseif(MSVC)
    # 例外：sccache 的 MSVC 参数解析不认 /pathmap，把 "/pathmap:<abs>=build" 当成
    # 第二个输入文件，于是每条 cl.exe 命令都判为 "multiple input files" 而整条拒绝
    # （Windows CI 实测 364/364 全 miss，executed 0）。sccache 作启动器时让位：
    # CI 是 compile-only 门禁、不产 PDB，Windows 本地开发不用 sccache，仍保留映射。
    if(CMAKE_C_COMPILER_LAUNCHER MATCHES "sccache" OR CMAKE_CXX_COMPILER_LAUNCHER MATCHES "sccache")
        message(STATUS "[reproducible] sccache 启动器下跳过 /pathmap（sccache 不认该参数）")
    else()
        # /pathmap 与 /experimental:deterministic 是绑定的一对：只给 /pathmap 时 cl 报
        # warning D9007（"需要 /experimental:deterministic，选项被忽略"），映射实际不
        # 生效——Windows 本机全量编译会刷出上千条 D9007，且产物里仍是绝对路径。
        add_compile_options(
            "/experimental:deterministic"
            "/pathmap:${CMAKE_SOURCE_DIR}=."
            "/pathmap:${CMAKE_BINARY_DIR}=build")
    endif()
endif()

# 第三方 C 依赖（zlib / sqlite3）：优先系统或 -DPS_LIBS_PREFIX 前缀，
# 都没有且 PS_DEPS_FETCH=ON 时按固定 URL 拉源码编静态库——Windows 上没有
# 包管理器也能一次 configure 到位。必须在 src/ 之前：toolbox 里 mdf/rosbag2 要链它。
include(Dependencies)

# 编译缓存：命中即跳过整段编译，2 核机器收益最明显。
# 默认要求 ccache 必须真的可用：装上但没进 PATH、CCACHE_DIR 不可写、被 CCACHE_DISABLE
# 关掉，都会在 configure 阶段硬失败，而不是“以为开了、实际直连编译器”。
# 完全不用缓存时显式 -DPS_USE_CCACHE=OFF。
# 两条可用性结论（能不能找到 ccache、当前环境实测能否命中）由 DevEnvCheck 的
# `setup.py prepare` 给出，这里只按结论开关，不重复判定。
option(PS_USE_CCACHE "探测 ccache 并启用编译缓存" ON)
# Linux 本地默认硬门禁；Windows 走 sccache 或系统未装 ccache 时保持可配置，
# 需要严格验收时显式 -DPS_REQUIRE_CCACHE=ON。
if(WIN32)
    set(_ps_require_ccache_default OFF)
else()
    set(_ps_require_ccache_default ON)
endif()
option(PS_REQUIRE_CCACHE "ccache 在当前 CMake 环境不可用时配置期失败" ${_ps_require_ccache_default})
if(PS_USE_CCACHE)
    # 不写 cache：旧 build 目录里残留的绝对路径在换机/换 HOME 后失效，
    # 会让 launcher 指向不存在的文件（表现为 /bin/sh: ccache: not found）。
    find_program(CCACHE_PROGRAM ccache NO_CACHE)
    # 提示里给出可核对的绝对路径；根目录解析统一走 DepsRoot.cmake
    # （PS_DEPS_ROOT 可覆盖，缺省按平台，Windows 上没有 HOME）。
    ps_deps_root(_ps_ccache_root)
    set(_ps_ccache_hint "${_ps_ccache_root}/toolchain/ccache/bin/ccache")
    if(CCACHE_PROGRAM)
        # 构建期不继承 configure 的进程环境，而 ccache 的缓存目录与策略文件（ccache.conf）
        # 都在 CCACHE_DIR 下。直接把 ccache 当启动器，换个 shell 编译就会回落到默认目录、
        # 丢策略；所以用 `cmake -E env CCACHE_DIR=<dir> ccache` 当启动器，把目录钉进
        # 生成器写出来的每条编译命令（-DCCACHE_DIR / 环境变量 / 门禁算出的值一律生效）。
        #
        # 还有第二件事必须一起钉：ccache 自己判断 MSVC 依赖输出行的前缀默认取英文
        # `Note: including file:`，中文版 cl 输出 `注意: 包含文件:`。两边对不上时 ccache
        # 不把头文件依赖存进缓存，命中回放时也不吐 /showIncludes —— Ninja 就把该 obj 的
        # 依赖记成 0 条，之后改头文件不触发重编，产出 ABI 不一致的二进制（Windows 本机
        # 实测：改 editorService.h 后 explorerViewlet.cpp.obj 不重编，双击打开文件即
        # 0xC0000005；646 个 obj 里 465 个依赖记录为空）。取 CMake 自己探测的同一份前缀
        # 透给 ccache，两边对齐；不写死中文字面量，换语言环境自动跟随。
        set(_ps_ccache_env "")
        if(DEFINED ENV{CCACHE_DIR} AND NOT "$ENV{CCACHE_DIR}" STREQUAL "")
            list(APPEND _ps_ccache_env "CCACHE_DIR=$ENV{CCACHE_DIR}")
        endif()
        if(CMAKE_CL_SHOWINCLUDES_PREFIX)
            list(APPEND _ps_ccache_env "CCACHE_MSVC_DEP_PREFIX=${CMAKE_CL_SHOWINCLUDES_PREFIX}")
        endif()
        if(_ps_ccache_env)
            set(_ps_ccache_launcher "${CMAKE_COMMAND}" -E env ${_ps_ccache_env} "${CCACHE_PROGRAM}")
        else()
            set(_ps_ccache_launcher "${CCACHE_PROGRAM}")
        endif()
        set(CMAKE_CXX_COMPILER_LAUNCHER ${_ps_ccache_launcher})
        set(CMAKE_C_COMPILER_LAUNCHER ${_ps_ccache_launcher})
        # 硬门禁只认"实测过且结论为否"：DevEnvCheck 在 CI 下提前返回，_PS_CCACHE_OK
        # 不会被定义，把"没实测"当"未通过"会让 CI 必然误红。
        if(PS_REQUIRE_CCACHE AND DEFINED _PS_CCACHE_OK AND NOT _PS_CCACHE_OK)
            message(FATAL_ERROR
                "[ccache] 门禁实测未通过：${_PS_CCACHE_MSG}（CCACHE_DIR=$ENV{CCACHE_DIR}）；"
                "修法：python3 tools/setup/setup.py check；不用缓存就 -DPS_USE_CCACHE=OFF。")
        endif()
        if(PS_REQUIRE_CCACHE AND NOT DEFINED _PS_CCACHE_OK)
            message(STATUS "[ccache] 未跑环境实测（CI 跳过 prepare），跳过硬门禁：仅确认 ${CCACHE_PROGRAM} 存在")
        endif()
        message(STATUS "[ccache] 已启用：${CCACHE_PROGRAM}")
        if(CMAKE_CL_SHOWINCLUDES_PREFIX)
            message(STATUS "[ccache] MSVC 依赖前缀已与 cl 输出对齐")
        else()
            message(STATUS "[ccache] 未取到 cl 的依赖前缀，沿用 ccache 默认（依赖记录可能为空）")
        endif()
    elseif(PS_REQUIRE_CCACHE)
        message(STATUS "[ccache] 期望的 ccache：${_ps_ccache_hint}")
        message(FATAL_ERROR
            "[ccache] PS_REQUIRE_CCACHE=ON 但没有探到 ccache；装法 python3 tools/setup/setup.py install cmake ninja ccache，"
            "非交互 shell 先 source \"${_ps_ccache_root}/env.sh\"；不用缓存就 -DPS_USE_CCACHE=OFF。")
    else()
        message(WARNING
            "[ccache] 没探到 ccache，本次构建直连编译器（编译缓存未启用）；期望 ${_ps_ccache_hint} "
            "或 PATH 上的系统 ccache。非交互 shell（agent/CI 的一次性 bash）不读 ~/.bashrc，"
            "先 source \"${_ps_ccache_root}/env.sh\"；不用缓存就 -DPS_USE_CCACHE=OFF。")
    endif()
endif()

# 编译模式：默认全量（外围 + minimal 一起编）；工作台模式只编 minimal 相关代码与测试。
# 两种模式下 src/minimal 都是必编的；PS_WORKBENCH_ONLY=ON 只是把外围 contrib/toolbox
# 关掉，不是用来"保护 minimal 不被跳过"——全量模式同样编 minimal 及其测试。
# 必须在 add_subdirectory(src/tests) 之前定义，src 与 tests 都按它分流。
option(PS_WORKBENCH_ONLY "只编译工作台 minimal 相关代码与测试（跳过外围 contrib/toolbox）" OFF)

# 测试目标开关：日常迭代只编主程序，验收时开回来。
# 关闭时 ctest 无用例可跑，这是预期行为。
option(PS_BUILD_TESTS "构建测试目标（关闭可显著缩短日常迭代构建）" ON)

# Windows 运行期依赖：Qt 的 DLL 在 <前缀>/bin，缺了 exe 双击即 0xc0000135。
# 开：构建后跑 windeployqt 拷到输出目录；关：只在 VS 调试器环境里注入 PATH。
# Linux 无此问题（Qt 由 rpath/系统库解决），该开关在非 Windows 上不起作用。
option(PS_DEPLOY_QT "Windows：构建后用 windeployqt 部署 Qt 运行库" ON)

# 顶层薄壳：src/ 工程本体 + 根 tests/ 测试。
# 全部构建逻辑在 src/CMakeLists.txt（唯一事实源）。
enable_testing()
add_subdirectory(src)
if(PS_BUILD_TESTS)
    add_subdirectory(tests)
else()
    message(STATUS "[tests] PS_BUILD_TESTS=OFF，跳过测试目标")
endif()

# 预编译头（PCH）：实验开关，产品默认关闭。
# 与 ccache 存在耦合（可能负收益），是否启用待 [I4] 实测数据决定。
# PS_PCH_TARGETS 决定开在哪些 target 上，默认空——即默认行为完全不变。
option(PS_USE_PCH "为目标启用预编译头（实验开关）" OFF)
set(PS_PCH_TARGETS "" CACHE STRING "应用 PCH 的目标列表（分号分隔，实验用）")
if(PS_USE_PCH)
    include(Pch)
    if(PS_PCH_TARGETS)
        foreach(_pch_target IN LISTS PS_PCH_TARGETS)
            ps_enable_pch(${_pch_target})
        endforeach()
    else()
        message(WARNING "[pch] PS_USE_PCH=ON 但 PS_PCH_TARGETS 为空，未启用任何 target")
    endif()
endif()

# === 边界守卫（configure 期硬失败）===
# 必须在所有 target 定义之后调用，才能检查其链接关系。
# 契约数据由唯一真源 tools/ci/architecture_contract.py 生成；CMake 侧不另抄规则。
include("${CMAKE_SOURCE_DIR}/cmake/ArchitectureContract.cmake")

# 规则与豁免说明见 cmake/LibBoundaryGuard.cmake 顶部及 AGENTS.md §5。
include("${CMAKE_SOURCE_DIR}/cmake/LibBoundaryGuard.cmake")
ps_lib_guard_boundary()

# 全层依赖方向守卫：层定义来自架构契约，拦跨层倒挂与同层横向。
include("${CMAKE_SOURCE_DIR}/cmake/LayerContractGuard.cmake")
ps_layer_guard_contract()

# 三条铁律源码级守卫（A4a）：include 黑名单 + 文件夹归属，
# 专拦"纸面合规、源码偷编"（WorkbenchLinkGuard 只看 target 链接面，看不见 include）。
include("${CMAKE_SOURCE_DIR}/cmake/ArchitectureGuard.cmake")
ps_arch_guard_contract()

# 四层契约守卫：minimal / contrib / toolbox / plugin 的链接、登记与 include 面。
include("${CMAKE_SOURCE_DIR}/cmake/ArchitectureContractGuard.cmake")

# 目录可见性（v2）：与 v1 守卫并行，configure 期违约直接 FATAL。
include("${CMAKE_SOURCE_DIR}/cmake/VisibilityGuard.cmake")
ps_architecture_guard_contract()

# === 格式化工具（开发机用）===
# 只提供显式的 `format` target（变更行格式化），不挂进默认构建：
# 构建期静默改写源码会让 lint 的 format 门禁失效，也会在并发编译下制造读写竞态。
# 详见 cmake/Format.cmake 顶部说明。
include("${CMAKE_SOURCE_DIR}/cmake/Format.cmake")

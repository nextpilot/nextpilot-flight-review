cmake_minimum_required(VERSION 3.22)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 依赖前缀：用 PS_DEPS_PREFIX（可持久化的独立 Qt/Lua 安装，不被系统镜像恢复）。
# 该前缀下是标准 usr/ 布局（include、lib、lib/cmake、lib/qt6/plugins），
# 一次性铺好后重装系统也不用重新 apt install。前缀由 python tools/ps-setup.py install qt 生成。
if(DEFINED ENV{PS_DEPS_PREFIX} AND EXISTS "$ENV{PS_DEPS_PREFIX}")
  set(PS_DEPS_PREFIX "$ENV{PS_DEPS_PREFIX}")
endif()
if(PS_DEPS_PREFIX)
  list(PREPEND CMAKE_PREFIX_PATH "${PS_DEPS_PREFIX}/usr/lib/x86_64-linux-gnu/cmake")
  link_directories("${PS_DEPS_PREFIX}/usr/lib/x86_64-linux-gnu")
  # 运行时（测试/程序）从同一个前缀加载 Qt，不依赖系统里有没有装。
  set(CMAKE_BUILD_RPATH "${PS_DEPS_PREFIX}/usr/lib/x86_64-linux-gnu")
endif()

# 复用仓库 deps/Qt：既有预设未设置 prefix 时自动指向 deps 下固定版本。
if(NOT DEFINED CMAKE_PREFIX_PATH OR CMAKE_PREFIX_PATH STREQUAL "")
  set(_ps_deps_qt "${CMAKE_SOURCE_DIR}/deps/Qt/6.2.4/gcc_64")
  if(EXISTS "${_ps_deps_qt}/lib/cmake/Qt6")
    set(CMAKE_PREFIX_PATH "${_ps_deps_qt}")
  endif()
endif()

# Core：所有层都要。Widgets/Svg：仅 GUI 层需要（CLI/headless 不链接）。
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Svg)

# === Rust kernel（数据地基）===
# Dataset 的数据本体、typed 表、ring、LOD、缓存、滤波全部由 Rust 实现；
# C++ 侧只 include ps_kernel.h 这一张 C ABI 门。ps-abi staticlib 路径相对 src/ 自身。
find_program(PS_CARGO NAMES cargo HINTS "$ENV{HOME}/.cargo/bin")
if(NOT PS_CARGO)
  message(FATAL_ERROR "找不到 cargo：Dataset 由 Rust kernel 管理，请先安装 rustup")
endif()
set(_ps_kernel_dir "${CMAKE_CURRENT_SOURCE_DIR}/kernel")

# --- Rust 工具链预检（纯本地判定，不联网）---
# `cargo` 是 rustup 的 shim：它在 WORKING_DIRECTORY（这里是 kernel/）读到 rust-toolchain.toml
# 的 channel，发现该工具链没装时会静默去 static.rust-lang.org 下载，国内网络下表现为
# "构建卡住十几分钟且没有任何输出"。这里在 configure 阶段就把这件事挑明，报错里直接给出
# 可执行的安装命令与镜像脚本，避免下一个人再靠猜。
# 设了 RUSTUP_TOOLCHAIN 时跳过：该环境变量的优先级高于 toolchain 文件，不会触发下载。
if(NOT DEFINED ENV{RUSTUP_TOOLCHAIN})
  file(STRINGS "${_ps_kernel_dir}/rust-toolchain.toml" _ps_tc_line REGEX "^channel[ \t]*=")
  if(_ps_tc_line)
    string(REGEX REPLACE "^channel[ \t]*=[ \t]*\"(.*)\".*" "\\1" _ps_tc_channel "${_ps_tc_line}")
    set(_ps_rustup_home "$ENV{RUSTUP_HOME}")
    if(NOT _ps_rustup_home)
      if(WIN32 AND DEFINED ENV{USERPROFILE})
        set(_ps_rustup_home "$ENV{USERPROFILE}/.rustup")
      else()
        set(_ps_rustup_home "$ENV{HOME}/.rustup")
      endif()
    endif()
    file(GLOB _ps_tc_installed "${_ps_rustup_home}/toolchains/${_ps_tc_channel}-*")
    if(NOT _ps_tc_installed)
      message(FATAL_ERROR
        "缺少 Rust 工具链 ${_ps_tc_channel}（由 src/kernel/rust-toolchain.toml 指定），"
        "构建时 rustup 会尝试联网下载 https://static.rust-lang.org，国内网络下常见长时间无响应。\n"
        "  先安装：rustup toolchain install ${_ps_tc_channel}\n"
        "  或用工程脚本（自动轮询代码里的国内镜像）：python tools/ps-setup.py install rust\n"
        "  若确定要用本机别的版本，显式设 RUSTUP_TOOLCHAIN 覆盖（本检查会跳过）。")
    endif()
    message(STATUS "[rust] 工具链 ${_ps_tc_channel} 已在 ${_ps_rustup_home} 安装，构建不会触发 rustup 联网")
  endif()
endif()

if(WIN32)
  set(_ps_kernel_lib "${_ps_kernel_dir}/target/release/ps_abi.lib")
else()
  set(_ps_kernel_lib "${_ps_kernel_dir}/target/release/libps_abi.a")
endif()
# 构建期必须用"门禁解析出来的那套 rustup/cargo"，不能靠调用者 shell 里恰好有多少级环境：
# cargo 是 rustup 的 shim，按 cwd 的 rust-toolchain.toml 解析 channel，而解析根是 RUSTUP_HOME。
# 门禁（ps-setup.py prepare）已把受管 RUSTUP_HOME/CARGO_HOME 落进 configure 环境，
# 这里显式带进自定义命令——否则 generate 完的 VS/ninja 规则在别的进程里跑，
# 会回退到系统 ~/.rustup，出现"拒装/缺 manifest"这类只在构建期才炸的问题。
set(_ps_cargo_env "")
foreach(_ps_var RUSTUP_HOME CARGO_HOME)
  if(DEFINED ENV{${_ps_var}} AND NOT "$ENV{${_ps_var}}" STREQUAL "")
    list(APPEND _ps_cargo_env "${_ps_var}=$ENV{${_ps_var}}")
  endif()
endforeach()
add_custom_target(ps_kernel_cargo ALL
  COMMAND "${CMAKE_COMMAND}" -E env ${_ps_cargo_env}
          "${PS_CARGO}" build --manifest-path "${_ps_kernel_dir}/Cargo.toml" -p ps-abi --release
  WORKING_DIRECTORY "${_ps_kernel_dir}"
  BYPRODUCTS "${_ps_kernel_lib}")
add_library(ps_kernel INTERFACE)
add_dependencies(ps_kernel ps_kernel_cargo)
target_include_directories(ps_kernel INTERFACE "${_ps_kernel_dir}/include")
target_link_libraries(ps_kernel INTERFACE "${_ps_kernel_lib}")
find_package(Threads REQUIRED)
# Rust std 静态链进 C++ 可执行文件时需要的系统库。
# libm / libdl 是 POSIX 专有：Windows 上不存在 m.lib，CMAKE_DL_LIBS 也为空，
# 无条件链接会让 MSVC 报 LNK1181 无法打开 "m.lib"。
target_link_libraries(ps_kernel INTERFACE Threads::Threads)
if(UNIX)
  target_link_libraries(ps_kernel INTERFACE ${CMAKE_DL_LIBS} m)
endif()
if(WIN32)
  # Rust std 的 Windows 后端会引用 winsock、ntdll 与 futex 的原生符号，
  # 静态链进 C++ 可执行文件时必须显式补上这些系统库，否则 LNK2019。
  # synchronization 提供 WaitOnAddress / WakeByAddress*。
  target_link_libraries(ps_kernel INTERFACE
    ws2_32 ntdll userenv bcrypt advapi32 ole32 oleaut32 synchronization)
endif()

# === 公共基础头（header-only，最底层）===
# Result.h 归位到这里：dataset / registry / intent / uischema 等机制库共享，
# 又不让 core 与机制库形成循环依赖。必须先于 core 定义。
include("${CMAKE_SOURCE_DIR}/cmake/RuntimeDeploy.cmake")  # 提供 ps_deploy_windows_runtime_all，必须早于任何 add_subdirectory

# === 第三方源码统一根：仓库内 3rdparty ===
# 必须早于 libs：protocol 与 modules/script 都要链 lua::lua。
# 各子目录只引用 ${PS_THIRDPARTY_DIR}/<库>，不再各自拼 ../../../deps 之类的写死路径；
# 换落点、换目录布局只改这一处。
set(PS_THIRDPARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty"
    CACHE PATH "第三方锁版本库源码根目录")

# Lua 5.5.1（MIT）—— 脚本后端，源码编库（目标 lua::lua），Linux/Windows 吃同一份输入
add_subdirectory("${PS_THIRDPARTY_DIR}/lua" "${CMAKE_CURRENT_BINARY_DIR}/3rdparty/lua"
                 EXCLUDE_FROM_ALL)

add_subdirectory(libs/foundation)

# 实例化服务（VSCode platform/instantiation 对位）：按 id 注册/取用服务实例。
# 纯 Qt Core，headless 可用；不依赖任何机制库，故紧随 foundation 定义。
add_subdirectory(libs/instantiation)

# Arrow 导入导出通道（nanoarrow，纯转换库；不依赖 Qt/kernel/上层）。
add_subdirectory(libs/arrow)

# === 注册表最小核（header-only，先于 core 定义）===
add_subdirectory(libs/registry)

# === 数据地基（可独立链接，先于 core 定义）===
# Dataset/DataRepository 只依赖 Rust kernel + Qt Core + foundation；
# core  PUBLIC 链它，消费者得以只链 dataset 而不吞整个骨架。
add_subdirectory(libs/dataset)

# 意图契约库：Intent/Job/执行器抽象，只依赖 foundation + Qt Core。
add_subdirectory(libs/intent)

# 命令/键位/when 求值：纯数据契约库，headless 与 GUI 共用（契约 D7/D15）。
add_subdirectory(libs/command)

# schema 契约与渲染：ParamSpec metadata -> FormSchema -> QWidget。
add_subdirectory(libs/uischema)

# 通用 UI 控件库：跨模块复用的控件级底座（Transform/Filter/脚本配置弹窗）。
# 只依赖 libs + Qt，不含任何业务模块/dataset/toolbox 依赖。
add_subdirectory(libs/widget)

# 消息解析契约与 C ABI（IMessageParser / ParserHub / ps_*_spi）。
add_subdirectory(libs/parser)

# 运行态容器：AppContext + 设置 + 摄取 + 交互注册（唯一实例在 app）。
add_subdirectory(libs/context)

# B7 core 已消亡：类型全部迁入 libs/*，消费者直接链对应库。
add_subdirectory(libs/recording)

# 工作台契约（VSCode 对位）：access 接口 + vscode.* 服务接口 + IWorkbenchContribution。
# 依赖 dataset/intent/recording/instantiation，故在这些地基库之后定义。
add_subdirectory(libs/workbench)

add_subdirectory(application/host)

# === 协议逻辑库（顺序段协议解码内核）===
# 纯逻辑（只 Qt Core），SPI 解析器与协议编辑器共用；放在 toolbox 之前。
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/libs/protocol" "${CMAKE_CURRENT_BINARY_DIR}/libs/protocol")
add_subdirectory(application/modules/data)
add_subdirectory(application/modules/plot)
add_subdirectory(application/modules/script)
add_subdirectory(application/modules/protocol)
add_subdirectory(application/modules/analysis)
add_subdirectory(application/modules/settings)
add_subdirectory(application/modules/workspace)
add_subdirectory(application/modules/report)
# 工具箱按业务领域组织：common / autopilot / automotive / robotics / gnss。
# 每个领域一个包，静态自注册（PS_REGISTER_PACK）。
add_subdirectory(toolbox/common)
add_subdirectory(toolbox/autopilot)
add_subdirectory(toolbox/autopilot/apbin)
add_subdirectory(toolbox/automotive)
add_subdirectory(toolbox/automotive/mdf)
add_subdirectory(toolbox/automotive/blf)
add_subdirectory(toolbox/robotics)
add_subdirectory(toolbox/robotics/rosbag2)
add_subdirectory(toolbox/gnss)
# 工具箱装配层（Toolbox/PluginScanner）已并入 host：装配是组合根能力，
# 不属领域包。见 host/CMakeLists.txt。
add_subdirectory(application/app)

# === GUI 第三方组件（复用仓库已 vendored 的源码，不联网、不引新依赖）===
# SARibbon（MIT）—— ribbon 结构层
# Qt-ADS（LGPL-2.1）—— 停靠系统，以共享库方式链接（老仓库同为 SHARED）
set(SARIBBON_BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
set(SARIBBON_BUILD_EXAMPLES   OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS               OFF CACHE BOOL "" FORCE)
set(SARIBBON_USE_FRAMELESS_LIB OFF CACHE BOOL "" FORCE)
set(SARIBBON_INSTALL_IN_CURRENT_DIR OFF CACHE BOOL "" FORCE)
add_subdirectory("${PS_THIRDPARTY_DIR}/saribbon"
                 "${CMAKE_CURRENT_BINARY_DIR}/3rdparty/saribbon" EXCLUDE_FROM_ALL)
add_subdirectory("${PS_THIRDPARTY_DIR}/ads"
                 "${CMAKE_CURRENT_BINARY_DIR}/3rdparty/ads" EXCLUDE_FROM_ALL)

# === 独立绘图库（fastplot）===
# 只依赖 Qt Widgets，不依赖 ps_context；只允许 GUI 侧链接。
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/libs/fastplot" "${CMAKE_CURRENT_BINARY_DIR}/libs/fastplot")

add_subdirectory(application/gui)
add_subdirectory(application/assembly)
# 裸壳独立产物：只链 ps_gui + libs + Qt，零模块（PS_BUILD_BARE 默认 ON）。
add_subdirectory(application/bare)
# 装配层工具 / 基准产物（可链模块与工具箱）。
add_subdirectory(application/tools)

# 最小 app 闭包守卫（契约 §11 / 验收 20）：必须在 ps_assembly 等全部 target 定义后调用，
# 才能递归覆盖 ps_app → ps_assembly 这条新链，确保业务模块没从装配层渗进最小 app。
include(${CMAKE_SOURCE_DIR}/cmake/ShellLinkGuard.cmake)
ps_guard_closure_has_no_business(ps_app)

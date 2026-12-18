cmake_minimum_required(VERSION 3.22)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 依赖前缀：用 PS_DEPS_PREFIX（可持久化的独立 Qt/Lua 安装，不被系统镜像恢复）。
# 该前缀下是标准 usr/ 布局（include、lib、lib/cmake、lib/qt6/plugins），
# 一次性铺好后重装系统也不用重新 apt install。前缀由 python tools/setup/setup.py install qt 生成。
if(DEFINED ENV{PS_DEPS_PREFIX} AND EXISTS "$ENV{PS_DEPS_PREFIX}")
  set(PS_DEPS_PREFIX "$ENV{PS_DEPS_PREFIX}")
endif()
if(PS_DEPS_PREFIX)
  list(PREPEND CMAKE_PREFIX_PATH "${PS_DEPS_PREFIX}/usr/lib/x86_64-linux-gnu/cmake")
  link_directories("${PS_DEPS_PREFIX}/usr/lib/x86_64-linux-gnu")
  # 运行时（测试/程序）从同一个前缀加载 Qt，不依赖系统里有没有装。
  set(CMAKE_BUILD_RPATH "${PS_DEPS_PREFIX}/usr/lib/x86_64-linux-gnu")
endif()

# Core：所有层都要。Widgets/Svg：仅 GUI 层需要（CLI/headless 不链接）。
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Svg Sql Network)

# 编译模式开关 PS_WORKBENCH_ONLY 已在顶层 CMakeLists.txt 定义（两种模式共享）。
# 两种模式下 src/minimal 全部必编；工作台模式只把 plotscope 树里的业务包
# （plotscope/workbench/contrib、plotscope/toolbox）关掉，全量模式（默认 OFF）编整棵 plotscope + minimal。
# 具体分流见下方各 add_subdirectory 守卫。
#
# 装配线为什么留在这里：业务包与 minimal 的 target 交替依赖（arrow 要早于工具箱、
# 解析器 TU 要早于 dataload 摄取链、贡献包要晚于工作台契约），整段搬进
# plotscope/CMakeLists.txt 会打乱顺序。plotscope/CMakeLists.txt 只管自包含的底座与
# 数据平面，业务包的装配仍由本文件按顺序接线。

# === Rust kernel（数据地基，仅全量模式）===
# Dataset 的数据本体、typed 表、ring、LOD、缓存、滤波全部由 Rust 实现；
# C++ 侧只 include ps_kernel.h 这一张 C ABI 门。ps-abi staticlib 路径相对 src/ 自身。
# kernel 属数据地基，随 dataset 一起只在全量模式编；工作台模式只编 minimal。
# Threads 是 minimal 与 kernel 共用的系统依赖，故提到守卫外、两种模式都解析。
find_package(Threads REQUIRED)
if(NOT PS_WORKBENCH_ONLY)
find_program(PS_CARGO NAMES cargo HINTS "$ENV{HOME}/.cargo/bin")
if(NOT PS_CARGO)
  message(FATAL_ERROR "找不到 cargo：Dataset 由 Rust kernel 管理，请先安装 rustup")
endif()
set(_ps_kernel_dir "${CMAKE_SOURCE_DIR}/src/plotscope/dataengine/common/model/kernel")

# --- Rust 工具链预检（纯本地判定，不联网）---
# `cargo` 是 rustup 的 shim：它在 WORKING_DIRECTORY（这里是 src/plotscope/dataengine/common/model/kernel/）读到 rust-toolchain.toml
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
        "缺少 Rust 工具链 ${_ps_tc_channel}（由 src/plotscope/dataengine/common/model/kernel/rust-toolchain.toml 指定），"
        "构建时 rustup 会尝试联网下载 https://static.rust-lang.org，国内网络下常见长时间无响应。\n"
        "  先安装：rustup toolchain install ${_ps_tc_channel}\n"
        "  或用工程脚本（自动轮询代码里的国内镜像）：python tools/setup/setup.py install rust\n"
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
# 门禁（setup.py prepare）已把受管 RUSTUP_HOME/CARGO_HOME 落进 configure 环境，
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
target_include_directories(ps_kernel INTERFACE "${_ps_kernel_dir}")
target_link_libraries(ps_kernel INTERFACE "${_ps_kernel_lib}")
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
endif() # NOT PS_WORKBENCH_ONLY：Rust kernel / dataset 数据地基仅全量模式编

# === 公共基础头（header-only，最底层）===
# errors.h 归位到这里：dataset / registry / intent / uischema 等机制库共享，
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

# Scintilla 5.6.9 + Lexilla 5.6.0（HPND）—— 文本编辑器内核与 Lua/Python lexer。
# 只由产品侧编辑器 contribution 链接，不进 plotscope-minimal 闭包；见各自 VENDOR.md。
add_subdirectory("${PS_THIRDPARTY_DIR}/scintilla" "${CMAKE_CURRENT_BINARY_DIR}/3rdparty/scintilla"
                 EXCLUDE_FROM_ALL)
add_subdirectory("${PS_THIRDPARTY_DIR}/lexilla" "${CMAKE_CURRENT_BINARY_DIR}/3rdparty/lexilla"
                 EXCLUDE_FROM_ALL)

add_subdirectory(minimal/base/common)

# 实例化服务（VSCode platform/instantiation 对位）：按 id 注册/取用服务实例。
# 纯 Qt Core，headless 可用；不依赖任何机制库，故紧随 foundation 定义。
add_subdirectory(minimal/platform/instantiation)

# plotscope 子树的构建目录统一落 build/plotscope。
# 产品可执行文件就叫 plotscope，产物写在 build/src/plotscope；子树若按默认在
# build/src/plotscope/ 下建目录，链接期会 "cannot open output file src/plotscope:
# Is a directory"（Linux/macOS 实测；Windows 因 .exe 后缀侥幸不撞）。
function(add_plotscope_subdirectory _rel)
  string(REGEX REPLACE "^plotscope/" "" _rest "${_rel}")
  add_subdirectory("${_rel}" "${CMAKE_BINARY_DIR}/plotscope/${_rest}")
endfunction()

# Arrow 导入导出通道（nanoarrow，纯转换库；不依赖 Qt/kernel/上层）。
if(NOT PS_WORKBENCH_ONLY)
  add_plotscope_subdirectory(plotscope/workbench/contrib/plotting/common/chart/arrow)
endif()

# === 注册表最小核（header-only，先于 core 定义）===

# 意图契约库：Intent/Job/执行器抽象，只依赖 foundation + Qt Core。

# 命令/键位/when 求值：纯数据契约库，headless 与 GUI 共用（契约 D7/D15）。
add_subdirectory(minimal/platform/contextkey)
add_subdirectory(minimal/platform/keybinding)
add_subdirectory(minimal/platform/commands)
# 菜单标识与注册（MenuId / MenuRegistry）：源与构建定义同处 platform/actions/common。
add_subdirectory(minimal/platform/actions)
add_subdirectory(minimal/platform/contextview) # 右键菜单宿主（contextview）
add_subdirectory(minimal/workbench/contrib/debug/common)

# schema 契约与渲染：ParamSpec metadata -> FormSchema -> QWidget。
add_subdirectory(minimal/platform/theme)

# 通用 UI 控件库：跨模块复用的控件级底座（Transform/Filter/脚本配置弹窗）。
# 只依赖 libs + Qt，不含任何业务模块/dataset/toolbox 依赖。
add_subdirectory(minimal/base/browser)

# 存储骨架：对位 VSCode base/parts/storage（IStorageDatabase / IStorage / Storage / SQLiteStorageDatabase），
# 不含服务语义；platform/storage 的 AbstractStorageService 在其上落盘。
add_subdirectory(minimal/base/parts/storage)

# 沙箱公共契约：对位 VSCode base/parts/sandbox（ISandboxConfiguration），
# 供 platform/window 的 INativeWindowConfiguration 真继承；纯声明头，不含服务语义。
add_subdirectory(minimal/base/parts/sandbox)

# 消息解析契约与 C ABI / 摄取逻辑库 / 内置解析器：均属外围业务，仅全量模式编。
# 工作台模式不消费这些库（数据摄取/协议页贡献都不在 minimal 闭包内）。
if(NOT PS_WORKBENCH_ONLY)
  # plotscope 树（产品底座 + 数据平面）：base/common/result.h 与错误码表、
  # dataset/common 的 uischema 参数表契约、parser 契约与 provider 注册底座、
  # transform 适配，以及数据地基 ps_dataset（Dataset 门面 + DatasetTable + Rust kernel）。
  # 只有全量模式编：minimal（qcodelite）要能独立复用，骨架闭包不引 plotscope 任何一件。
  # 必须先于消费者（dataload 摄取链、protocol 页贡献）定义。
  # 二进制目录显式落到 build/plotscope：产品可执行文件就叫 plotscope，产物写在
  # build/src/plotscope，默认 add_subdirectory 会在同名位置建目录，链接期直接
  # "cannot open output file src/plotscope: Is a directory"（Linux/macOS 实测）。
  add_subdirectory(plotscope "${CMAKE_BINARY_DIR}/plotscope")
  # 完整版 ps_parser（含 IMessageParser→uischema）内部已按同开关守卫。

  # 摄取逻辑库（IngestOrchestrator/Pipeline/ParserCatalog/StorageService 等）：
  # 只编不依赖已删 SettingsStore/Intent 的可编类；ScriptFacade 等死符号类物理删除。
  add_plotscope_subdirectory(plotscope/dataengine/ingest)

  # 内置解析器实现（OBJECT 库，静态自注册进 parserProviders）：
  # 只编纯 SPI 实现（字节→批），不编依赖 Intent 的 CsvFormatParser/CustomProtocolFormatParser
  # 声明层（那是 AppContext 工具箱的 IMessageParser 门面，data.load 不需要）。
  add_library(ps_parsers_builtin OBJECT
      plotscope/dataengine/contrib/common/CsvParser.cpp
      plotscope/dataengine/contrib/common/CsvParser.h
      plotscope/dataengine/contrib/common/CustomProtocolParser.cpp
      plotscope/dataengine/contrib/common/CustomProtocolParser.h
      plotscope/dataengine/contrib/common/PspxParser.cpp
      plotscope/dataengine/contrib/common/PspxParser.h
  )
  target_include_directories(ps_parsers_builtin PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/plotscope/dataengine/contrib/common)
  # CustomProtocolParser 用 ps_protocol 的 SequentialCodec；PspxParser 同理。
  target_link_libraries(ps_parsers_builtin PUBLIC ps_parser_core ps_protocol)
  set_target_properties(ps_parsers_builtin PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

# 运行态容器：AppContext + 设置 + 摄取 + 交互注册（唯一实例在 app）。
add_subdirectory(minimal/platform/configuration)
add_subdirectory(minimal/platform/log)
# MarkerSeverity 契约归位 platform/markers（对位 markers.ts:62）。
add_subdirectory(minimal/platform/markers)
# platform/clipboard：IClipboardService 契约 + Qt 承载实现（对位 clipboardService.ts）。
# 编辑区 Cut/Copy/Paste 命令经此取用，不直接摸 QApplication::clipboard。
add_subdirectory(minimal/platform/clipboard)

# A0-M7h：VSCode platform 服务面补齐（workspace/environment/notification/dialogs/telemetry）。
# 均为纯 Qt Core 的 platform 服务，headless 与 GUI 共用；dialogs/telemetry 默认实现
# 不引入 QWidget（headless 安全），UI 呈现由上层注入。
add_subdirectory(minimal/platform/workspace)
add_subdirectory(minimal/platform/environment)
add_subdirectory(minimal/platform/storage)
add_subdirectory(minimal/platform/notification)
# platform/accessibility：IAccessibilityService 契约 + AccessibilityService 实现（对位
# accessibilityStatus 状态栏项的数据源）。属 minimal 工作台地基，两种模式都编。
add_subdirectory(minimal/platform/accessibility)
add_subdirectory(minimal/platform/dialogs)
add_subdirectory(minimal/platform/telemetry)
# platform/policy：PolicyDefinition / PolicyValue 与 IPolicyService 契约（纯头）。
add_subdirectory(minimal/platform/policy)
add_subdirectory(minimal/workbench/services/configuration)
add_subdirectory(minimal/workbench/services/notification)
add_subdirectory(minimal/workbench/services/dialogs)
add_subdirectory(minimal/workbench/services/textmodelResolver)
add_subdirectory(minimal/workbench/services/workingCopy)
# 扩展点注册机制（对位基准 workbench/services/extensions/common/extensionsRegistry.ts）：
# 工作台扩展服务与业务侧的声明方共用，故早于两者定义。
add_subdirectory(minimal/workbench/services/extensions/common)

# B7 core 已消亡：类型全部迁入 libs/*，消费者直接链对应库。

# 工作台契约（VSCode 对位）：access 接口 + vscode.* 服务接口 + IWorkbenchContribution。
# 依赖 dataset/intent/recording/instantiation，故在这些地基库之后定义。
add_subdirectory(minimal/workbench/common)

# 语言服务（对位 VSCode ILanguageService）：contributes.languages 注册 +
# 路径/首行 → languageId + files.associations 覆盖。依赖 ps_contributions，故在 common 之后。
add_subdirectory(minimal/editor/common)


# 业务扩展整包不进构建——目录与代码原位保留，只是不编译、不测试。
# 接回一个扩展就把它从下面的跳过段里挪出来；一次只接一个，接一个绿一个。
if(PS_WORKBENCH_ONLY)
    message(STATUS "[装配] 工作台模式：跳过 plotscope 的业务包（contrib / toolbox）")
else()
# === 工作台共用呈现件 ===
# workbench/common 只剩 uischema 的呈现面：参数表单渲染与菜单图标取色，链接 ps_uischema
# 契约与 ps_workbench_theme；契约那一半已归位 dataengine/common/uischema。
add_plotscope_subdirectory(plotscope/workbench/common)
add_plotscope_subdirectory(plotscope/workbench/contrib/report)
# 工具箱按业务领域组织：common / autopilot / automotive / robotics / gnss。
# 每个领域一个包，保留格式声明层与 SPI 解析器；旧 Pack 机制（PS_REGISTER_PACK）已删除。
add_plotscope_subdirectory(plotscope/toolbox/autopilot)
add_plotscope_subdirectory(plotscope/toolbox/autopilot/apbin)
add_plotscope_subdirectory(plotscope/toolbox/automotive)
add_plotscope_subdirectory(plotscope/toolbox/automotive/mdf)
add_plotscope_subdirectory(plotscope/toolbox/automotive/blf)
add_plotscope_subdirectory(plotscope/toolbox/robotics)
add_plotscope_subdirectory(plotscope/toolbox/robotics/rosbag2)
add_plotscope_subdirectory(plotscope/toolbox/gnss)
endif()
# 工具箱装配层（Toolbox/PluginScanner）已并入 host：装配是组合根能力，
# 不属领域包。见 workbench/services/host/CMakeLists.txt。
# 注：code/（组合根 + 两个入口面）必须晚于 workbench/browser（ps_workbench_browser*）与
# workbench/services/assembly（ps_assembly、PS_PRODUCT_MODULES），入口才能链到它们。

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

add_subdirectory(minimal/platform/product/common)
add_subdirectory(minimal/workbench/services/statusbar/browser)
add_subdirectory(minimal/workbench/browser/actions)
add_subdirectory(minimal/workbench/browser)
# workbench/contrib 与内置编辑器装配相关的自注册 TU（files/codeEditor/debug）。
add_subdirectory(minimal/workbench/contrib)

# ps_minimal：裸壳的唯一导出面。第三方/业务模块只链它，不逐个记 ps_workbench_browser/ps_workbench_common/...
# include 根导出到 src/，跨层 include 必须写 "minimal/platform/..."（见 ARCHITECTURE）。
add_library(ps_minimal INTERFACE)
target_include_directories(ps_minimal INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_minimal INTERFACE
    ps_workbench_browser ps_workbench_theme ps_base_browser ps_workbench_actions
    ps_configuration ps_log ps_statusbar ps_commands ps_contextkey ps_keybinding ps_product ps_actions ps_debug ps_contributions ps_views ps_workbench_common ps_contextview ps_language_service
    ps_instantiation ps_foundation ps_editor_group_model
    ps_workspace ps_environment ps_storage ps_notification ps_dialogs ps_telemetry
    ps_policy ps_sandbox_base
    ads::ads SARibbonBar::SARibbonBar
    Qt6::Widgets Qt6::Gui Qt6::Core)
target_compile_features(ps_minimal INTERFACE cxx_std_17)

# 工作台测试夹具：两种模式都编，但都不进 plotscope-minimal 链接闭包。
# - hello：只依赖 ps_minimal 公开面，验证 minimal 的内置扩展闭环（教学示例，不随产品链接）。
# - Scintilla：内置编辑器 ps_editor_scintilla（已归位 minimal），只链 minimal 骨架库 + vendored scintilla/lexilla，验证编辑器贡献注册。
add_plotscope_subdirectory(plotscope/workbench/contrib/examples/hello)

# Scintilla 文本编辑器：已从 contrib 归位 minimal 内置编辑器（ps_editor_scintilla）。
# 控件核心在 editor/browser/widget/scintilla，贡献注册直接放 editor/contrib/
# （Scintilla 是编辑器贡献，不另套 feature 子目录）。
add_subdirectory(minimal/editor/browser/widget/scintilla)

# 其余 Workbench Contribution / 业务模块：随产品目标链接，只在全量模式编。
# 工作台模式不产 plotscope 产品目标（见下方 if(TARGET ps_contrib_scripting)），
# 这些 contrib 在工作台模式下也没有消费者，统一跳过。
if(NOT PS_WORKBENCH_ONLY)
  # scripting：Lua 脚本后端贡献，不进 minimal 闭包。
  add_plotscope_subdirectory(plotscope/workbench/contrib/scripting)
  # protocol：协议页贡献。
  add_plotscope_subdirectory(plotscope/workbench/contrib/protocol)
  # plot：绘图页贡献。
  add_plotscope_subdirectory(plotscope/workbench/contrib/plotting)
  # recording：录制（sink）独立模块，格式 × 后端正交组合。
  add_plotscope_subdirectory(plotscope/dataengine/recording)
  # 数据引擎取数口实现：自注册 TU，须在摄取与录制之后接线。
  add_plotscope_subdirectory(plotscope/dataengine/services)
  # dataset：数据工作台贡献（地基库 ps_dataset / ps_context / ps_parser 已在上方全量段编入）。
  add_plotscope_subdirectory(plotscope/workbench/contrib/dataload)
  # MCP stdio 桥 + AI 工具门面贡献，只在 plotscope 入口的 --mcp 路径启用。
  add_plotscope_subdirectory(plotscope/workbench/contrib/mcp)
endif()


# 最小发行体入口只依赖 minimal 自身：产品入口在 minimal/code（GUI/CLI 两个 target），顶层 code/ 已删除。
add_subdirectory(minimal/code)

# 产品目标：复用 minimal 的唯一入口 main.cpp，只多链接 contribution。
# 不新增 main、不新增组合根；入口的产品身份仍是 minimal spec，产品差异只在链接面。
if(TARGET ps_contrib_scripting)
    add_executable(plotscope
        ${CMAKE_CURRENT_SOURCE_DIR}/minimal/code/electron-main/main.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/minimal/code/electron-main/app.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/minimal/code/electron-browser/workbench/workbench.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/minimal/code/electron-main/windowsConsole.cpp)
    # 应用身份 = 产品名，决定 settings.json 落盘目录（%LOCALAPPDATA%\plotscope）。
    target_compile_definitions(plotscope PRIVATE
        PS_PRODUCT_NAME="plotscope"
    )
    # 对位 VSCode Code.exe：GUI 子系统，双击不挂控制台窗口。终端里的 --version/--help
    # 由入口首行的 routeStdioToConsole(false) 接回父控制台；命令行能力本身归 plotscope-cli。
    set_target_properties(plotscope PROPERTIES WIN32_EXECUTABLE TRUE)
    # ps_parsers_builtin 是 OBJECT 库：内置解析器的 PS_REGISTER_PARSER 自注册 TU
    # 必须显式链进最终二进制（OBJECT 库经另一 OBJECT 库传递不会自动进 exe）。
    target_link_libraries(plotscope PRIVATE ps_contrib_scripting ps_contrib_protocol ps_contrib_plot ps_editor_scintilla ps_workbench_contrib ps_contrib_dataload ps_dataengine_service ps_contrib_mcp ps_parsers_builtin ps_headless_services ps_minimal ps_workbench_browser ps_workbench_theme ps_base_browser ps_cli_core)
    set_target_properties(plotscope PROPERTIES AUTOMOC ON)
    # 与 plotscope-minimal 同一套 Windows 部署：产品目标也要把 Qt/runtime 放到 exe 旁，
    # 否则 ctest 起产品目标会 0xc0000135（DLL not found）。
    ps_deploy_windows_runtime(plotscope)
    ps_deploy_windows_qt(plotscope)
    add_test(NAME plotscope_contributions COMMAND plotscope --contributions)
    set_tests_properties(plotscope_contributions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_test(NAME plotscope_smoke COMMAND plotscope --smoke)
    set_tests_properties(plotscope_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # plotscope-cli —— minimal+contrib 的 headless CLI（对位 VSCode cli.ts 的 CLI-only 分支）：
    # 复用同一份 cli.cpp 入口与 ps_cli_core 解析/诊断，只多链 contrib 让静态注册进进程级表。
    # 不建 QApplication、不起窗口，命令集与另外三个产物一致。
    ps_add_cli_target(plotscope-cli plotscope-cli)
    # contrib OBJECT 库的编辑器实现依赖 Widgets 符号，故补链 Qt6::Widgets/Gui；
    # 入口仍是 QCoreApplication，不建窗口——链接面带 Widgets ≠ 运行时起 GUI。
    target_link_libraries(plotscope-cli PRIVATE ps_contrib_scripting ps_contrib_protocol ps_contrib_plot ps_contrib_dataload ps_dataengine_service ps_parsers_builtin ps_headless_services Qt6::Widgets Qt6::Gui)
    add_test(NAME plotscope-cli_contributions COMMAND plotscope-cli --contributions)
    add_test(NAME plotscope-cli_version COMMAND plotscope-cli --version)
    add_test(NAME plotscope-cli_help COMMAND plotscope-cli --help)
    add_test(NAME plotscope-cli_status COMMAND plotscope-cli --status)
    set_tests_properties(plotscope-cli_status PROPERTIES
        PASS_REGULAR_EXPRESSION "Version:.*\nOS Version:")
    # --file-write 端到端（对位 cli.ts:148-220）：cmake -P 生成 argsFile → 跑 CLI → 比对目标文件。
    add_test(NAME plotscope-cli_file_write
        COMMAND ${CMAKE_COMMAND}
            -DCLI=$<TARGET_FILE:plotscope-cli>
            -P ${CMAKE_SOURCE_DIR}/tests/cli_file_write_test.cmake)
    # 贡献命令随链接面增长：--plot-types 只在链了 ps_contrib_plot 的 contrib 产物存在。
    add_test(NAME plotscope-cli_plot_types COMMAND plotscope-cli --plot-types)
    set_tests_properties(plotscope-cli_plot_types PROPERTIES
        PASS_REGULAR_EXPRESSION "timeseries")
    # --script：headless 装配壳服务 + Starting 贡献，脚本内 app.call 走 command 能力面。
    add_test(NAME plotscope-cli_script COMMAND plotscope-cli --script ${CMAKE_SOURCE_DIR}/tests/cli_script_demo.lua)
    set_tests_properties(plotscope-cli_script PROPERTIES
        PASS_REGULAR_EXPRESSION "cli script ok: dataset id")
endif()
# 空工作台独立产物：只链 ps_workbench_browser + libs + Qt，零模块（PS_BUILD_MINIMAL 默认 ON）。

# 最小工作台闭包守卫：递归检查 plotscope-minimal，业务 target 一个都不许进。
ps_guard_closure_has_no_business(plotscope-minimal)

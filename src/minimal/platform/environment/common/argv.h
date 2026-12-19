#pragma once

// 对位 VSCode `src/vs/platform/environment/common/argv.ts`：原生命令行参数接口。
// 逐字对齐 `INativeCliOptions`(argv.ts:6-10) 与 `NativeParsedArgs`(argv.ts:15-184)。
// 字段名 / 拼写 / 连字符与基准逐字一致（含 TS 键的引号形式，C++ 保留为合法标识符时见下）。
//
// 承载差异（如实登记）：TS 的可选字段 `x?: T` 以 `std::optional<T>` 表达；
// 带连字符的键（如 `--user-data-dir`）在 C++ 不能以原样作标识符，按 base 名转下划线
// （`user_data_dir`），并在 `argv.cpp` 的 `OPTION_FIELD_NAMES` 表中登记 "flag 名 ↔ 字段" 映射——
// 这是语言层不可避免的承载差异，flag 对外拼写仍逐字对位基准，不改。
// 联合字面量类型（`'on' | 'off'`）以 enum class 承载。

#include <QString>
#include <QStringList>

#include <optional>

namespace nextpilot::plotscope::environment {

// 对位 argv.ts:6-10 INativeCliOptions
struct INativeCliOptions
{
    std::optional<QString> cli_data_dir;    // 'cli-data-dir'
    std::optional<bool> disable_telemetry;  // 'disable-telemetry'
    std::optional<QString> telemetry_level; // 'telemetry-level'
};

// 对位 argv.ts:151 'sync'?: 'on' | 'off'
// 语言差异可豁免：基准是字符串字面量联合 'on'|'off'（无具名类型），C++ 以 enum class 承载；
// 两值语义逐一对位，只换实现形式，功能与结果一致。
enum class SyncMode
{
    On,
    Off,
};

// 对位 argv.ts:15-184 NativeParsedArgs。字段顺序按基准分组与出现顺序排列。
struct NativeParsedArgs
{
    // subcommands (argv.ts:17-37)
    std::optional<INativeCliOptions> tunnel;
    std::optional<INativeCliOptions> serve_web; // 'serve-web'
    std::optional<INativeCliOptions> agent;
    struct ChatArgs
    {
        QStringList _;
        QStringList add_file; // 'add-file'
        std::optional<QString> mode;
        std::optional<bool> maximize;
        std::optional<bool> reuse_window; // 'reuse-window'
        std::optional<bool> new_window;   // 'new-window'
        std::optional<QString> profile;
        std::optional<bool> help;
    };
    std::optional<ChatArgs> chat;

    // arguments (argv.ts:39-184)
    QStringList _;          // main arguments
    QStringList folder_uri; // 'folder-uri'
    QStringList file_uri;   // 'file-uri'
    QStringList _urls;      // '_urls'
    std::optional<bool> help;
    std::optional<bool> version;
    std::optional<bool> telemetry;
    std::optional<bool> status;
    std::optional<bool> wait;
    std::optional<QString> waitMarkerFilePath;
    std::optional<bool> diff;
    std::optional<bool> merge;
    std::optional<bool> add;
    std::optional<bool> remove;
    std::optional<bool> goto_;        // 'goto'（C++ 关键字回避，见映射表）
    std::optional<bool> new_window;   // 'new-window'
    std::optional<bool> reuse_window; // 'reuse-window'
    std::optional<bool> agents;
    std::optional<QString> session_title_base64; // 'session-title-base64'
    std::optional<QString> locale;
    std::optional<QString> user_data_dir; // 'user-data-dir'
    std::optional<QString> profile;
    std::optional<bool> prof_startup;                  // 'prof-startup'
    std::optional<QString> prof_startup_prefix;        // 'prof-startup-prefix'
    std::optional<QString> prof_append_timers;         // 'prof-append-timers'
    QStringList prof_duration_markers;                 // 'prof-duration-markers'
    std::optional<QString> prof_duration_markers_file; // 'prof-duration-markers-file'
    std::optional<bool> prof_v8_extensions;            // 'prof-v8-extensions'
    std::optional<bool> no_cached_data;                // 'no-cached-data'
    std::optional<bool> verbose;
    std::optional<bool> trace;
    std::optional<bool> trace_memory_infra;       // 'trace-memory-infra'
    std::optional<QString> trace_category_filter; // 'trace-category-filter'
    std::optional<QString> trace_options;         // 'trace-options'
    std::optional<bool> open_devtools;            // 'open-devtools'
    QStringList log;
    std::optional<bool> logExtensionHostCommunication;
    std::optional<QString> extensions_dir;          // 'extensions-dir'
    std::optional<QString> extensions_download_dir; // 'extensions-download-dir'
    std::optional<QString> builtin_extensions_dir;  // 'builtin-extensions-dir'
    std::optional<QString> shared_data_dir;         // 'shared-data-dir'
    std::optional<QString> agent_plugins_dir;       // 'agent-plugins-dir'
    std::optional<QString> agents_user_data_dir;    // 'agents-user-data-dir'
    std::optional<QString> agents_extensions_dir;   // 'agents-extensions-dir'
    QStringList extensionDevelopmentPath;
    std::optional<QString> extensionTestsPath;
    std::optional<bool> hidden_window; // 'hidden-window'
    QStringList extensionDevelopmentKind;
    std::optional<QString> extensionEnvironment;
    std::optional<QString> inspect_extensions;     // 'inspect-extensions'
    std::optional<QString> inspect_brk_extensions; // 'inspect-brk-extensions'
    std::optional<QString> debugId;
    std::optional<bool> debugRenderer;
    std::optional<QString> inspect_ptyhost;           // 'inspect-ptyhost'
    std::optional<QString> inspect_brk_ptyhost;       // 'inspect-brk-ptyhost'
    std::optional<QString> inspect_agenthost;         // 'inspect-agenthost'
    std::optional<QString> inspect_brk_agenthost;     // 'inspect-brk-agenthost'
    std::optional<QString> inspect_sharedprocess;     // 'inspect-sharedprocess'
    std::optional<QString> inspect_brk_sharedprocess; // 'inspect-brk-sharedprocess'
    std::optional<bool> disable_extensions;           // 'disable-extensions'
    QStringList disable_extension;                    // 'disable-extension'
    std::optional<bool> list_extensions;              // 'list-extensions'
    std::optional<bool> show_versions;                // 'show-versions'
    std::optional<QString> category;
    QStringList install_extension;                        // 'install-extension'
    std::optional<bool> pre_release;                      // 'pre-release'
    QStringList install_builtin_extension;                // 'install-builtin-extension'
    QStringList uninstall_extension;                      // 'uninstall-extension'
    std::optional<bool> update_extensions;                // 'update-extensions'
    std::optional<bool> do_not_include_pack_dependencies; // 'do-not-include-pack-dependencies'
    QStringList locate_extension;                         // 'locate-extension'
    QStringList enable_proposed_api;                      // 'enable-proposed-api'
    std::optional<bool> open_url;                         // 'open-url'
    std::optional<bool> skip_release_notes;               // 'skip-release-notes'
    std::optional<bool> skip_welcome;                     // 'skip-welcome'
    std::optional<bool> disable_telemetry;                // 'disable-telemetry'
    std::optional<QString> telemetry_level;               // 'telemetry-level'
    std::optional<QString> export_default_configuration;  // 'export-default-configuration'
    std::optional<QString> export_policy_data;            // 'export-policy-data'
    std::optional<QString> export_default_keybindings;    // 'export-default-keybindings'
    std::optional<QString> install_source;                // 'install-source'
    QStringList add_mcp;                                  // 'add-mcp'
    std::optional<bool> disable_updates;                  // 'disable-updates'
    std::optional<bool> share_secrets_with_agents_app;    // 'share-secrets-with-agents-app'
    std::optional<bool> transient;
    std::optional<bool> use_inmemory_secretstorage;  // 'use-inmemory-secretstorage'
    std::optional<QString> password_store;           // 'password-store'
    std::optional<bool> disable_workspace_trust;     // 'disable-workspace-trust'
    std::optional<bool> disable_crash_reporter;      // 'disable-crash-reporter'
    std::optional<QString> crash_reporter_directory; // 'crash-reporter-directory'
    std::optional<QString> crash_reporter_id;        // 'crash-reporter-id'
    std::optional<bool> skip_add_to_recently_opened; // 'skip-add-to-recently-opened'
    std::optional<bool> file_write;                  // 'file-write'
    std::optional<bool> file_chmod;                  // 'file-chmod'
    std::optional<bool> enable_smoke_test_driver;    // 'enable-smoke-test-driver'
    std::optional<bool> skip_sessions_welcome;       // 'skip-sessions-welcome'
    std::optional<QString> remote;
    std::optional<bool> force;
    std::optional<bool> do_not_sync;            // 'do-not-sync'
    std::optional<bool> preserve_env;           // 'preserve-env'
    std::optional<bool> force_user_env;         // 'force-user-env'
    std::optional<bool> force_disable_user_env; // 'force-disable-user-env'
    std::optional<SyncMode> sync;
    std::optional<QString> logsPath;
    std::optional<bool> __enable_file_policy; // '__enable-file-policy'
    std::optional<QString> editSessionId;
    std::optional<QString> continueOn;
    std::optional<QString> locate_shell_integration_path; // 'locate-shell-integration-path'
    std::optional<bool> profile_temp;                     // 'profile-temp'
    std::optional<bool> disable_chromium_sandbox;         // 'disable-chromium-sandbox'
    std::optional<bool> sandbox;
    std::optional<bool> enable_coi;                      // 'enable-coi'
    std::optional<QString> unresponsive_sample_interval; // 'unresponsive-sample-interval'
    std::optional<QString> unresponsive_sample_period;   // 'unresponsive-sample-period'
    std::optional<bool> enable_rdp_display_tracking;     // 'enable-rdp-display-tracking'
    std::optional<bool> disable_layout_restore;          // 'disable-layout-restore'
    std::optional<bool> disable_experiments;             // 'disable-experiments'

    // chromium command line args (argv.ts:158-183) —— 逐字登记，执行层如实标注无载体
    std::optional<bool> no_proxy_server;      // 'no-proxy-server'
    std::optional<bool> no_sandbox;           // 'no-sandbox'
    std::optional<QString> proxy_server;      // 'proxy-server'
    std::optional<QString> proxy_bypass_list; // 'proxy-bypass-list'
    std::optional<QString> proxy_pac_url;     // 'proxy-pac-url'
    std::optional<QString> inspect;
    std::optional<QString> inspect_brk;      // 'inspect-brk'
    std::optional<QString> js_flags;         // 'js-flags'
    std::optional<bool> disable_lcd_text;    // 'disable-lcd-text'
    std::optional<bool> disable_gpu;         // 'disable-gpu'
    std::optional<bool> disable_gpu_sandbox; // 'disable-gpu-sandbox'
    std::optional<bool> nolazy;
    std::optional<QString> force_device_scale_factor; // 'force-device-scale-factor'
    std::optional<bool> force_renderer_accessibility; // 'force-renderer-accessibility'
    std::optional<bool> ignore_certificate_errors;    // 'ignore-certificate-errors'
    std::optional<bool> allow_insecure_localhost;     // 'allow-insecure-localhost'
    std::optional<QString> log_net_log;               // 'log-net-log'
    std::optional<QString> vmodule;
    std::optional<bool> disable_dev_shm_usage;          // 'disable-dev-shm-usage'
    std::optional<QString> ozone_platform;              // 'ozone-platform'
    std::optional<QString> enable_tracing;              // 'enable-tracing'
    std::optional<QString> trace_startup_format;        // 'trace-startup-format'
    std::optional<QString> trace_startup_file;          // 'trace-startup-file'
    std::optional<QString> trace_startup_duration;      // 'trace-startup-duration'
    std::optional<QString> xdg_portal_required_version; // 'xdg-portal-required-version'
};

} // namespace nextpilot::plotscope::environment

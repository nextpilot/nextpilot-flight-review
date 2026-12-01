#pragma once

// ps.native.v1 —— 原生扩展 loader C ABI（IKZ621 冻结契约）。
//
// 边界写死：
//   - v1 只做加载 / 自检 / 元数据（本质是 loader ABI）；真正带 buffer/span
//     数据槽的版本将来叫 ps.data.v1，避免 "v1 还没用就要升 v2"。
//   - 不传 QWidget* / QAction* / QString / std::vector / 任何 C++ 对象 / 异常；
//   - 版本化 vtable + struct_size，新槽只追加，不改前序字段；
//   - 工厂返回 vtable 指针（vtable 即宿主可见边界），instance 才是真正的不透明句柄；
//   - 多 provider 用 next 链（v1 追加字段），NULL 结束。
//
// 本头文件必须保持纯 C 兼容：扩展作者只需拷走这一个头，禁止引入 Qt。
// 宿主侧配套：NativeExtensionLoader（仅 QLibrary::resolve，禁 QPluginLoader）。

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ABI 契约名；宿主与扩展双方各自持有并逐字比对。
#define PS_NATIVE_ABI_NAME "ps.native.v1"

// 工厂符号导出宏：扩展作者在 ps_native_create 上使用，保证跨平台可见。
#if defined(_WIN32)
#define PS_NATIVE_EXPORT __declspec(dllexport)
#else
#define PS_NATIVE_EXPORT __attribute__((visibility("default")))
#endif

// v1 vtable。struct_size 用于前向兼容：宿主要求 >= sizeof(ps_native_vtable_v1)，
// 更大的 struct_size 表示扩展携带 v1 之后的追加槽，宿主按 v1 长度解读前缀。
typedef struct ps_native_vtable_v1
{
    uint32_t struct_size;     // = sizeof(ps_native_vtable_v1)（扩展侧填自己的 sizeof）
    const char *abi;          // 必须指向 "ps.native.v1"（逐字比对）
    const char *provider_id;  // 与 manifest capabilities.native.providers[].id 一致
    const char *const *roles; // 该 provider 的角色，NULL 结尾（dataSource/parser/transform）
    void *instance;           // provider 实例句柄（对宿主不透明，回传给各槽）
    // ---- v1 槽位（新版本只在下方追加）----
    // 自检：0 = 可用；非 0 = provider 侧故障码。宿主在加载后调用一次。
    int32_t (*probe)(void *instance);
    // v1 追加：多 provider 链。同一库多个 provider 时，工厂返回首结点，
    // 后续 provider 经 next 串接；单 provider 填 NULL。
    const struct ps_native_vtable_v1 *next;
} ps_native_vtable_v1;

// 数据面工厂符号。扩展库必须导出：
//   extern "C" const ps_native_vtable_v1 *ps_native_create(void);
// 返回的 vtable 必须是静态/常驻存储；库由宿主常驻加载、永不卸载（IKZ621 契约）。
typedef const ps_native_vtable_v1 *(*ps_native_create_fn)(void);

#ifdef __cplusplus
} // extern "C"
#endif

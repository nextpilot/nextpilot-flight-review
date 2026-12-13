// 对抗 fixture：next 自环 + 各字段填"对"——
// abi/struct_size/provider/roles 全合法，唯独 next 指回自身。
// 修复前的宿主遍历 100% CPU 死循环（实测 timeout 124）；修复后必须 fail-closed
// 返回"链成环"错误，且绝不能挂死。
#include "workbench/services/extensions/common/ps_native_abi.h"

#include <stdint.h>

static int32_t cycle_probe(void *) { return 0; }

static const char *const kRoles[] = {"parser", nullptr};

// 自环 vtable：next 指向自身（写时初始化为自环）。
static ps_native_vtable_v1 g_cycle = {
    sizeof(ps_native_vtable_v1),
    PS_NATIVE_ABI_NAME,
    "cycle.parser",
    kRoles,
    nullptr,
    &cycle_probe,
    &g_cycle, // 自环
};

extern "C" PS_NATIVE_EXPORT const ps_native_vtable_v1 *ps_native_create(void) { return &g_cycle; }

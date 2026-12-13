// 最小 native parser 示例（测试 fixture + 示范扩展作者的最小实现）。
// 只依赖 ps_native_abi.h（纯 C，无 Qt），展示 ps.native.v1 的全部契约：
// struct_size / abi / provider_id / roles / instance / probe / next。
#include "workbench/services/extensions/common/ps_native_abi.h"

#include <stdint.h>

// provider 侧自检计数：宿主每次 probe 会 +1，示范 instance 回传用法。
static volatile int32_t g_probeCalls = 0;

static int32_t sample_probe(void *instance)
{
    if (!instance)
        return -1; // 宿主必须回传 instance
    ++*(int32_t *)instance;
    return 0;
}

static const char *const kParserRoles[] = {"parser", nullptr};

static const ps_native_vtable_v1 kParserVtable = {
    sizeof(ps_native_vtable_v1),
    PS_NATIVE_ABI_NAME,
    "sample.parser",
    kParserRoles,
    (void *)&g_probeCalls,
    &sample_probe,
    nullptr, // 单 provider：链终止
};

extern "C" PS_NATIVE_EXPORT const ps_native_vtable_v1 *ps_native_create(void) { return &kParserVtable; }

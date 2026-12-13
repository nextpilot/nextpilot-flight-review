// 反例 fixture：导出无关符号、缺 ps_native_create 工厂——
// 宿主 resolve 必须给出"缺少工厂符号"诊断，且不得崩溃。
#include "workbench/services/extensions/common/ps_native_abi.h"

extern "C" PS_NATIVE_EXPORT int ps_fixture_unrelated(void) { return 1; }

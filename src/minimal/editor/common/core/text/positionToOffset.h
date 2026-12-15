// 对位基准 1.148.0 src/vs/editor/common/core/text/positionToOffset.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "editor/common/core/text/positionToOffsetImpl.h"

// 对位基准 positionToOffset.ts:9 的 re-export：
// export { PositionOffsetTransformerBase, PositionOffsetTransformer } from './positionToOffsetImpl.js';
// C++ 承载：直接 include positionToOffsetImpl.h 即同义（同名类型可见）。
//
// 载体差异：基准 :11-17 的 _setPositionOffsetTransformerDependencies({...}) 运行时依赖注入不承载
//（C++ 无循环 include 问题，see positionToOffsetImpl.h 顶部说明）。

// 对位 ensureDependenciesAreSet()（positionToOffset.ts:19）：Noop。
inline void ensureDependenciesAreSet()
{
    // Noop
}

// doctest 共享主干：DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN 只能在一个 TU 里展开，
// 所以把它单独抽成 ps_test_main 静态库；各测试文件只 include 头，不定义这个宏。
//
// 不这样拆的话，每个测试文件都必须自带 main，等于回到"一个文件一个 exe"，
// 也就没法按依赖闭包把多个测试 TU 编进同一个可执行文件。
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"

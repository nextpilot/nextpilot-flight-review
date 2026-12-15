#pragma once

// 对位 VSCode src/vs/editor/common/core/misc/rgba.ts 的 RGBA8。
// C++ 承载：四通道为 int（构造时 _clamp 收拢到 [0,255]）；Empty 为静态常量
// （基准 rgba.ts:13）。基准注释「VM friendly datastructure」，C++ 侧保持纯值语义
// （无继承、无虚函数）。
//   RGBA8.Empty（rgba.ts:13）/ constructor（rgba.ts:32）/ equals（rgba.ts:39）/
//   _clamp（rgba.ts:48）

namespace nextpilot::plotscope::editor::core {

// 对位 RGBA8。
class RGBA8
{
public:
    // 对位 constructor（rgba.ts:32）：构造即收拢。
    RGBA8(int r, int g, int b, int a) : r(_clamp(r)), g(_clamp(g)), b(_clamp(b)), a(_clamp(a)) {}

    // 对位 static Empty（rgba.ts:13）。
    static const RGBA8 &empty()
    {
        static const RGBA8 e(0, 0, 0, 0);
        return e;
    }

    // 对位 equals(other)（rgba.ts:39）。
    bool equals(const RGBA8 &other) const { return r == other.r && g == other.g && b == other.b && a == other.a; }

    // 对位 static _clamp(c)（rgba.ts:48）。
    static int _clamp(int c)
    {
        if (c < 0)
        {
            return 0;
        }
        if (c > 255)
        {
            return 255;
        }
        return c;
    }

    int r = 0;
    int g = 0;
    int b = 0;
    int a = 0;
};

} // namespace nextpilot::plotscope::editor::core

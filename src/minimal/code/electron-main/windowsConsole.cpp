#include "windowsConsole.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <io.h>
#include <ios>
#endif

namespace nextpilot::plotscope::code::workbench {

// 实现逐条对位 Chromium `base::RouteStdioToConsole`（base/process/launch_win.cc），
// 函数语义与注释按 Chromium 原样搬运，不改写、不简化。
void routeStdioToConsole(bool createConsoleIfNotFound)
{
#ifdef _WIN32
    // 启动时先查 stdout/stderr 的 CRT 层有效性：_fileno 在句柄无效时返回
    // -2 (_NO_CONSOLE_FILENO)。CRT 层 fd 有效且底层句柄有效，说明 stdio 已经
    // 被 shell 重定向（管道 / 文件），保持原重定向直接返回——ctest 抓输出与
    // `> f.txt` 依赖这一点，重定向被吞掉比看不到终端输出严重得多。
    if (_fileno(stdout) >= 0 || _fileno(stderr) >= 0)
    {
        const intptr_t stdoutHandle = _get_osfhandle(_fileno(stdout));
        const intptr_t stderrHandle = _get_osfhandle(_fileno(stderr));
        if (stdoutHandle >= 0 || stderrHandle >= 0)
        {
            return;
        }
    }
    if (!AttachConsole(ATTACH_PARENT_PROCESS))
    {
        const unsigned int result = GetLastError();
        // 多半是已经附加过（本进程已带控制台）。
        if (result == ERROR_ACCESS_DENIED)
        {
            return;
        }
        // 父进程无效（例如已崩溃）时，不为每个子进程新建控制台。
        if (result == ERROR_GEN_FAILURE)
        {
            return;
        }
        if (createConsoleIfNotFound)
        {
            // 走到这里一般是 ERROR_INVALID_HANDLE：非终端启动（双击）时新建一个
            // 控制台；createConsoleIfNotFound=false 则直接放弃。
            AllocConsole();
        }
        else
        {
            return;
        }
    }
    // 行缓冲取 64KB（对位 Chromium kOutputBufferSize）：缓冲越大越可能积压行尾
    // 输出，越小越容易与其他输出源交错。
    enum
    {
        kOutputBufferSize = 64 * 1024
    };
    if (freopen("CONOUT$", "w+", stdout))
    {
        setvbuf(stdout, nullptr, _IOLBF, kOutputBufferSize);
        // 复写 fd 1，照顾直接用 fd 的代码：CRT 启动时 0/1/2 一定已分配（即使底层
        // Windows 句柄无效），这里覆写不会碰到启动后 _open 出来的 fd。
        _dup2(_fileno(stdout), 1);
    }
    if (freopen("CONOUT$", "w+", stderr))
    {
        setvbuf(stderr, nullptr, _IOLBF, kOutputBufferSize);
        _dup2(_fileno(stderr), 2);
    }
    // 同步修复 cout / wcout / cin / cerr / clog 等所有 iostream 流。
    std::ios::sync_with_stdio();
#else
    (void)createConsoleIfNotFound;
#endif
}

} // namespace nextpilot::plotscope::code::workbench

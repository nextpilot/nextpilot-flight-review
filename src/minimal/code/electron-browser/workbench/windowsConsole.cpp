#include "windowsConsole.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdio>

namespace {

// 已被 shell 重定向到文件或管道时保留原句柄：重定向失效比看不到终端输出严重得多，
// ctest 抓 stdout 也依赖这一点。
bool isRedirected(DWORD stdHandle)
{
    const HANDLE handle = GetStdHandle(stdHandle);
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    const DWORD type = GetFileType(handle);
    return type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE;
}

void reopenToConsole(FILE *stream, DWORD stdHandle, const char *mode)
{
    if (isRedirected(stdHandle))
    {
        return;
    }
    FILE *reopened = nullptr;
#ifdef _MSC_VER
    freopen_s(&reopened, "CONOUT$", mode, stream);
#else
    reopened = freopen("CONOUT$", mode, stream);
#endif
    (void)reopened;
}

} // namespace
#endif

namespace nextpilot::plotscope::code::workbench {

void attachParentConsole()
{
#ifdef _WIN32
    // 父进程（cmd / PowerShell）已有控制台时把本进程挂上去；explorer.exe 没有控制台，
    // 调用失败即按纯 GUI 运行，不弹任何窗口。
    if (!AttachConsole(ATTACH_PARENT_PROCESS))
    {
        return;
    }
    reopenToConsole(stdout, STD_OUTPUT_HANDLE, "w");
    reopenToConsole(stderr, STD_ERROR_HANDLE, "w");
#endif
}

} // namespace nextpilot::plotscope::code::workbench

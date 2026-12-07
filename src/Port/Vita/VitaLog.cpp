// the vita's log file, ux0:data/zamf/log.txt. the previous boot's is kept as log_prev.txt.
#include "PortVita.h"

#include <cstdarg>
#include <cstdio>
#include <malloc.h>
#include <mutex>
#include <string>

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>

#include <reent.h>

extern unsigned int _newlib_heap_size_user;

namespace {

const char* const kLogPath = "ux0:data/zamf/log.txt";
const char* const kPreviousPath = "ux0:data/zamf/log_prev.txt";

std::mutex s_mutex;
SceUID s_file = -1;
bool s_opened;
std::string s_partial; // text written without its newline yet

// under s_mutex. one whole line, without its newline.
void L_Line(const char* text, size_t length)
{
    if (!s_opened) {
        s_opened = true;
        sceIoMkdir("ux0:data/zamf", 0777);
        sceIoRemove(kPreviousPath);
        sceIoRename(kLogPath, kPreviousPath);
        s_file = sceIoOpen(kLogPath, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    }
    unsigned long long micro = sceKernelGetProcessTimeWide();
    char stamp[32];
    snprintf(stamp, sizeof(stamp), "[%5llu.%03llu] ", micro / 1000000, micro / 1000 % 1000);
    std::string line = stamp;
    line.append(text, length);
    line += '\n';
    sceClibPrintf("%s", line.c_str());
    if (s_file >= 0)
        sceIoWrite(s_file, line.data(), line.size());
}

void L_Text(const char* text, size_t length)
{
    std::lock_guard<std::mutex> lock(s_mutex);
    s_partial.append(text, length);
    size_t end;
    while ((end = s_partial.find('\n')) != std::string::npos) {
        std::string line = s_partial.substr(0, end);
        s_partial.erase(0, end + 1);
        L_Line(line.data(), line.size());
    }
}

}

// newlib's write, for every thread's stdout and stderr.
extern "C" _ssize_t __real__write_r(struct _reent* reent, int fd, const void* data, size_t size);
extern "C" _ssize_t __wrap__write_r(struct _reent* reent, int fd, const void* data, size_t size)
{
    if (fd != 1 && fd != 2)
        return __real__write_r(reent, fd, data, size);
    L_Text(static_cast<const char*>(data), size);
    return static_cast<_ssize_t>(size);
}

// vitaGL's own error lines.
extern "C" void vgl_port_log(const char* format, ...)
{
    char text[1024];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (length <= 0)
        return;
    std::string line = std::string("vitaGL: ") + text;
    if (line.back() != '\n')
        line += '\n';
    L_Text(line.data(), line.size());
}

namespace port::vita {

void Log(const char* format, ...)
{
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::string line = std::string(text) + '\n';
    L_Text(line.data(), line.size());
}

void LogMemory(const char* when)
{
    SceKernelFreeMemorySizeInfo info = {};
    info.size = sizeof(info);
    sceKernelGetFreeMemorySize(&info);
    struct mallinfo heap = mallinfo();
    Log("memory (%s): free main %d KB, cdram %d KB, phycont %d KB; heap %u KB used of %u KB", when,
        info.size_user / 1024, info.size_cdram / 1024, info.size_phycont / 1024,
        static_cast<unsigned>(heap.uordblks) / 1024, _newlib_heap_size_user / 1024);
}

}

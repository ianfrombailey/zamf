// the vita's log file, ux0:data/zamf/log.txt. the previous boot's is kept as log_prev.txt.
#include "PortVita.h"

#include <condition_variable>
#include <cstdarg>
#include <chrono>
#include <cstdio>
#include <malloc.h>
#include <mutex>
#include <string>
#include <thread>

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>

#include <vitaGL.h>

#include <reent.h>

extern unsigned int _newlib_heap_size_user;

namespace {

const char* const kLogPath = "ux0:data/zamf/log.txt";
const char* const kPreviousPath = "ux0:data/zamf/log_prev.txt";

const size_t kMostPending = 1024 * 1024;

std::mutex s_mutex;
std::condition_variable s_changed;
std::string s_partial; // text written without its newline yet
std::string s_pending; // whole lines for the writer
std::string s_last;    // the last line, to fold repeats
unsigned s_repeats;
bool s_writing;

// the card is slow, so a thread writes; each line is on it at once, and a crash loses at most the last few.
void L_WriterThread()
{
    sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2);
    sceIoMkdir("ux0:data/zamf", 0777);
    sceIoRemove(kPreviousPath);
    sceIoRename(kLogPath, kPreviousPath);
    SceUID file = sceIoOpen(kLogPath, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    std::string lines;
    for (;;) {
        {
            std::unique_lock<std::mutex> lock(s_mutex);
            s_writing = false;
            s_changed.notify_all();
            s_changed.wait(lock, [] { return !s_pending.empty(); });
            lines.swap(s_pending);
            s_writing = true;
        }
        for (size_t at = 0; at < lines.size();) {
            size_t end = lines.find('\n', at) + 1;
            sceClibPrintf("%s", lines.substr(at, end - at).c_str());
            at = end;
        }
        if (file < 0 || sceIoWrite(file, lines.data(), lines.size()) < 0) {
            // an open file does not outlive the vita's sleep
            if (file >= 0)
                sceIoClose(file);
            file = sceIoOpen(kLogPath, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
            if (file >= 0)
                sceIoWrite(file, lines.data(), lines.size());
        }
        lines.clear();
    }
}

// under s_mutex.
void L_Queue(const std::string& text)
{
    static bool s_started;
    if (!s_started) {
        s_started = true;
        std::thread(L_WriterThread).detach();
    }
    if (s_pending.size() > kMostPending)
        return;
    unsigned long long micro = sceKernelGetProcessTimeWide();
    char stamp[32];
    snprintf(stamp, sizeof(stamp), "[%5llu.%03llu] ", micro / 1000000, micro / 1000 % 1000);
    s_pending += stamp + text + '\n';
    s_changed.notify_all();
}

// under s_mutex. one whole line.
void L_Line(const std::string& text)
{
    if (text == s_last) {
        s_repeats++;
        return;
    }
    if (s_repeats != 0)
        L_Queue("(the last line " + std::to_string(s_repeats) + " more times)");
    s_repeats = 0;
    s_last = text;
    L_Queue(text);
}

void L_Text(const char* text, size_t length)
{
    std::lock_guard<std::mutex> lock(s_mutex);
    s_partial.append(text, length);
    size_t end;
    while ((end = s_partial.find('\n')) != std::string::npos) {
        std::string line = s_partial.substr(0, end);
        s_partial.erase(0, end + 1);
        L_Line(line);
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

void FlushLog()
{
    std::unique_lock<std::mutex> lock(s_mutex);
    s_changed.wait_for(lock, std::chrono::seconds(2), [] { return s_pending.empty() && !s_writing; });
}

void LogMemory(const char* when, bool graphics)
{
    SceKernelFreeMemorySizeInfo info = {};
    info.size = sizeof(info);
    sceKernelGetFreeMemorySize(&info);
    struct mallinfo heap = mallinfo();
    Log("memory (%s): heap %u KB used, %u KB taken of %u KB; system free: main %d KB, cdram %d KB, phycont %d KB", when,
        static_cast<unsigned>(heap.uordblks) / 1024, static_cast<unsigned>(heap.arena) / 1024,
        _newlib_heap_size_user / 1024, info.size_user / 1024, info.size_cdram / 1024, info.size_phycont / 1024);
    if (graphics)
        Log("memory (%s): vitaGL free: cdram %u KB, main %u KB, phycont %u KB", when,
            static_cast<unsigned>(vglMemFree(VGL_MEM_VRAM) / 1024), static_cast<unsigned>(vglMemFree(VGL_MEM_RAM) / 1024),
            static_cast<unsigned>(vglMemFree(VGL_MEM_PHYCONT) / 1024));
}

}

// the port's launcher: the platform layer runs the game the way the android activity did.
#include "PortMac.h"

// PROBE segv backtrace (temporary)
#include <csignal>
#include <cstdlib>
#include <cstdio>
#include <execinfo.h>
#include <mach-o/dyld.h>
#include <sys/ucontext.h>
#include <unistd.h>
extern void* g_probeObject;
extern void* g_probeInfo;
void ProbeDumpInfo();
static void ProbeSegv(int sig, siginfo_t* info, void* context)
{
    {
        char line[160];
        int len = snprintf(line, sizeof(line), "PROBE drawing obj %p info %p pid %d\n", g_probeObject, g_probeInfo, getpid());
        write(2, line, len);
        ProbeDumpInfo();
    }
    char text[128];
    int n = snprintf(text, sizeof(text), "PROBE signal %d addr %p slide %lx\n", sig, info->si_addr,
                     (unsigned long)_dyld_get_image_vmaddr_slide(0));
    write(2, text, n);
    ucontext_t* uc = (ucontext_t*)context;
    n = snprintf(text, sizeof(text), "PROBE pc %llx lr %llx fp %llx sp %llx\n", uc->uc_mcontext->__ss.__pc,
                 uc->uc_mcontext->__ss.__lr, uc->uc_mcontext->__ss.__fp, uc->uc_mcontext->__ss.__sp);
    write(2, text, n);
    for (int r = 0; r < 29; r++) {
        n = snprintf(text, sizeof(text), "PROBE x%d %llx\n", r, uc->uc_mcontext->__ss.__x[r]);
        write(2, text, n);
    }
    void* frames[64];
    int count = backtrace(frames, 64);
    backtrace_symbols_fd(frames, count, 2);
    if (getenv("ZAMF_PROBE_WAIT") != nullptr)
        sleep(90);
    signal(sig, SIG_DFL);
    raise(sig);
}

int main(int argc, char** argv)
{
    struct sigaction sa = {};
    sa.sa_sigaction = ProbeSegv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);
    return port::mac::Run(argc, argv);
}

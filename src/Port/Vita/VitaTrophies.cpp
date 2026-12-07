// the game's achievements as vita trophies: trophy 0 is the platinum, achievement n is trophy n + 1
// (tools/make_trophies.py). an unsigned pack needs the NoTrpDrm plugin; without it there are no trophies.
#include "PortAchievements.h"
#include "PortVita.h"

#include <vitaGL.h>

#include <psp2/common_dialog.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/sysmodule.h>

#include <condition_variable>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>

// the sdk has the library's stubs but no header for it
struct SceNpTrophySetupDialogParam {
    int sdkVersion;
    SceCommonDialogParam commonParam;
    int context;
    int options;
    unsigned char reserved[128];
};
struct SceNpTrophyFlagArray {
    unsigned flags[4];
};
extern "C" {
int sceNpTrophyInit(void* option);
int sceNpTrophyCreateContext(int* context, const char* commId, const void* commSign, unsigned long long options);
int sceNpTrophyCreateHandle(int* handle);
int sceNpTrophyDestroyHandle(int handle);
int sceNpTrophyUnlockTrophy(int context, int handle, int id, int* platinum);
int sceNpTrophyGetTrophyUnlockState(int context, int handle, SceNpTrophyFlagArray* flags, unsigned* count);
int sceNpTrophySetupDialogInit(const SceNpTrophySetupDialogParam* param);
int sceNpTrophySetupDialogGetStatus();
int sceNpTrophySetupDialogTerm();
}

namespace port::vita {

namespace {

const char kCommId[12] = "ZAMF00001";
// not a real signature; the plugin skips the check
const unsigned char kCommSign[160] = {0xb9, 0xdd, 0xe1, 0x3b, 0x01, 0x00};
const int kMostTrophies = 128;

int s_context;
bool s_ready;
bool s_given[kMostTrophies]; // unlocked, or asked for

std::mutex s_mutex;
std::condition_variable s_asked;
std::deque<int> s_queue;

// unlocking takes a while, so it has a thread.
void L_UnlockThread()
{
    for (;;) {
        int id;
        {
            std::unique_lock<std::mutex> lock(s_mutex);
            s_asked.wait(lock, [] { return !s_queue.empty(); });
            id = s_queue.front();
            s_queue.pop_front();
        }
        int handle = 0;
        int platinum = -1;
        int result = sceNpTrophyCreateHandle(&handle);
        if (result >= 0) {
            result = sceNpTrophyUnlockTrophy(s_context, handle, id, &platinum);
            sceNpTrophyDestroyHandle(handle);
        }
        Log("trophies: unlock %d: 0x%08x", id, static_cast<unsigned>(result));
    }
}

}

void StartTrophies()
{
    sceSysmoduleLoadModule(SCE_SYSMODULE_NP_TROPHY);
    sceNpTrophyInit(nullptr);
    int result = sceNpTrophyCreateContext(&s_context, kCommId, kCommSign, 0);
    if (result < 0) {
        Log("trophies: none, no context (0x%08x)", static_cast<unsigned>(result));
        return;
    }
    // installs the pack the first time
    SceNpTrophySetupDialogParam param;
    memset(&param, 0, sizeof(param));
    _sceCommonDialogSetMagicNumber(&param.commonParam);
    param.sdkVersion = PSP2_SDK_VERSION;
    param.context = s_context;
    result = sceNpTrophySetupDialogInit(&param);
    if (result < 0) {
        Log("trophies: none, no setup (0x%08x)", static_cast<unsigned>(result));
        return;
    }
    while (sceNpTrophySetupDialogGetStatus() == SCE_COMMON_DIALOG_STATUS_RUNNING) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        vglSwapBuffers(GL_TRUE);
    }
    sceNpTrophySetupDialogTerm();

    int handle = 0;
    SceNpTrophyFlagArray flags = {};
    unsigned count = 0;
    result = sceNpTrophyCreateHandle(&handle);
    if (result >= 0) {
        result = sceNpTrophyGetTrophyUnlockState(s_context, handle, &flags, &count);
        sceNpTrophyDestroyHandle(handle);
    }
    Log("trophies: %u, state 0x%08x", count, static_cast<unsigned>(result));
    if (result < 0)
        return;
    for (int i = 0; i < kMostTrophies; i++)
        s_given[i] = (flags.flags[i / 32] >> (i % 32) & 1) != 0;
    s_ready = true;
    std::thread(L_UnlockThread).detach();
}

void UpdateTrophies()
{
    static unsigned s_frame;
    if (!s_ready || ++s_frame % 60 != 0)
        return;
    int count = achievements::Count();
    for (int i = 0; i < count && i + 1 < kMostTrophies; i++) {
        if (s_given[i + 1] || !achievements::Done(i))
            continue;
        s_given[i + 1] = true;
        std::lock_guard<std::mutex> lock(s_mutex);
        s_queue.push_back(i + 1);
        s_asked.notify_one();
    }
}

}

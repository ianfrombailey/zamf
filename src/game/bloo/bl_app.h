// the app layer: the game object behind IGame, app and device information, and the android glue in bl_app.cpp.
#pragma once

#include "bl.h"
#include "bl_eventhandler.h"
#include "bl_flurry.h"

class ZombieGame;
class blSceneObject;

enum EOSMEssageType {
};

// the game behind the app layer. the vtable order below is the arm build's.
const char* BlGetAppVersion();

class IGame : public blEventHandler<32> {
public:
    // 000d86f0
    static const char* GetAppVersion() { return BlGetAppVersion(); }
    // 0030bef0 (complete), 0030bf30 (deleting)
    virtual ~IGame() {}
    virtual void Create(u32 width, u32 height, blErrorCode (*callback)(void*)) = 0;
    virtual void GainFocus(int a) = 0;
    virtual void KeyDown(int key) = 0;
    virtual void Destroy() = 0;
    virtual void Render() = 0;
    virtual void LoseFocus() = 0;
    virtual void ReceivedNotification() = 0;
    virtual void Update(const blVec3& a) = 0;
    virtual void TouchDown(const blVec2& position, u32 a, u32 b) = 0;
    virtual void OSStringMessage(EOSMEssageType type, const char* message) = 0;
    virtual void TouchUp(const blVec2& position, u32 a, u32 b, u32 c) = 0;
    virtual void TouchMove(u32 count, const blVec2* positions, const u32* ids) = 0;
    virtual void FlagDirty() = 0;
    virtual void SaveGame(int a) = 0;
    // returns the address of a member; its type is not known yet.
    virtual void* GetToolTip() = 0;
    virtual void AddCurrency(u32 type, u32 amount) = 0;
    virtual bool RemoveCurrency(u32 type, u32 amount) = 0;
    virtual void LogLargeEvent(const char* event, const char* key, BlFlurryValType type, const void* value) = 0;
    virtual void LogReducedEvent(const char* event, const char* key1, BlFlurryValType type1, const void* value1,
        const char* key2, BlFlurryValType type2, const void* value2, const char* key3, BlFlurryValType type3,
        const void* value3, const char* key4, BlFlurryValType type4, const void* value4, const char* key5,
        BlFlurryValType type5, const void* value5) = 0;
    virtual void CoreStart() = 0;
    virtual void CoreStop() = 0;

    using blEventHandler<32>::Update;

    static void SetGame(IGame* game);
    static IGame* GetGame();

private:
    static IGame* s_pGame;

public:
    static blSceneObject* GetGrandParent();
    static blSceneObject* GetWorldObject();

    static blSceneObject* s_pWorldObject;
    // 001aac18
    static void SetWorldObject(blSceneObject* object) { s_pWorldObject = object; }

    // the root of the scene tree.
    static blSceneObject* s_pGrandParent;
};

ZombieGame* GetApp();

u32 BlGetAppMajorVersionFromString(const char* version);
u32 BlGetAppMinorVersionFromString(const char* version);
u32 BlGetAppPatchVersionFromString(const char* version);
u32 BlConvertVersionStringToEncodedUInt(const char* version);
u32 BlGetAppVersionAsEncodedUInt();
s32 BlCompareVersionEncodedUInt(u32 a, u32 b);
s32 BlCompareVersionStrings(const char* a, const char* b);

void BlSetAppVersion(char* version);
const char* BlGetAppVersion();
void BlSetAppName(char* name);
const char* BlGetAppName();
const char* BlGetDeviceID();
void BlSetDeviceName(char* name);
const char* BlGetDeviceName();
void BlSetDeviceID(const char* id);
const char* BlGetDeviceLanguage();

bool BlApp_ShowOSPopup(const char* message, const char* title, const char* button);
bool BlApp_ShowOSPopup(const char* message, const char* title);
void Android_SwapBuffer();
bool BlApp_HasReceivedMemoryWarning();
const char* BlApp_GetLaunchOption(u32 index);
f32 BlApp_GetLastFPS();
blErrorCode BlLoadScreen_BeginLoad(const char* a, const char* b, blErrorCode (*load)(void*), void* context);
bool BlLoadScreen_IsVisible();
void* BlGetTapjoyInstance();
void* BlGetPlayHavenInstance();
u32 BlApp_GetNumLaunchOptions();
void BlApp_ResetLaunchOptions();
void BlApp_SetBadgeCount(u32 count);

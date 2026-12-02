#pragma once

#include "bloo/bl_app.h"
#include "bl_guardedarray.h"

class blSceneObject;

class ZombieGame : public IGame {
public:
    ZombieGame();
    ~ZombieGame() override;

    static IGame* CreateGame();

    void Create(u32 width, u32 height, blErrorCode (*callback)(void*)) override;
    void GainFocus(int a) override;
    void KeyDown(int key) override;
    void Destroy() override;
    void Render() override;
    void LoseFocus() override;
    void ReceivedNotification() override;
    void Update(const blVec3& a) override;
    void TouchDown(const blVec2& position, u32 a, u32 b) override;
    void OSStringMessage(EOSMEssageType type, const char* message) override;
    void TouchUp(const blVec2& position, u32 a, u32 b, u32 c) override;
    void TouchMove(u32 count, const blVec2* positions, const u32* ids) override;
    void FlagDirty() override;
    void SaveGame(int a) override;
    void* GetToolTip() override;
    void AddCurrency(u32 type, u32 amount) override;
    bool RemoveCurrency(u32 type, u32 amount) override;
    void LogLargeEvent(const char* event, const char* key, BlFlurryValType type, const void* value) override;
    void LogReducedEvent(const char* event, const char* key1, BlFlurryValType type1, const void* value1,
        const char* key2, BlFlurryValType type2, const void* value2, const char* key3, BlFlurryValType type3,
        const void* value3, const char* key4, BlFlurryValType type4, const void* value4, const char* key5,
        BlFlurryValType type5, const void* value5) override;
    void CoreStart() override;
    void CoreStop() override;

    void AddStrings();
    void LoadPackFiles();
    void DownloadCheck();
    void DestroyDownloadCheck();
    bool ShouldRestart();
    void Init();
    void DoLoadingCheck();
    void OnDailyLaunch(blEvent* event);
    void RegisterPackFileAdded();
    void* GetGlobalCooldownManager();
    void OnConflictingCooldownSaveData(blEvent* event);
    void EnteredGameplay(int entered);
    int HasEnteredGameplay();
    static void TouchScene(blEvent* event);
    static bool InGameplayState();
    static bool InIAPState();
    void OnAppUpdateReady(blEvent* event);
    void LoadToolTip();
    static void AddSounds();
    void LoadGlobalCooldowns();
    void SaveGlobalCooldownData();
    void CleanGlobalCooldownBuffers();
    void ReleaseBuffers();
    void GainFocus_Internal();
    void QueueLocationNotification(u32 id, const char* title, const char* text, u32 delay);
    void AbortLocalNotification(u32 id);
    void ProcessLocationNotificationQueue();
    void OpenStore(u32 tab, int force);

    // a location notification waiting for the app to lose focus. ARM size 0xa8.
    struct SLocalNotificationData {
        u32 id;          // 0x00
        char title[0x20]; // 0x04
        char text[0x80]; // 0x24
        u32 delay;       // 0xa4: seconds from when focus is lost
    };
    void RegisterKeyboardText(blSceneObject* object, u32 sprite);
    void UnregisterKeyboardText();
    void RegisterKeyboardTextEvent(blEvent* event);
    void SetKeyboardTextColour(u32 colour);
    void ShowKeyboardText(blEvent* event);
    void HideKeyboardText(blEvent* event);

    // 002fa7ac
    u32 IsReady() { return m_31c; }

    // only the members used so far, with their arm offsets.
    u32 m_318;               // +318
    u32 m_31c;               // +31c
    u32 m_320;               // +320: set to 0 once the downloaded packs are added
    u32 m_324;               // +324: queued notifications
    blGuardedArray<SLocalNotificationData, 8> m_notifications; // +328
    f32 m_keyboardTextX;     // +868
    f32 m_keyboardTextY;     // +86c
    char m_870[0x100];       // +870
    u32 m_970;               // +970: the back key was pressed
    blSceneObject* m_pKeyboardText; // +974: the text shown while the keyboard is up
    u32 m_keyboardParentId;  // +978: the scene object whose sprite the text replaces
    u32 m_97c;               // +97c: a save is in progress
    u32 m_a80;               // +a80: the time of the last update (ms)
    u32 m_a84;               // +a84
    u32 m_a88;               // +a88
    u32 m_a8c;               // +a8c: focus was regained; handled on the next update
    void* m_pCooldownManager; // +a90
    void* m_pCooldownBuffer; // +a94: the serialized cooldowns
    void* m_pAppLogger;      // +a98
    u32 m_a9c;               // +a9c: the language hash
};

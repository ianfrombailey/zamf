// the chat controller (zf_chatcontroller.cpp): zooms onto an npc (or the radio), runs the chat bubbles through the
// chat hud and hands option choices to the quests.
#pragma once

#include "bl.h"
#include "bloo/bl_singleton.h"

class blEvent;
class blLevelObject;
class blSceneObject;
class ChatHud;
class DPlayer;
class ZFQuests;
struct SZFQuestsElement;

class zfChatController : public blSingleton<zfChatController> {
public:
    zfChatController();
    ~zfChatController();
    void Init();
    void TearDown();
    void SetQuests(ZFQuests* quests);
    void SetPlayer(DPlayer* player);
    void SetNPC(blLevelObject* npc);
    int IsActive(int ignoreCalls);
    blLevelObject* GetActiveChatNPC();
    void ZoomIn(blSceneObject* target, int onPlayer);
    void ZoomOut();
    void OnZoomedIn(blEvent* event);
    void OnZoomedOut(blEvent* event);
    void OnNPCTouched(blEvent* event);
    void OnRadioChatTouched(SZFQuestsElement* element);
    void Refresh();
    void StartChat();
    void StartRadioChat();
    void OpenPlateHack(blEvent* event);
    void OnPlayerArrived(blEvent* event);
    void OnTextFadedOut(blEvent* event);
    void OnTextFadedIn(blEvent* event);
    void OnBubbleOpened(blEvent* event);
    void OnNextPage(blEvent* event);
    void OnChatSelected(blEvent* event);
    void InstantCloseChat();
    void CloseChat();
    void OnChatEnd(blEvent* event);
    int IsLevelUpQueued();
    // 0017e9c0
    void SetLevelUpQueued(int queued) { m_levelUpQueued = queued; }

    // 001ab084
    void StateSwitched() { m_stateSwitched = 1; }
    // 002cdf3c
    void SetHasMoreChat() { m_hasMoreChat = 1; }
    // 002cdf2c
    void SetToReprocess() { m_reprocess = 1; }
    // 002cdf4c
    void SetNeedsReloadScene() { m_needsReloadScene = 1; }
    // 0015b5d0
    void SetChatOption(u32 option)
    {
        m_selectedOption = option;
        m_unknown0C = 1;
    }
    // 0015b5e8: the tree's second text is the caller's name.
    const char* GetCallerId();
    // 0015b5fc
    void PrepNextPage() { m_nextPagePending = 1; }
    // 002cdf5c
    void SetEnteringStore() { m_enteringStore = 1; }

    int m_playerArrived;          // +00
    int m_zoomed;                 // +04
    int m_hasMoreChat;            // +08
    int m_unknown0C;              // +0c
    int m_nextPagePending;        // +10
    int m_closing;                // +14
    int m_showOptions;            // +18
    int m_refreshPending;         // +1c
    int m_reprocess;              // +20
    int m_needsReloadScene;       // +24
    int m_stateSwitched;          // +28
    int m_levelUpQueued;          // +2c
    int m_enteringStore;          // +30
    int m_selectedOption;         // +34: -1 for none
    f32 m_savedScenePos[2];       // +38
    int m_active;                 // +40
    ZFQuests* m_pQuests;          // +44
    DPlayer* m_pPlayer;           // +48
    blLevelObject* m_pNPC;        // +4c
    ChatHud* m_pHud;              // +50
    SZFQuestsElement* m_pElement; // +54
    int m_facing;                 // +58
    blSceneObject* m_pRadioTarget; // +5c: an invisible full screen target for radio chats
};

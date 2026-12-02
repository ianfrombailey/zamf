// the chat hud (chat_hud.cpp): the conversation plate with its text, next page icon and options.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bl_quests.h"
#include "bloo/bl_hud.h"

class blEvent;
class blSceneObject;

class ChatHud : public Hud {
public:
    ChatHud(blSceneObject* target);
    ~ChatHud() override;
    void Init() override;
    void UpdatePosition();
    void Clear();
    void SetTarget(blSceneObject* target, blSceneObject* bubble, int facing, int radio);
    void SetOptions(u32 count, blGuardedArray<const char*, 5>& texts, blGuardedArray<blQuestReqs, 5>& costs,
        blGuardedArray<blQuestOutcome, 5>& outcomes);
    void SetText(const char* text);
    void OnFlashNextPageIcon(blEvent* event);
    void OnNextPageTouch(blEvent* event);
    void OnButtonTouch(blEvent* event);
    void HideOptions();
    void HideBubbles();
    void OpenPlate(const char* text);
    void ClosePlate();
    void CustomRollOutCallback(blEvent* event);
    void CustomRollInCallback(blEvent* event);
    void RollOut();
    void RollIn();
    void FadeOut();
    void FadeIn();
    void OnFadeOut(blEvent* event);
    void OnFadeIn(blEvent* event);
    void OnOpenPlate(blEvent* event);
    void OnClosePlate(blEvent* event);
    void OnRollOut(blEvent* event);
    void OnRollIn(blEvent* event);
    void SetNub(int nub);
    void DisableNextPage();
    void EnableNextPage();

    int m_rolling;                            // 0x018
    blSceneObject* m_pTarget;                 // 0x01c
    blSceneObject* m_pTargetBubble;           // 0x020: the npc's own bubble
    blSceneObject* m_pRadioBubble;            // 0x024
    blSceneObject* m_pBubble;                 // 0x028: the plate in use (swapped with the other two)
    blSceneObject* m_pBubbleAlt;              // 0x02c
    blSceneObject* m_pNextPage;               // 0x030
    blSceneObject* m_pText;                   // 0x034
    blSceneObject* m_pNameBar;                // 0x038
    blSceneObject* m_pNameText;               // 0x03c
    u32 m_unknown40;                          // 0x040
    int m_fading;                             // 0x044
    u32 m_optionCount;                        // 0x048
    blGuardedArray<blSceneObject*, 5> m_plates;      // 0x04c
    blGuardedArray<blQuestOutcome, 5> m_outcomes;    // 0x060
    blSceneObject* m_ownedPlates[5];          // 0x100
    char* m_optionTexts[5];                   // 0x114
    char* m_optionCosts[5];                   // 0x128
    char* m_text;                             // 0x13c: 0x204 bytes
    char* m_name;                             // 0x140: 0x80 bytes
    f32 m_rollY;                              // 0x144
    u32 m_unknown148;                         // 0x148
    int m_direction;                          // 0x14c: 1 or -1
    int m_radio;                              // 0x150
};

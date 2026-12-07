// the main menu state (state_mainmenu.cpp). only what other objects use so far.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"
#include "bloo/bl_singleton.h"
#include "bloo/bl_statemanager.h"

class blCarousel;
class blEvent;
namespace zamf {
struct SEpisode;
}

// ARM layout: vptr at 0, the virtual blGameState base after the members.
class MainMenuState : public virtual blGameState, public blSingleton<MainMenuState> {
public:
    static const char* kResourceNames[1]; // 003fea58
    static u32 kEpisodeCarousel_Bounds;     // set by the static init 0025aa98
    static u32 kEpisodeCarousel_Marker;
    static u32 kBackground_RubbleColour;
    static u32 kEpisodeCardColour_Continue;
    static u32 kEpisodeCardColour_Start;
    static u32 kEpisodeCardColour_Hardcore;
    static u32 kCharacter_Marker; // 0040fcdc
    static u32 kCharacter_Marker2;

    MainMenuState();
    ~MainMenuState();
    void Init() override;
    void Cleanup() override;
    void Pause() override;
    void Resume() override;
    void Update(IGame* game) override;
    blSceneObject* GetMainScene() const override;
    void SetToStartOnEpisodes();
    void QueueStart();
    int HandleBackKey() override;
    void LoadResources();
    void CreatePlayer();
    void CleanupCarousel();
    void RegisterEvents();
    void Customize(blEvent* event);
    void CreateCarousel();
    void InitializeScene();
    void InitializeEpisodeCard(zamf::SEpisode* episode);
    blSceneObject* CreateEpisodeCard(zamf::SEpisode* episode, int& locked);
    blSceneObject* CreateEventCard(zamf::SEpisode* episode, int* locked, u32 eventId);
    void TweenToEpisodes(blEvent* event);
    void CarouselItemSelected(blEvent* event);
    void FocusEpisode(blEvent* event);
    void BeginEpisode(blEvent* event);
    void StartEpisode(blEvent* event);
    void OnAutoSelectNewEp(blEvent* event);
    u32 L_ActualEpisodeIndex(zamf::SEpisode* episode);
    zamf::SEpisode* L_ActualEpisodeByIndex(u32 index);
    void Run(blEvent* event);
    void Random(blEvent* event);
    void SexChange(blEvent* event);
    void TouchSprite_Down(blEvent* event);
    void TouchSprite_Up(blEvent* event);

    u32 m_numEpisodes;                             // 0x04: cards made
    blGuardedArray<zamf::SEpisode*, 24> m_episodes; // 0x08
    blCarousel* m_pCarousel;                       // 0x68
    blGuardedArray<blSceneObject*, 1> m_scenes;    // 0x6c
    u32 m_sexTouches;                              // 0x70: a gender button touched down
    int m_queueStart;                              // 0x74
    int m_startOnEpisodes;                         // 0x78
};

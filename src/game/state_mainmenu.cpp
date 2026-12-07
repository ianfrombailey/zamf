#include "state_mainmenu.h"

#include "Decomp.h"
#include "bl_permdata.h"
#include "bl_web.h"
#include "character_base.h"
#include "customization_manager.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "default_hud.h"
#include "global.h"
#include "zombie_game.h"
#include "pet.h"
#include "state_event.h"
#include "state_gameplay.h"
#include "zf_eventmanager.h"
#include "state_customization.h"
#include "zamf_utilities.h"
#include "bloo/bl_carousel.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_tweener.h"

// the statics of this object, set up by its static init (0025aa98, with the header statics before them).
u32 MainMenuState::kEpisodeCarousel_Bounds = BlHash("carousel_bounds");
u32 MainMenuState::kEpisodeCarousel_Marker = BlHash("carousel_marker");
u32 MainMenuState::kBackground_RubbleColour = BlColour_FromHexString("2F2F2F");
u32 MainMenuState::kEpisodeCardColour_Continue = BlColour_FromHexString("35C3B1");
u32 MainMenuState::kEpisodeCardColour_Start = MainMenuState::kEpisodeCardColour_Continue;
u32 MainMenuState::kEpisodeCardColour_Hardcore = BlColour_FromHexString("D32E46");
u32 MainMenuState::kCharacter_Marker = BlHash("character_marker");
u32 MainMenuState::kCharacter_Marker2 = BlHash("character_marker_2");
static const blVec2 s_zeroVec2 = {0.0f, 0.0f}; // 003b28f0

// 002566e4 (and 002566a0)
MainMenuState::MainMenuState()
{
    m_sexTouches = 0;
    m_queueStart = 0;
    m_startOnEpisodes = 0;
}

// 00256770 (and 0025673c)
MainMenuState::~MainMenuState()
{
}

// 002567c8 (thunk 002567ac)
void MainMenuState::Init()
{
    for (u32 i = 0; i < 24; i++)
        m_episodes[i] = nullptr;
    m_numEpisodes = 0;
    blSingleton<EpisodeManager>::Instance()->AfterEpisodeClear();
    GetApp()->EnteredGameplay(1);
    LoadResources();
    CreatePlayer();
    InitializeScene();
    CreateCarousel();
    RegisterEvents();
    DefaultHud* hud = static_cast<DefaultHud*>(blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud));
    if (hud == nullptr) {
        hud = new DefaultHud();
        blSingleton<blHudManager>::Instance()->InitializeHUD(hud);
    }
    hud->Show();
    hud->Refresh();
    hud->SlideHudOut(0);
    if (m_startOnEpisodes != 0) {
        // start already run off to the episodes.
        blGameObject* scene = m_scenes[0];
        blSceneObject* playerScene =
            blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr)->GetSceneObject();
        scene->SetPosition(scene->GetPosition().x - 1300.0f, (f32)BlGraphics_GetScreenHeight() * 0.5f);
        playerScene->SetPosition((f32)(kPlayer_LoopRunAnimationDist * 4), 0.0f);
        if (!playerScene->IsFlippedX())
            playerScene->FlipX();
        blEffectManager* effects = blSingleton<blEffectManager>::Instance();
        effects->DisableButton(m_scenes[0], BlHash("customize_btn"), 0);
        effects->DisableButton(m_scenes[0], BlHash("start_btn"), 0);
        effects->DisableButton(m_scenes[0], BlHash("random_btn"), 0);
        effects->DisableButton(m_scenes[0], BlHash("back_button_normal"), 0);
        effects->DisableButton(m_scenes[0], BlHash("friend_button_normal"), 0);
        // the unlocked cards before the first locked one, less one.
        int unlocked = -1;
        for (blSceneNode* node = m_pCarousel->GetContainer()->GetNode()->GetFirstChild(); node != nullptr;
             node = node->GetNextSibling()) {
            if (node->GetObject()->IsAnimState(blSceneObject::kBl2DAnimState2, BlHash("locked")))
                break;
            unlocked++;
        }
        if (unlocked > 0)
            blSingleton<blTimer>::Instance()->AddDelay<MainMenuState>(200, this, &MainMenuState::OnAutoSelectNewEp,
                reinterpret_cast<void*>(static_cast<intptr_t>(unlocked)), 0);
        blEvent event;
        event.m_pUserData = reinterpret_cast<void*>(1);
        TweenToEpisodes(&event);
    }
    blSoundManager* sound = blSingleton<blSoundManager>::Instance();
    sound->StopAllSounds();
    sound->Play(BlHash("ZAMF_MainTheme.mp3"), 1, 0);
    BlPermData_SetUInt(BlHash("fail_launch"), 0);
}

// 00256bf8 (thunk 00256bdc)
void MainMenuState::Cleanup()
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneObject* playerScene =
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr)->GetSceneObject();
    blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(m_scenes[0]->GetUniqueID(),
        playerScene->GetUniqueID());
    effects->RemoveButton(m_scenes[0], BlHash("customize_btn"));
    effects->RemoveButton(m_scenes[0], BlHash("start_btn"));
    effects->RemoveButton(m_scenes[0], BlHash("random_btn"));
    effects->RemoveButton(m_scenes[0], BlHash("back_button_normal"));
    effects->RemoveButton(m_scenes[0], BlHash("friend_button_normal"));
    CleanupCarousel();
    if (m_pCarousel != nullptr) {
        delete m_pCarousel;
        m_pCarousel = nullptr;
    }
    for (u32 i = 0; i < 1; i++) {
        if (m_scenes[i] != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_scenes[i]);
            m_scenes[i] = nullptr;
        }
    }
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_SceneAtlas, 1);
    blSingleton<blSoundManager>::Instance()->StopAllSounds();
}

// 00256e24 (thunk 00256e08)
void MainMenuState::Pause()
{
    m_pCarousel->DisableCarousel(1);
    m_scenes[0]->SetTouchable(0);
    m_scenes[0]->SetVisible(0);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->DisableButton(m_scenes[0], BlHash("customize_btn"), 1);
    effects->DisableButton(m_scenes[0], BlHash("start_btn"), 1);
    effects->DisableButton(m_scenes[0], BlHash("random_btn"), 1);
    effects->DisableButton(m_scenes[0], BlHash("back_button_normal"), 1);
    effects->DisableButton(m_scenes[0], BlHash("friend_button_normal"), 1);
}

// 00256f74 (thunk 00256f58)
void MainMenuState::Resume()
{
    m_pCarousel->EnableCarousel();
    m_scenes[0]->SetTouchable(1);
    m_scenes[0]->SetVisible(1);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->EnableButton(m_scenes[0], BlHash("customize_btn"));
    effects->EnableButton(m_scenes[0], BlHash("start_btn"));
    effects->EnableButton(m_scenes[0], BlHash("random_btn"));
    effects->EnableButton(m_scenes[0], BlHash("back_button_normal"));
    effects->EnableButton(m_scenes[0], BlHash("friend_button_normal"));
    if (m_queueStart != 0) {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_scenes[0], kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(0.0f)
            ->WithCallback<MainMenuState>(this, &MainMenuState::Run, nullptr);
    } else {
        blSingleton<blTweener>::Instance()
            ->AddTween(m_scenes[0], kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(0.0f);
    }
}

// 00257174
void MainMenuState::Update(IGame* game)
{
}

// 002571a0
blSceneObject* MainMenuState::GetMainScene() const
{
    return const_cast<MainMenuState*>(this)->m_scenes[0];
}

// 001ad938
void MainMenuState::SetToStartOnEpisodes()
{
    m_startOnEpisodes = 1;
}

// 0025a194
void MainMenuState::QueueStart()
{
    m_queueStart = 1;
}

// 003fea58
const char* MainMenuState::kResourceNames[1] = {"episode_char_select_bg.bl2d"};

// 002571bc
void MainMenuState::LoadResources()
{
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_SceneAtlas, 1);
    for (u32 i = 0; i < 1; i++)
        m_scenes[i] = blSceneObject::CreateAsBl2D(kResourceNames[i], kZAMF_DefaultMaterial, kZAMF_SceneAtlas, 0);
}

// 00257244
void MainMenuState::CreatePlayer()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (player == nullptr)
        player = static_cast<DPlayer*>(blSingleton<EpisodeManager>::Instance()->CreatePlayer()->GetHeadDecorator());
    if (player->GetActivePet() != nullptr)
        player->GetActivePet()->Place();
    player->GetSceneObject()->SetPosition(s_zeroVec2);
    player->SetFacing(1);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_scenes[0], kCharacter_Marker,
        player->GetSceneObject());
}

// 002575c8
void MainMenuState::CleanupCarousel()
{
    for (blSceneNode* node = m_pCarousel->GetContainer()->GetNode()->GetFirstChild(); node != nullptr;
         node = node->GetNextSibling()) {
        blSceneObject* item = node->GetObject();
        blSingleton<blEffectManager>::Instance()->RemoveButton(item, BlHash("continue_btn"));
        blSingleton<blEffectManager>::Instance()->RemoveButton(item, BlHash("hardcore_btn"));
        blSingleton<blEffectManager>::Instance()->RemoveButton(item, BlHash("start_btn"));
    }
    m_pCarousel->Clear(1);
}

// 00257690
void MainMenuState::RegisterEvents()
{
    m_pCarousel->AddEventCallback<MainMenuState>(904, this, &MainMenuState::FocusEpisode, nullptr);
    m_pCarousel->AddEventCallback<MainMenuState>(900, this, &MainMenuState::CarouselItemSelected, nullptr);
    m_scenes[0]->AddEventCallback<MainMenuState>(500, this, &MainMenuState::TouchSprite_Down, nullptr);
    m_scenes[0]->AddEventCallback<MainMenuState>(501, this, &MainMenuState::TouchSprite_Up, nullptr);
}

// 00259574
void MainMenuState::Customize(blEvent* event)
{
    LogPlayerGoalEvent("Title_Customize", nullptr, kBlFlurryValInt, nullptr);
    blSceneObject* scene = m_scenes[0];
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback(blStateManager::PushTransitionCallback, blSingleton<CustomizationState>::Instance());
}

// 00256b9c: the user data is the new episode's position.
void MainMenuState::OnAutoSelectNewEp(blEvent* event)
{
    m_pCarousel->SetSpeed((f32)((static_cast<int>(reinterpret_cast<uintptr_t>(event->m_pUserData)) - 1) * 9 + 40));
}

// 002574f8: the episode's index among the available ones, counting from 1 and skipping events.
u32 MainMenuState::L_ActualEpisodeIndex(zamf::SEpisode* episode)
{
    u32 index = 1;
    blMutableArray<zamf::SEpisode>* episodes = blSingleton<EpisodeManager>::Instance()->GetAvailableEpisodes();
    for (u32 i = 0; i < episodes->GetNumItems() && (*episodes)[i].id != episode->id; i++) {
        if (BlHash((*episodes)[i].strings[0]) != BlHash("New Event!"))
            index++;
    }
    return index;
}

// 002575a4
zamf::SEpisode* MainMenuState::L_ActualEpisodeByIndex(u32 index)
{
    return m_episodes[index];
}

// 00259200: the player runs off screen (or back home when away), then the carousel tweens in.
void MainMenuState::Run(blEvent* event)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneObject* scene = m_scenes[0];
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blSceneObject* playerScene = player->GetSceneObject();
    if (playerScene->IsAnimationQueued())
        return;
    blVec2 position = playerScene->GetPosition();
    f32 direction = BlVec2_Equ(s_zeroVec2, position, 0.1f) ? 1.0f : -1.0f;
    // faithful: flips whenever the direction is -1, and when not flipped for 1.
    if (direction == -1.0f || (!playerScene->IsFlippedX() && direction == 1.0f))
        playerScene->FlipX();
    playerScene->RemoveEventCallback<CharacterBase>(300, player, &CharacterBase::IdleAnimationCompleteCallback);
    playerScene->QueueAnimation(BlHash("move_start"), direction * 122.0f, 1, blSceneObject::kBl2DAnimState0,
        0xffffffff);
    playerScene->QueueAnimation(BlHash("move_cycle"), direction * 244.0f, 3, blSceneObject::kBl2DAnimState0,
        0xffffffff);
    playerScene->QueueAnimation(BlHash("move_end"), direction * 122.0f, 1, blSceneObject::kBl2DAnimState0,
        0xffffffff);
    effects->DisableButton(m_scenes[0], BlHash("customize_btn"), 0);
    effects->DisableButton(m_scenes[0], BlHash("start_btn"), 0);
    effects->DisableButton(m_scenes[0], BlHash("random_btn"), 0);
    effects->DisableButton(m_scenes[0], BlHash("back_button_normal"), 0);
    effects->DisableButton(m_scenes[0], BlHash("friend_button_normal"), 0);
    if (direction == -1.0f && m_pCarousel->IsEnabled())
        m_pCarousel->DisableCarousel(1);
    LogPlayerGoalEvent("Title_Start", nullptr, kBlFlurryValInt, nullptr);
    int userData = static_cast<int>(direction);
    m_pCarousel->DisableCarousel(0);
    blTweener::blTweenObject* tween = blSingleton<blTweener>::Instance()->AddTween(scene, 2000,
        static_cast<blTweener::ETweenProgress_Style>(0));
    tween->TweenX(scene->GetPosition().x - direction * 1300.0f)
        ->WithCallback<MainMenuState>(this, &MainMenuState::TweenToEpisodes,
            reinterpret_cast<void*>(static_cast<intptr_t>(userData)));
}

// 002595fc
void MainMenuState::Random(blEvent* event)
{
    blSingleton<CustomizationManager>::Instance()->RandomizeBase(
        blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr));
}

// 00259638
void MainMenuState::SexChange(blEvent* event)
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blSceneObject* scene = m_scenes[0];
    if (player->GetGender() == 1)
        player->SetGender(2);
    else
        player->SetGender(1);
    u32 gender = player->GetGender();
    scene->HideBl2DSprite(BlHash("male_btn"));
    scene->HideBl2DSprite(BlHash("male_btn_down"));
    scene->HideBl2DSprite(BlHash("female_btn"));
    scene->HideBl2DSprite(BlHash("female_btn_down"));
    if (gender == 1) {
        scene->ShowBl2DSprite(BlHash("male_btn_down"), 0);
        scene->ShowBl2DSprite(BlHash("female_btn"), 0);
    } else {
        scene->ShowBl2DSprite(BlHash("female_btn_down"), 0);
        scene->ShowBl2DSprite(BlHash("male_btn"), 0);
    }
    blSingleton<CustomizationManager>::Instance()->RandomizeBase(player);
}

// 0025a0dc
void MainMenuState::TouchSprite_Down(blEvent* event)
{
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if (sprite == BlHash("male_btn") || static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite == BlHash("female_btn"))
        m_sexTouches++;
}

// 0025a130
void MainMenuState::TouchSprite_Up(blEvent* event)
{
    u32 sprite = static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite;
    if ((sprite == BlHash("male_btn") || static_cast<bl2dSceneSpriteEvent*>(event)->m_sprite == BlHash("female_btn")) &&
        m_sexTouches != 0) {
        SexChange(event);
        m_sexTouches = 0;
    }
}

// 0025a1c4 (thunk 0025a1a4): back walks the player home first when it is off the origin.
int MainMenuState::HandleBackKey()
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blSceneObject* scene = player->GetSceneObject();
    if (scene->IsAnimationQueued())
        return 1;
    blVec2 position = scene->GetPosition();
    if (!BlVec2_Equ(s_zeroVec2, position, 0.1f)) {
        Run(nullptr);
        return 1;
    }
    return 0;
}

// 0025730c
void MainMenuState::CreateCarousel()
{
    blSceneObject* scene = m_scenes[0];
    blSceneObject* container = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash("episode_container"));
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    blRect bounds = scene->GetSpriteBounds(kEpisodeCarousel_Bounds, kZAMF_SceneAtlas);
    blVec2 size = BlRect_GetDimensions(bounds);
    size.x *= 1.25f;
    m_pCarousel = new blCarousel(container, size);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(0), 1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(4), 1);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(3), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(2), 0);
    m_pCarousel->SetEffect(static_cast<blCarousel::ESpecialEffect>(1), 1);
    m_pCarousel->SetSpaceBetweenItems(25.0f);
    m_pCarousel->SetScaleEffectFactor(0.85f);
    render->RegisterBl2DSpriteReplacement(scene, kEpisodeCarousel_Marker, container);
    blMutableArray<zamf::SEpisode>* episodes = blSingleton<EpisodeManager>::Instance()->GetAvailableEpisodes();
    // episode 0x10 goes first.
    for (u32 i = 0; i < episodes->GetNumItems(); i++) {
        if ((*episodes)[i].id == 0x10)
            InitializeEpisodeCard(&(*episodes)[i]);
    }
    for (u32 i = 0; i < episodes->GetNumItems(); i++) {
        if ((*episodes)[i].id != 0x10)
            InitializeEpisodeCard(&(*episodes)[i]);
    }
    blCarousel::UpdateCarousels();
    m_pCarousel->DisableCarousel(1);
}

// 00257784
void MainMenuState::InitializeScene()
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    blSceneObject* parent = IGame::GetGrandParent();
    blSceneObject* scene = m_scenes[0];
    blVec2 position;
    position.x = scene->GetWidth() * 0.5f;
    position.y = (f32)BlGraphics_GetScreenHeight() * 0.5f;
    // screens narrower than 1024 (but not the 1024 and 2048 wide ones) keep the right edge.
    if (BlGraphics_GetScreenWidth() != 1024 && BlGraphics_GetScreenWidth() != 2048) {
        f32 width = (f32)BlGraphics_GetScreenWidth();
        if (width < 1024.0f)
            position.x = position.x - (1024.0f - width);
    }
    scene->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("ambient"), 0);
    scene->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(1));
    scene->SetTouchable(1);
    scene->SetPosition(position);
    scene->FlipY();
    scene->SetFade(1.0f);
    scene->QueueAnimation(BlHash("intro"), 0.0f, 1, blSceneObject::kBl2DAnimState0, 0xffffffff);
    scene->HideBl2DSprite(kCharacter_Marker2);
    scene->HideBl2DSprite(kEpisodeCarousel_Bounds);
    parent->GetNode()->AddChild(scene);
    IGame::SetWorldObject(scene);
    scene->HideBl2DSprite(BlHash("friend_button_normal"));
    scene->HideBl2DSprite(BlHash("friend_button_down"));
    char name[0x80];
    for (u32 i = 1; i < 6; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s%d%s", "rubble_", i, "_silhouette");
        scene->ColourBl2DSprite(BlHash(name), kBackground_RubbleColour);
    }
    effects->MakeButton<MainMenuState>(m_scenes[0], BlHash("start_btn"), BlHash("start_btn_down"), this,
        &MainMenuState::Run, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<MainMenuState>(m_scenes[0], BlHash("back_button_normal"), BlHash("back_button_down"), this,
        &MainMenuState::Run, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<MainMenuState>(m_scenes[0], BlHash("customize_btn"), BlHash("customize_btn_down"), this,
        &MainMenuState::Customize, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    effects->MakeButton<MainMenuState>(m_scenes[0], BlHash("random_btn"), BlHash("random_btn_down"), this,
        &MainMenuState::Random, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    u32 gender = player->GetGender();
    scene->HideBl2DSprite(BlHash("male_btn"));
    scene->HideBl2DSprite(BlHash("male_btn_down"));
    scene->HideBl2DSprite(BlHash("female_btn"));
    scene->HideBl2DSprite(BlHash("female_btn_down"));
    if (gender == 1) {
        scene->ShowBl2DSprite(BlHash("male_btn_down"), 0);
        scene->ShowBl2DSprite(BlHash("female_btn"), 0);
    } else {
        scene->ShowBl2DSprite(BlHash("female_btn_down"), 0);
        scene->ShowBl2DSprite(BlHash("male_btn"), 0);
    }
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(0.0f);
}

// 00257d64
void MainMenuState::InitializeEpisodeCard(zamf::SEpisode* episode)
{
    if (episode == nullptr)
        return;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    int locked;
    if (episode->unknown4 == 0xffffffff) {
        locked = 0;
    } else {
        SHighScore score = player->GetSaveData()->highScores[episode->unknown4];
        locked = score.unlocked == 0;
    }
    blSceneObject* card = nullptr;
    u32 name = BlHash(episode->name);
    u32 eventId = events->GetEventByEpisodeName(name);
    int newEvent = BlHash(episode->strings[0]) == BlHash("New Event!");
    if (eventId == 0 && newEvent == 0)
        card = CreateEpisodeCard(episode, locked);
    else
        card = CreateEventCard(episode, &locked, eventId);
    if (card != nullptr) {
        m_episodes[m_numEpisodes++] = episode;
        m_pCarousel->AddItem(card);
        card->SetTouchable(locked == 0);
    }
}

// 00257ea4
blSceneObject* MainMenuState::CreateEpisodeCard(zamf::SEpisode* episode, int& locked)
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    if (episode->id == 0x10) {
        // mission mode: off by remote config (or for non english devices), and until episode 1 is played.
        if (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
                BlHash("mission_mode_disable"), 0) != 0 ||
            (BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
                 BlHash("mission_mode_non_english_disable"), 0) != 0 &&
             BlStrCmp(BlGetDeviceLanguage(), "en") != 0))
            return nullptr;
        if (blSingleton<EpisodeManager>::Instance()->HasValidMission() == 0 ||
            player->GetSaveData()->highScores[1].unlocked == 0)
            return nullptr;
    }
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    char name[0x80];
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, "episode_card_%u", episode->id);
    SHighScore score = player->GetSaveData()->highScores[episode->id];
    u32 completion = score.unlocked;
    blSceneObject* card = blSceneObject::CreateAsBl2D(episode->strings[2], kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    card->SetUniqueID(BlHash(name));
    card->SetAnimState(blSceneObject::kBl2DAnimState2, 0xffffffff, 0);
    if (locked != 0)
        card->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("locked"), 0);
    // faithful: the title font's id is the episode pointer.
    blSceneObject* title = blSceneObject::CreateAsFont(static_cast<u32>(reinterpret_cast<uintptr_t>(episode)),
        blSingleton<blStringManager>::Instance()->GetLocalizedString(episode->strings[0], 0x80),
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card, BlHash("episode_title_marker"), title);
    render->RegisterBl2DSpriteReplacement(card, BlHash("event_title_marker"), title);
    char text[0x20];
    BlStrPrintf(__FILE__, __LINE__, text, 0x20, "%u", L_ActualEpisodeIndex(episode));
    blSceneObject* number = blSceneObject::CreateAsFont(BlHash("episode_title_mainmenu"), text,
        GetTitleFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card, BlHash("episode_number"), number);
    // unknown65C[3] (0x668) is the card colour; black picks one by episode. faithful: a colour is set twice.
    card->ColourBl2DSprite(BlHash("glow"), episode->unknown65C[3]);
    title->SetColour(episode->unknown65C[3], 0xffffffff);
    if (episode->unknown65C[3] != 0xff000000) {
        card->ColourBl2DSprite(BlHash("glow"), episode->unknown65C[3]);
        title->SetColour(episode->unknown65C[3], 0xffffffff);
    } else {
        const char* colour;
        switch (episode->id) {
        case 0: colour = "6858cc"; break;
        case 1: colour = "00b0c5"; break;
        case 2: colour = "b8044c"; break;
        case 3: colour = "04b88c"; break;
        case 4: colour = "752cee"; break;
        case 5: colour = "ff4c98"; break;
        case 6: colour = "7896b4"; break;
        default: colour = "6858cc"; break;
        }
        card->ColourBl2DSprite(BlHash("glow"), BlColour_FromHexString(colour));
        title->SetColour(BlColour_FromHexString(colour), 0xffffffff);
    }
    if (episode->id == 0x10) {
        BlStrPrintf(__FILE__, __LINE__, text, 0x20, "M");
        number->SetText(text, 0x20, __FILE__, __LINE__);
        number->SetColour(0xff000000, 0xffffffff);
        card->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("mission_mode"), 0);
    }
    BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%u%%%%", completion);
    // faithful: these fonts' ids are uninitialised locals (0 here), the hours one the duration font pointer.
    blSceneObject* completionText = blSceneObject::CreateAsFont(0, name, GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card, BlHash("completion_text_marker"), completionText);
    blSceneObject* duration = blSceneObject::CreateAsFont(0, "24", GetTitleFontForDevice(), kZAMF_DefaultFontMaterial,
        0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card, BlHash("duration_text_marker"), duration);
    blSceneObject* hours = blSceneObject::CreateAsFont(static_cast<u32>(reinterpret_cast<uintptr_t>(duration)), "hrs",
        GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card, BlHash("hours_mins_marker"), hours);
    static const char* const kHidden[] = {"unlock_btn", "unlock_btn_down", "unlock_btn_text", "diamond_icon",
        "more_info_btn", "more_info_btn_down", "green_skull", "pink_gem", "orange_candy", "candy_cane",
        "countdown_marker", "coming_soon_marker", "date_marker", "a_ranking_icon", "b_ranking_icon", "c_ranking_icon",
        "d_ranking_icon", "a_plus_ranking_icon"};
    for (const char* sprite : kHidden)
        card->HideBl2DSprite(BlHash(sprite));
    // unknown8 is the episode's rank.
    switch (score.unknown8) {
    case 0: card->ShowBl2DSprite(BlHash("d_ranking_icon"), 0); break;
    case 1: card->ShowBl2DSprite(BlHash("c_ranking_icon"), 0); break;
    case 2: card->ShowBl2DSprite(BlHash("b_ranking_icon"), 0); break;
    case 3: card->ShowBl2DSprite(BlHash("a_ranking_icon"), 0); break;
    case 4: card->ShowBl2DSprite(BlHash("a_plus_ranking_icon"), 0); break;
    }
    return card;
}

// 00258964
blSceneObject* MainMenuState::CreateEventCard(zamf::SEpisode* episode, int* locked, u32 eventId)
{
    char text[0x80];
    BlStrPrintf(__FILE__, __LINE__, text, 0x80, "episode_card_%u", episode->id);
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    const ZFEventManager::SEvent* event = events->GetEventByID(eventId);
    const ZFEventManager::SPlayerEventState* state = events->GetPlayerEventState(eventId);
    if (event == nullptr)
        return nullptr;
    if (events->CheckMenuEventCardConditions(event, state) == 0)
        return nullptr;
    blSceneObject* card = blSceneObject::CreateAsBl2D(episode->strings[2], kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    card->SetUniqueID(BlHash(text));
    card->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("event"), 0);
    // faithful: the font ids are the episode pointer plus -1..4.
    uintptr_t base = reinterpret_cast<uintptr_t>(episode);
    blSceneObject* title = blSceneObject::CreateAsFont(static_cast<u32>(base - 1),
        blSingleton<blStringManager>::Instance()->GetLocalizedString(event->name, 0x80), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, static_cast<blTextAlign>(2), 0, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card, BlHash("event_title_marker"), title);
    card->ColourBl2DSprite(BlHash("glow"), event->colour);
    title->SetColour(event->colour, 0xffffffff);
    static const char* const kHidden[] = {"diamond_icon", "a_ranking_icon", "b_ranking_icon", "c_ranking_icon",
        "d_ranking_icon", "a_plus_ranking_icon", "episode_title_marker", "completion_text_marker", "episode_number",
        "d_ranking_icon", "a_plus_ranking_icon", "more_info_btn", "more_info_btn_down", "green_skull", "pink_gem",
        "orange_candy", "candy_cane", "countdown_marker", "coming_soon_marker", "date_marker"};
    for (const char* sprite : kHidden)
        card->HideBl2DSprite(BlHash(sprite));
    if (event->currency.id == BlHash("green_skulls_currency"))
        card->ShowBl2DSprite(BlHash("green_skull"), 0);
    else if (event->currency.id == BlHash("pink_gem_currency"))
        card->ShowBl2DSprite(BlHash("pink_gem"), 0);
    else if (event->currency.id == BlHash("halloween_candy_currency"))
        card->ShowBl2DSprite(BlHash("orange_candy"), 0);
    else if (event->currency.id == BlHash("candy_cane_currency"))
        card->ShowBl2DSprite(BlHash("candy_cane"), 0);
    BlMemZero(text, 0x80);
    if (events->HasEventStarted(*event)) {
        blSceneObject* go = blSceneObject::CreateAsFont(static_cast<u32>(base + 1),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Go Now!", 0x80), GetTitleFontForDevice(),
            kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
        render->RegisterBl2DSpriteReplacement(card, BlHash("coming_soon_marker"), go);
        card->ShowBl2DSprite(BlHash("coming_soon_marker"), 0);
        go->SetColour(event->colour, 0xffffffff);
        u32 remaining = events->EventTimeRemaining(*event);
        BlSecondsDurationInFriendlyReallyShort(text, 0x80, remaining);
        BlStrCat(text, " remaining!", 0x80);
        blSceneObject* date = blSceneObject::CreateAsFont(static_cast<u32>(base + 2), text,
            GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
            __LINE__);
        render->RegisterBl2DSpriteReplacement(card, BlHash("date_marker"), date);
        card->ShowBl2DSprite(BlHash("date_marker"), 0);
        if (remaining == 0)
            return nullptr;
        *locked = 0;
        return card;
    }
    blSceneObject* soon = blSceneObject::CreateAsFont(static_cast<u32>(base + 3),
        blSingleton<blStringManager>::Instance()->GetLocalizedString("coming soon", 0x80), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__, __LINE__);
    render->RegisterBl2DSpriteReplacement(card, BlHash("coming_soon_marker"), soon);
    card->ShowBl2DSprite(BlHash("coming_soon_marker"), 0);
    soon->SetColour(event->colour, 0xffffffff);
    u32 until = events->TimeUntilEvent(*event);
    // under a day: a countdown; over a day: the start date.
    if (until < 86400 && until != 0) {
        BlSecondsDurationInFriendlyReallyShort(text, 0x80, until);
        blSceneObject* countdown = blSceneObject::CreateAsFont(static_cast<u32>(base + 4), text,
            GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
            __LINE__);
        render->RegisterBl2DSpriteReplacement(card, BlHash("countdown_marker"), countdown);
        card->ShowBl2DSprite(BlHash("countdown_marker"), 0);
    } else if (until > 86400) {
        blDate start = event->start;
        BlStrPrintf(__FILE__, __LINE__, text, 0x80, "%u/%u/%u", start.month, start.day, start.year);
        blSceneObject* date = blSceneObject::CreateAsFont(static_cast<u32>(base + 5), text,
            GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x20, static_cast<blTextAlign>(2), 1, __FILE__,
            __LINE__);
        render->RegisterBl2DSpriteReplacement(card, BlHash("date_marker"), date);
        card->ShowBl2DSprite(BlHash("date_marker"), 0);
    }
    *locked = 1;
    return card;
}

// 00259798
void MainMenuState::TweenToEpisodes(blEvent* event)
{
    CharacterBase* player = blSingleton<EpisodeManager>::Instance()->GetPlayer()->As<CharacterBase>(nullptr);
    player->GetSceneObject()->AddEventCallback<CharacterBase>(300, player,
        &CharacterBase::IdleAnimationCompleteCallback, nullptr);
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    // the user data is the run direction: 1 ran off to the episodes, else back home.
    if (static_cast<int>(reinterpret_cast<intptr_t>(event->m_pUserData)) == 1) {
        m_pCarousel->EnableCarousel();
        effects->EnableButton(m_scenes[0], BlHash("back_button_normal"));
        effects->EnableButton(m_scenes[0], BlHash("friend_button_normal"));
        FocusEpisode(nullptr);
    } else {
        effects->EnableButton(m_scenes[0], BlHash("customize_btn"));
        effects->EnableButton(m_scenes[0], BlHash("start_btn"));
        effects->EnableButton(m_scenes[0], BlHash("random_btn"));
    }
}

// 00259908
void MainMenuState::CarouselItemSelected(blEvent* event)
{
    blSceneObject* item = m_pCarousel->GetSelectedItem();
    blRect bounds = item->GetBounds();
    blVec2 touch = blSingleton<blEventManager>::Instance()->GetTouchPos();
    if (BlRect_ContainsPoint(bounds, touch)) {
        if (item->IsAnimState(blSceneObject::kBl2DAnimState2, BlHash("locked")) != 1 && item->GetTouchable() != 0) {
            StartEpisode(event);
            return;
        }
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_NoCurrency.wav"), 0, 0);
        return;
    }
    // a touch beside the selected card scrolls toward it.
    if (blSingleton<blEventManager>::Instance()->GetTouchPos().x < item->GetBounds().min.x &&
        m_pCarousel->GetSelectionIndex() != 0) {
        m_pCarousel->SetSpeed(-30.0f);
        return;
    }
    if (blSingleton<blEventManager>::Instance()->GetTouchPos().x > item->GetBounds().max.x &&
        m_pCarousel->GetSelectionIndex() != m_pCarousel->GetNumItems() - 1)
        m_pCarousel->SetSpeed(30.0f);
}

// 00259ac8
void MainMenuState::FocusEpisode(blEvent* event)
{
    ZFEventManager* events = blSingleton<ZFEventManager>::Instance();
    blMutableArray<zamf::SEpisode>* episodes = blSingleton<EpisodeManager>::Instance()->GetAvailableEpisodes();
    u32 index = 0;
    blSceneNode* node = m_pCarousel->GetContainer()->GetNode()->GetFirstChild();
    // resets every card to its plain look; faithful: a skipped event episode keeps the node.
    while (node != nullptr && index < episodes->GetNumItems()) {
        zamf::SEpisode* episode = L_ActualEpisodeByIndex(index);
        if (episode == nullptr) {
            node = node->GetNextSibling();
            index++;
            continue;
        }
        u32 eventId = events->GetEventByEpisodeName(BlHash(episode->name));
        blSceneObject* card = node->GetObject();
        if (eventId != 0) {
            if (!events->IsEventRunning(*events->GetEventByID(eventId))) {
                index++;
                continue;
            }
        } else if (BlHash(episode->strings[0]) == BlHash("New Event!")) {
            index++;
            continue;
        }
        if (node->GetObject()->IsAnimState(blSceneObject::kBl2DAnimState2, BlHash("locked")) == 1) {
            card->ShowBl2DSprite(BlHash("glow"), 0);
        } else if (eventId == 0) {
            if (node->GetObject()->IsAnimState(blSceneObject::kBl2DAnimState2, BlHash("mission_mode")) != 1)
                card->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("normal"), 0);
        } else {
            card->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("event"), 0);
        }
        node = node->GetNextSibling();
        index++;
    }
    blSceneObject* selected = m_pCarousel->GetSelectedItem();
    if (selected->IsAnimState(blSceneObject::kBl2DAnimState2, BlHash("locked")) == 1) {
        selected->ShowBl2DSprite(BlHash("glow"), 0);
    } else if (selected->GetBl2DInfo()->animation ==
               Bl2DScene_GetAnimationIndexFromId(selected->GetBl2DInfo()->pScene, BlHash("normal"))) {
        selected->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("selected"), 0);
    } else if (selected->GetBl2DInfo()->animation ==
               Bl2DScene_GetAnimationIndexFromId(selected->GetBl2DInfo()->pScene, BlHash("event"))) {
        selected->SetAnimState(blSceneObject::kBl2DAnimState2, BlHash("event_selected"), 0);
    }
}

// 00259dd4
void MainMenuState::BeginEpisode(blEvent* event)
{
    blEffectManager* effects = blSingleton<blEffectManager>::Instance();
    effects->DisableButton(m_scenes[0], BlHash("customize_btn"), 1);
    effects->DisableButton(m_scenes[0], BlHash("start_btn"), 1);
    effects->DisableButton(m_scenes[0], BlHash("random_btn"), 1);
    effects->DisableButton(m_scenes[0], BlHash("back_button_normal"), 1);
    effects->DisableButton(m_scenes[0], BlHash("friend_button_normal"), 1);
    zamf::SEpisode* episode = static_cast<zamf::SEpisode*>(event->m_pUserData);
    blSceneObject* scene = m_scenes[0];
    blSingleton<EpisodeManager>::Instance()->SetCurrentEpisode(episode->id);
    blSingleton<blTweener>::Instance()
        ->AddTween(scene, kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
        ->TweenFade(1.0f)
        ->WithCallback(blStateManager::ClearTransitionCallback, blSingleton<GameplayState>::Instance());
    LogPlayerGoalEvent("Ep_Start", "Episode ID", kBlFlurryValInt, &episode->id);
}

// 00259f74
void MainMenuState::StartEpisode(blEvent* event)
{
    m_pCarousel->DisableCarousel(1);
    zamf::SEpisode* episode = m_episodes[m_pCarousel->GetSelectionIndex()];
    if (episode == nullptr)
        return;
    u32 eventId = blSingleton<ZFEventManager>::Instance()->GetEventByEpisodeName(BlHash(episode->name));
    if (BlHash(episode->strings[0]) == BlHash("New Event!") || eventId != 0) {
        blSingleton<EventState>::Instance()->SetEvent(eventId);
        blSingleton<blTweener>::Instance()
            ->AddTween(m_scenes[0], kZAMF_LocationFadeDurationMS, static_cast<blTweener::ETweenProgress_Style>(0))
            ->TweenFade(1.0f)
            ->WithCallback(blStateManager::PushTransitionCallback, blSingleton<EventState>::Instance());
    } else {
        event->m_pUserData = episode;
        if (blSingleton<ZFEventManager>::Instance()->GetEventByEpisodeName(BlHash(episode->name)) != 0)
            LogPlayerGoalEvent("Event_Joined_Ep", "EventName", kBlFlurryValString, episode->name);
        BeginEpisode(event);
    }
}

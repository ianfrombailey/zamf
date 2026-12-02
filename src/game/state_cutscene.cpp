#include "state_cutscene.h"
#include "Decomp.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bl_mutablebuffer.h"
#include "bl_playhaven.h"
#include "bl_resourcemgr.h"
#include "bl_web.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_networkmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_timer.h"
#include "bloo/bl_tweener.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "script_manager.h"

// 001ad9ac
CutSceneState::CutSceneState()
{
    m_pScene = nullptr;
    m_pSkip = nullptr;
    m_pText = nullptr;
    m_pPlayer = nullptr;
    m_command = 0;
    m_waiting = 0;
    m_line = 0;
    m_script = 0;
}

// 0030e810
CutSceneState::~CutSceneState() {}

// 00227484 (00227468 thunk): loads the episode's cut scene and the skip button.
void CutSceneState::Init()
{
    m_pText = nullptr;
    m_command = 0;
    m_line = 0;
    m_script = 0;
    m_music = 0;
    m_waiting = 0;
    BlMemZero(&m_strings, sizeof(m_strings));
    BlMemZero(m_sceneName, 0x80);
    char file[0x80];
    BlStrPrintf(__FILE__, __LINE__, file, 0x80, "episode%u.zfcs",
        blSingleton<EpisodeManager>::Instance()->GetCurrentEpisode() + 1);
    if (SerializeIn(file) != 0)
        return;
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_pSkip = blSceneObject::CreateAsBl2D("skip_cinematic.bl2d", kZAMF_DefaultMaterial, 0,
        GetHudSceneBatchLoaderForDevice());
    IGame::GetGrandParent()->GetNode()->AddChild(m_pSkip);
    m_pSkip->SetPosition((f32)BlGraphics_GetScreenWidth() - m_pSkip->GetWidth() / 2.0f, m_pSkip->GetHeight() / 2.0f);
    m_pSkip->SetRenderDepth((blSceneObject::ERenderDepth_Level)2);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pSkip, BlHash("ambient"), BlHash("down state"), this,
        &CutSceneState::SkipCutScene, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(0);
    blSingleton<blSoundManager>::Instance()->StopAllSounds();
    m_pPlayer = blSingleton<EpisodeManager>::Instance()->GetPlayer();
}

// 002276ec (002276d0 thunk): frees the scene and gives the player back; the tutorial episode asks playhaven, then
// the general MOTD (the delay is added and removed at once; faithful).
void CutSceneState::Cleanup()
{
    if (m_strings.owned != 0)
        BlStringTable_Free(&m_strings);
    m_commands.RemoveAllItems();
    m_lines.RemoveAllItems();
    if (m_script != 0) {
        blSingleton<ScriptManager>::Instance()->Destroy(m_script);
        m_script = 0;
    }
    if (m_pScene != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
        m_pScene = nullptr;
    }
    if (m_pSkip != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pSkip);
        m_pSkip = nullptr;
    }
    if (m_pPlayer != nullptr) {
        m_pPlayer->GetSceneObject()->ClearAnimationQueue();
        m_pPlayer->GetSceneObject()->SetPosition(0.0f, 0.0f);
    }
    blSingleton<blSoundManager>::Instance()->StopAllSounds();
    blSingleton<EpisodeManager>::Instance()->ChooseAmbientAudio(0, 0);
    if (blSingleton<EpisodeManager>::Instance()->IsTutorialEpisode() &&
        blSingleton<EpisodeManager>::Instance()->IsPlayHavenActive()) {
        void* playHaven = BlGetPlayHavenInstance();
        DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
        BlPlayHaven_RequestContentForPlacement(playHaven,
            player->HasMadeDecentPurchase() == 0 ? "tutorial_start" : "tutorial_start_paid");
    }
    if (blSingleton<blTimer>::Instance()->HasPersistentDelay(BlHash("general_motd")) == 0) {
        blSingleton<EpisodeManager>::Instance()->OnShowMOTD(nullptr);
    } else {
        u32 delay = BlWeb_RemoteConstUIntVal(blSingleton<blNetworkManager>::Instance()->GetWebInterface(),
            BlHash("general_motd_delay"), 86400);
        blSingleton<blTimer>::Instance()->AddPersistentDelay(BlHash("general_motd"), delay,
            blSingleton<EpisodeManager>::Instance(), &EpisodeManager::OnShowMOTD, 0);
        blSingleton<blTimer>::Instance()->RemoveDelay(blSingleton<EpisodeManager>::Instance(),
            &EpisodeManager::OnShowMOTD, (void*)(uintptr_t)BlHash("general_motd"));
    }
    if (blSingleton<EpisodeManager>::Instance()->HasUnlockedEp(3))
        blSingleton<EpisodeManager>::Instance()->CheckTutorialFlag(0x800);
    m_pPlayer = nullptr;
    m_waiting = 0;
}

// 002279b4 (00227998 thunk)
void CutSceneState::Pause() {}

// 002279d8 (002279bc thunk)
void CutSceneState::Resume() {}

// 00227a04 (002279e0 thunk): runs commands until one waits; a waiting script is updated until it is done. past the
// last command the state bails.
void CutSceneState::Update(IGame* game)
{
    for (;;) {
        if (m_waiting != 0) {
            if (m_waiting != 0 && m_script != 0) {
                int done;
                blSingleton<ScriptManager>::Instance()->Update(m_script, &done);
                if (done != 0) {
                    blSingleton<ScriptManager>::Instance()->Complete(m_script, 0);
                    ContinueCB(nullptr);
                }
            }
            return;
        }
        if (m_command >= m_commands.GetNumItems())
            break;
        CutSceneCommand& command = m_commands[m_command++];
        if (command.type == BlHash("load")) {
            strcpy(m_sceneName, command.name);
            m_waiting = 1;
            if (m_pScene == nullptr) {
                UnloadedCallback(nullptr);
            } else {
                m_pScene->AddEventCallback(2, this, &CutSceneState::UnloadedCallback, nullptr);
                if (m_pScene != nullptr) {
                    blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
                    m_pScene = nullptr;
                }
                m_pText = nullptr;
            }
        } else if (command.type == BlHash("play")) {
            if (m_pScene != nullptr) {
                m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)3, BlHash(command.name), 0);
                m_pScene->AddEventCallback(300, this, &CutSceneState::ContinueCB, nullptr);
                m_waiting = 1;
            }
        } else if (command.type == BlHash("stop")) {
            if (m_pScene != nullptr)
                m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)2, BlHash(command.name), command.param);
        } else if (command.type == BlHash("loop")) {
            if (m_pScene != nullptr)
                m_pScene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash(command.name), 0);
        } else if (command.type == BlHash("fadein")) {
            if (m_pScene != nullptr) {
                m_pScene->SetFade(1.0f);
                blSingleton<blTweener>::Instance()
                    ->AddTween(m_pScene, command.delay, (blTweener::ETweenProgress_Style)0)
                    ->TweenFade(0.0f);
            }
        } else if (command.type == BlHash("fadeout")) {
            if (m_pScene != nullptr) {
                m_pScene->SetFade(0.0f);
                blSingleton<blTweener>::Instance()
                    ->AddTween(m_pScene, command.delay, (blTweener::ETweenProgress_Style)0)
                    ->TweenFade(1.0f);
            }
        } else if (command.type == BlHash("replace")) {
            if (m_pScene != nullptr && m_pPlayer != nullptr) {
                m_pPlayer->GetSceneObject()->SetPersistent(1);
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene,
                    BlHash(command.name), m_pPlayer->GetSceneObject());
            }
        } else if (command.type == BlHash("run")) {
            if (m_script != 0) {
                blSingleton<ScriptManager>::Instance()->Destroy(m_script);
                m_script = 0;
            }
            blSingleton<ScriptManager>::Instance()->Create(BlHash(command.name), reinterpret_cast<uintptr_t>(m_pScene));
            m_script = BlHash(command.name);
            m_waiting = 1;
        } else if (command.type == BlHash("sfx")) {
            if (command.param == 0)
                blSingleton<blSoundManager>::Instance()->Play(BlHash(command.name), 0, 1);
            else
                blSingleton<blSoundManager>::Instance()->Loop(BlHash(command.name), command.param, 1);
        } else if (command.type == BlHash("music")) {
            blSingleton<blSoundManager>::Instance()->Stop(BlHash(command.name));
            blSingleton<blSoundManager>::Instance()->FadeOut(m_music, 500);
            blSingleton<blSoundManager>::Instance()->FadeIn(BlHash(command.name), 500, 0.5f, command.param != 0);
            m_music = BlHash(command.name);
        }
        if (command.delay != 0) {
            m_waiting = 1;
            blSingleton<blTimer>::Instance()->AddDelay(command.delay, this, &CutSceneState::ContinueCB, nullptr, 0);
            if (m_pScene != nullptr)
                m_pScene->RemoveEventCallback(300, this, &CutSceneState::ContinueCB);
        }
        if (command.text != nullptr) {
            L_BlStrCpy(m_text, blSingleton<blStringManager>::Instance()->GetLocalizedString(command.text, 0x81), 0x100,
                __FILE__, __LINE__);
            if (m_text[0] != '\0' && m_pScene != nullptr) {
                m_line = 0;
                u32 count = 1;
                char* c = m_text;
                m_lines[0] = m_text;
                while (*c != '\0') {
                    if (*c == '|') {
                        *c = '\0';
                        u32 index = count++;
                        c++;
                        m_lines[index] = c;
                    } else {
                        c++;
                    }
                }
                m_pText = blSceneObject::CreateAsFont(m_pScene->GetUniqueID() + BlHash("font"), m_lines[0],
                    GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x100, (blTextAlign)2, 0, __FILE__, __LINE__);
                m_pText->SetText(m_lines[m_line++], 0x100, __FILE__, __LINE__);
                blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, BlHash("text_box"),
                    m_pText);
                blSingleton<blTimer>::Instance()->AddDelay(3000, this, &CutSceneState::HandleTouch, nullptr, 0);
                m_pScene->AddEventCallback(101, this, &CutSceneState::HandleTouch, nullptr);
                m_pScene->RemoveEventCallback(300, this, &CutSceneState::ContinueCB);
                m_waiting = 1;
            }
        }
    }
    Bail(nullptr);
}

// 00228238 (00228218 thunk)
blSceneObject* CutSceneState::GetMainScene() const
{
    return m_pScene;
}

// 00228248: the next caption line every 3 s or on a touch; after the last the text clears and the scene goes on.
void CutSceneState::HandleTouch(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &CutSceneState::HandleTouch, nullptr);
    if (m_line == m_lines.GetNumItems()) {
        m_pScene->RemoveEventCallback(101, this, &CutSceneState::HandleTouch);
        m_pText->SetText("", 0x20, __FILE__, __LINE__);
        ContinueCB(nullptr);
    } else {
        m_pText->SetText(m_lines[m_line++], 0x100, __FILE__, __LINE__);
        blSingleton<blTimer>::Instance()->AddDelay(3000, this, &CutSceneState::HandleTouch, nullptr, 0);
    }
}

// 00228378: jumps past the last command.
void CutSceneState::SkipCutScene(blEvent* event)
{
    m_command = m_commands.GetNumItems() + 1;
    m_waiting = 0;
}

// 002283a0: idles the player and pops the state.
void CutSceneState::Bail(blEvent* event)
{
    m_command = 0;
    if (m_pPlayer != nullptr && m_pPlayer->GetSceneObject() != nullptr) {
        m_pPlayer->GetSceneObject()->ClearAnimationQueue();
        m_pPlayer->GetSceneObject()->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle00"), 1);
    }
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &CutSceneState::HandleTouch, nullptr);
    blSingleton<EpisodeManager>::Instance()->SetEnteringFullScreenUI(1);
    blSingleton<blStateManager>::Instance()->PopState();
}

// 00228460
void CutSceneState::ContinueCB(blEvent* event)
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this, &CutSceneState::HandleTouch, nullptr);
    m_lines.RemoveAllItems();
    m_waiting = 0;
}

// 002284b4: the old scene is gone: loads the next one in the screen centre.
void CutSceneState::UnloadedCallback(blEvent* event)
{
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_pScene = blSceneObject::CreateAsBl2D(m_sceneName, kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    m_pScene->FlipY();
    blVec2 centre = BlRect_GetCenter(BlGraphics_GetScreenRect());
    m_pScene->SetPosition(centre.x, centre.y);
    if (m_script != 0) {
        blSingleton<ScriptManager>::Instance()->Destroy(m_script);
        m_script = 0;
    }
    IGame::SetWorldObject(m_pScene);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pScene);
    m_waiting = 0;
}

// 0022858c: a ZFCS file of commands; the strings are offsets into the episode's string table.
blErrorCode CutSceneState::SerializeIn(const char* file)
{
    void* buffer = BlMutableBuffer_CreateInt(0, __FILE__, __LINE__, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile(file, 0x5343465a, 0x14, buffer, nullptr);
    if (error != 0)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    u32* entry = data + 1;
    for (u32 i = 0; i < data[0]; i++) {
        CutSceneCommand command;
        BlMemZero(&command, sizeof(command));
        if (entry[3] != 0)
            command.text = BlStringTable_RemapString(blSingleton<EpisodeManager>::Instance()->GetEpisodeStrings(),
                (const char*)(uintptr_t)entry[3]);
        command.type = entry[0];
        command.delay = entry[1];
        if (entry[4] != 0)
            command.name = BlStringTable_RemapString(blSingleton<EpisodeManager>::Instance()->GetEpisodeStrings(),
                (const char*)(uintptr_t)entry[4]);
        command.param = entry[2];
        m_commands[i] = command;
        entry += 5;
    }
    BlMutableBuffer_Destroy(buffer);
    return (blErrorCode)0;
}

// 002286e0 (002286c0 thunk)
int CutSceneState::HandleBackKey()
{
    Bail(nullptr);
    return 1;
}

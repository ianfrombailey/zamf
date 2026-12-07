#include "state_map.h"
#include "Decomp.h"
#include "bl_2dscene.h"
#include "bl_colour.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bl_graphics.h"
#include "bloo/bl_app.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_gameobject.h"
#include "bloo/bl_hudmanager.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_sceneobjectmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bloo/bl_tweener.h"
#include "default_hud.h"
#include "enemy_hud.h"
#include "episode_manager.h"
#include "event_hud.h"
#include "global.h"
#include "promo_hud.h"
#include "todo_hud.h"
#include "zamf_quests.h"

// 003fea60
static const char* s_titleResource = "map_title.bl2d";
// 003fea64
static const char* s_legendResource = "legend.bl2d";
// 003fea68
static const char* s_closeResource = "close_btn.bl2d";

// 0025d814: adds an icon sprite to a location's icon container once, each new one 30 further left.
static void L_AddIconToContainer(u32 icon, blSceneObject* container)
{
    blSceneNode* node = container->GetNode()->GetFirstChild();
    blSceneObject* found = nullptr;
    while (node != nullptr && found == nullptr) {
        blSceneObject* object = node->GetObject();
        if (object->GetUniqueID() == icon)
            found = object;
        node = node->GetNextSibling();
    }
    if (found != nullptr)
        return;
    blSceneObject* sprite = blSceneObject::CreateAsSprite(icon, kZAMF_UIMaterial, GetAtlasForDevice("ui.blta"));
    sprite->FlipY();
    sprite->SetPosition((f32)container->GetNode()->GetNumChildren() * -30.0f, 0.0f);
    sprite->SetTouchable(0);
    container->GetNode()->AddChild(sprite);
}

// 0025d6c0 (0025d660 base object)
MapState::MapState()
{
    m_pMap = nullptr;
    m_pClose = nullptr;
    m_pLegend = nullptr;
    m_pTitle = nullptr;
    m_maxX = 0.0f;
    m_minX = 0.0f;
    m_unknown34 = 0;
}

// 0025d790 (0025d734 base object, 0025d7f4 deleting)
MapState::~MapState()
{
    Cleanup();
}

// 0025d940 (0025d920 thunk): the map under the title, the close button, legend and title, and the drag limits
// (a map taller than the screen scrolls up and down too).
void MapState::Init()
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    const char* mapFile = episodes->GetEpisodeMapFile();
    const char* episodeName = episodes->GetEpisodeName();
    m_flinging = 0;
    blSingleton<blRenderManager>::Instance()->SetClearColour(BlColour_FromHexString("484a71"));
    blSingleton<blRenderManager>::Instance()->ClearTextureAtlas(kZAMF_TemporaryAtlas, 1);
    m_pMap = blSceneObject::CreateAsBl2D(mapFile, kZAMF_DefaultMaterial, kZAMF_TemporaryAtlas, 0);
    m_pMap->FlipY();
    m_pClose = blSceneObject::CreateAsBl2D(s_closeResource, kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
    m_pClose->FlipY();
    m_pLegend =
        blSceneObject::CreateAsBl2D(s_legendResource, kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
    m_pLegend->FlipY();
    m_pTitle = blSceneObject::CreateAsBl2D(s_titleResource, kZAMF_DefaultMaterial, 0, GetHudSceneBatchLoaderForDevice());
    m_pTitle->FlipY();
    blSceneObject* title = blSceneObject::CreateAsFont(BlHash(episodeName),
        blSingleton<blStringManager>::Instance()->GetLocalizedString(episodeName, 0x80), GetTitleFontForDevice(),
        kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 1, __FILE__, __LINE__);
    blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pTitle, BlHash("title_marker"), title);
    title->SetColour(BlColour_FromHexString("230b2e"), 0xffffffff);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pMap);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pClose);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pLegend);
    IGame::GetGrandParent()->GetNode()->AddChild(m_pTitle);
    m_pMap->SetPosition((f32)(BlGraphics_GetScreenWidth() >> 1),
        (f32)(BlGraphics_GetScreenHeight() >> 1) + m_pTitle->GetHeight() / 3.0f);
    m_pClose->SetPosition((f32)BlGraphics_GetScreenWidth() - m_pClose->GetRealWidth(),
        (f32)BlGraphics_GetScreenHeight() - m_pClose->GetRealHeight());
    m_pLegend->SetPosition(m_pLegend->GetRealWidth() / 2.0f, (f32)(BlGraphics_GetScreenHeight() >> 1));
    m_pTitle->SetPosition((f32)(BlGraphics_GetScreenWidth() >> 1),
        (f32)BlGraphics_GetScreenHeight() - m_pTitle->GetRealHeight() / 2.0f);
    m_minX = (f32)((f64)BlGraphics_GetScreenWidth() * 0.75 + (f64)(m_pMap->GetRealWidth() / -2.0f));
    m_maxX = (f32)BlGraphics_GetScreenWidth() / 4.0f + m_pMap->GetRealWidth() / 2.0f;
    m_minY = (f32)(BlGraphics_GetScreenHeight() >> 1) + m_pTitle->GetHeight() / 3.0f;
    m_maxY = m_minY;
    if (m_pMap->GetRealHeight() > (f32)BlGraphics_GetScreenHeight() - m_pTitle->GetHeight()) {
        m_minY = (f32)((BlGraphics_GetScreenHeight() >> 1) - 75) + m_pMap->GetRealHeight() / -8.0f;
        m_maxY = (f32)((BlGraphics_GetScreenHeight() >> 1) - 75) + m_pMap->GetRealHeight() / 8.0f;
    }
    m_pTitle->SetTouchable(0);
    m_pLegend->SetTouchable(0);
    blSingleton<blEffectManager>::Instance()->MakeButton(m_pClose, BlHash("close_btn_up"), BlHash("close_btn_down"),
        this, &MapState::Close, 0, nullptr, 0, 0, blEffectManager::kDefaultButtonSound);
    m_pMap->AddEventCallback(100, this, &MapState::TouchDown, nullptr);
    SetupMapData();
    m_unknown34 = 0;
    m_closing = 0;
    episodes->ChooseAmbientAudio(1, 0);
    episodes->CheckTutorialFlag(1);
}

// 0025dfb4 (0025df98 thunk)
void MapState::Cleanup()
{
    blSingleton<blRenderManager>::Instance()->SetClearColour(BlColour_FromRGBA(0, 0, 0, 0xff));
    if (m_pMap != nullptr)
        m_pMap->RemoveEventCallback(100, this, &MapState::TouchDown);
    if (m_pMap != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pMap);
        m_pMap = nullptr;
    }
    if (m_pClose != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pClose);
        m_pClose = nullptr;
    }
    if (m_pLegend != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pLegend);
        m_pLegend = nullptr;
    }
    if (m_pTitle != nullptr) {
        blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pTitle);
        m_pTitle = nullptr;
    }
}

// 0025e0a4: a press on the map starts a drag.
void MapState::TouchDown(blEvent* event)
{
    if (m_closing != 0 || event == nullptr || event->m_pSender == nullptr)
        return;
    if (static_cast<blSceneObject*>(event->m_pSender)->GetUniqueID() != m_pMap->GetUniqueID())
        return;
    IGame::GetGrandParent()->AddEventCallback(101, this, &MapState::TouchUp, nullptr);
    m_pMap->AddEventCallback(102, this, &MapState::TouchMove, nullptr);
    m_pMap->RemoveEventCallback(100, this, &MapState::TouchDown);
    m_lastTouch.x = -1.0f;
    m_touchStart = static_cast<blTouchEvent*>(event)->m_position;
    m_flinging = 0;
}

// 0025e1bc: moves the map by the drag inside its limits; the step is kept as the fling velocity.
void MapState::TouchMove(blEvent* event)
{
    if (m_closing != 0 || event == nullptr)
        return;
    blTouchEvent* touch = static_cast<blTouchEvent*>(event);
    if (!BlFloatEqu(m_lastTouch.x, -1.0f, 0.1f)) {
        m_velocity = touch->m_position - m_lastTouch;
        blVec2 position = m_pMap->GetPosition();
        position += m_velocity;
        position.x = BlClamp(position.x, m_minX, m_maxX);
        position.y = BlClamp(position.y, m_minY, m_maxY);
        m_pMap->SetPosition(position);
    }
    m_lastTouch = touch->m_position;
}

// 0025e2a8: a release with speed flings the map; the drag listeners go back to waiting for a press.
void MapState::TouchUp(blEvent* event)
{
    if (m_closing != 0)
        return;
    if (!BlFloatEqu(BlVec2_Length(m_velocity), 0.0f, 5.0f))
        m_flinging = 1;
    m_pMap->AddEventCallback(100, this, &MapState::TouchDown, nullptr);
    m_pMap->RemoveEventCallback(102, this, &MapState::TouchMove);
    IGame::GetGrandParent()->RemoveEventCallback(101, this, &MapState::TouchUp);
}

// 0025e390: fades everything out into the state pop and slides the huds back.
void MapState::Close(blEvent* event)
{
    if (m_closing != 0)
        return;
    blSingleton<blEffectManager>::Instance()->DisableButton(static_cast<blSceneObject*>(event->m_pSender),
        BlHash("close_btn_up"), 0);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pClose, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pLegend, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pTitle, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f);
    blSingleton<blTweener>::Instance()
        ->AddTween(m_pMap, kZAMF_LocationFadeDurationMS, (blTweener::ETweenProgress_Style)0)
        ->TweenFade(1.0f)
        ->WithCallback(blStateManager::PopTransitionCallback, nullptr);
    TouchUp(nullptr);
    m_closing = 1;
    DefaultHud* defaultHud = (DefaultHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_DefaultHud);
    if (defaultHud != nullptr)
        defaultHud->SlideHudIn();
    TodoHud* todoHud = (TodoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_TodoHud);
    if (todoHud != nullptr)
        todoHud->SlideHudIn();
    EventHud* eventHud = (EventHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EventHud);
    if (eventHud != nullptr)
        eventHud->SlideIn();
    EnemyHud* enemyHud = (EnemyHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_EnemyHud);
    if (enemyHud != nullptr)
        enemyHud->SlideHudIn();
    PromoHud* promoHud = (PromoHud*)blSingleton<blHudManager>::Instance()->GetHUD(kZAMF_PromoHud);
    if (promoHud != nullptr)
        promoHud->SlideIn();
}

// 0025e5b0 (0025e594 thunk)
void MapState::Pause() {}

// 0025e5d4 (0025e5b8 thunk)
void MapState::Resume() {}

// 0025e600 (0025e5dc thunk): the fling slows by a quarter a frame; the player's location ground pulses from blue
// to white over 1.2 s.
void MapState::Update(IGame* game)
{
    u32 now = BlGetTimeInMs(1);
    if (now - m_unknown38 > 250)
        m_unknown34 = 0;
    if (m_flinging != 0) {
        blVec2 position = m_pMap->GetPosition();
        position += m_velocity;
        position.x = BlClamp(position.x, m_minX, m_maxX);
        position.y = BlClamp(position.y, m_minY, m_maxY);
        m_pMap->SetPosition(position);
        m_velocity.x = m_velocity.x * 0.75f;
        m_velocity.y = m_velocity.y * 0.75f;
        if (BlFloatEqu(BlVec2_Length(m_velocity), 0.0f, 1.0f))
            m_flinging = 0;
    }
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    SEpisodeMapData* map = episodes->GetEpisodeMapData();
    u32 current = episodes->GetCurrentLocationHash();
    u32 phase = now % 1200;
    if (phase > 599)
        phase = 1200 - phase;
    f32 amount = (f32)phase / ((f32)1200 / 2.0f) / 2.0f;
    int red = (int)((f32)23 + (f32)232 * amount);
    int green = (int)((f32)163 + (f32)92 * amount);
    int blue = (int)((f32)221 + (f32)34 * amount);
    for (u32 i = 0; i < map->count; i++) {
        zamf::SLocationHeader& location = map->locations[i];
        if (location.location == current) {
            char name[0x80];
            BlStrPrintf(__FILE__, __LINE__, name, 0x80, "scene%u_ground", location.scene);
            m_pMap->ColourBl2DSprite(BlHash(name), BlColour_FromRGBA(red, green, blue, 0xff));
        }
    }
}

// 0025e90c (0025e8ec thunk)
blSceneObject* MapState::GetMainScene() const
{
    return m_pMap;
}

// 0025e91c: names the outside locations, fills each location's icon container (player, goal, timed goal,
// safehouse, merchant, quest giver, death loot) and colours the goal (yellow) and player (blue) locations, centring
// the map on the player.
void MapState::SetupMapData()
{
    EpisodeManager* episodes = blSingleton<EpisodeManager>::Instance();
    SEpisodeMapData* map = episodes->GetEpisodeMapData();
    ZFQuests* quests = episodes->GetQuestManager();
    u32 current = episodes->GetCurrentLocationHash();
    blRenderManager* render = blSingleton<blRenderManager>::Instance();
    for (u32 i = 0; i < map->count; i++) {
        u32 colour = (u32)-1;
        bool goal = false;
        blSceneObject* container = nullptr;
        zamf::SLocationHeader& location = map->locations[i];
        int here = location.location == current;
        char scene[0x80];
        char name[0x80];
        BlStrPrintf(__FILE__, __LINE__, scene, 0x80, "scene%u", location.scene);
        if (location.inside == 0) {
            BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_txt", scene);
            blSceneObject* text = blSceneObject::CreateAsFont(BlHash(name),
                blSingleton<blStringManager>::Instance()->GetLocalizedString(location.name, 0x80),
                GetDefaultFontForDevice(), kZAMF_DefaultFontMaterial, 0x80, (blTextAlign)2, 2, __FILE__, __LINE__);
            render->RegisterBl2DSpriteReplacement(m_pMap, BlHash(name), text);
            BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_icon5", scene);
            container = render->GetBl2DSpriteSceneObject(m_pMap->GetUniqueID(), BlHash(name));
            if (container != nullptr) {
                BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_icon4", scene);
                container = render->GetBl2DSpriteSceneObject(m_pMap->GetUniqueID(), BlHash(name));
            }
            if (container != nullptr) {
                BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_icon6", scene);
                container = render->GetBl2DSpriteSceneObject(m_pMap->GetUniqueID(), BlHash(name));
            }
            if (container == nullptr) {
                container = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash(name));
                render->RegisterBl2DSpriteReplacement(m_pMap, BlHash(name), container);
            } else {
                container = nullptr;
            }
        } else {
            name[0] = '\0';
            if (location.inside == 1)
                BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_icon1", scene);
            else if (location.inside == 2)
                BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_icon2", scene);
            else if (location.inside == 3)
                BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_icon3", scene);
            if (name[0] != '\0') {
                container = render->GetBl2DSpriteSceneObject(m_pMap->GetUniqueID(), BlHash(name));
                if (container == nullptr) {
                    container = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(BlHash(name));
                    render->RegisterBl2DSpriteReplacement(m_pMap, BlHash(name), container);
                }
            }
        }
        if (container != nullptr) {
            int timed = 0;
            if (here)
                L_AddIconToContainer(BlHash("icon_player"), container);
            if (quests->IsLocationAGoalTarget(location.location, &timed)) {
                goal = true;
                L_AddIconToContainer(BlHash("icon_goal"), container);
                if (timed != 0)
                    L_AddIconToContainer(BlHash("icon_time"), container);
            }
            for (u32 j = 0; j < location.poiCount; j++) {
                zamf::SPointOfInterest& poi = location.pois[j];
                if (poi.type == 3)
                    L_AddIconToContainer(BlHash("icon_safehouse"), container);
                if (episodes->IsLabelActive(poi.label) && !episodes->IsLabelActive(poi.hideLabel)) {
                    if (poi.type == 1)
                        L_AddIconToContainer(BlHash("icon_merchant"), container);
                    else if (poi.type == 5 && quests->IsNPCQuestGiver(location.location, poi.npc))
                        L_AddIconToContainer(BlHash("icon_quest"), container);
                }
            }
            if (blSingleton<EpisodeManager>::Instance()->HasDeathLootIn(location.location))
                L_AddIconToContainer(BlHash("icon_recover"), container);
        }
        if (!goal && !here)
            continue;
        colour = BlColour_FromHexString("ffd200");
        if (here)
            colour = BlColour_FromHexString("17a3dd");
        if (location.inside == 0 || here) {
            BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_ground", scene);
            m_pMap->ColourBl2DSprite(BlHash(name), colour);
        }
        if (location.inside == 1)
            BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_b1", scene);
        else if (location.inside == 2)
            BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_b2", scene);
        else if (location.inside == 3)
            BlStrPrintf(__FILE__, __LINE__, name, 0x80, "%s_b3", scene);
        bl2DSceneFrame* frame = m_pMap->GetBl2DSceneFrame(BlHash(name));
        if (here && frame != nullptr) {
            f32 frameX = frame->transform.tx;
            f32 halfScreen = (f32)(BlGraphics_GetScreenWidth() >> 1);
            f32 width = m_pMap->GetWidth();
            f32 x = BlClamp(width / 2.0f - frameX + halfScreen, m_minX, m_maxX);
            m_pMap->SetPosition(x, (f32)(BlGraphics_GetScreenHeight() >> 1) + m_pTitle->GetHeight() / 3.0f);
        }
        m_pMap->ColourBl2DSprite(BlHash(name), colour);
    }
}

// 0025f0e8 (0025f0c8 thunk)
int MapState::HandleBackKey()
{
    blEvent event(0, GetMainScene());
    Close(&event);
    return 1;
}

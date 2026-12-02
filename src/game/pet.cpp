#include "pet.h"
#include "Decomp.h"
#include "bl_2dscene.h"
#include "bl_mutablebuffer.h"
#include "bl_random.h"
#include "bl_resourcemgr.h"
#include "character_base.h"
#include "decorator_player.h"
#include "episode_manager.h"
#include "global.h"
#include "loot_manager.h"
#include "object_factory.h"
#include "state_gameplay.h"
#include "zamf_quests.h"
#include "zamf_utilities.h"
#include "zombie_game.h"
#include "bloo/bl_app.h"
#include "bloo/bl_eventmanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_objectmanager.h"
#include "bloo/bl_rendermanager.h"
#include "bloo/bl_scenenode.h"
#include "bloo/bl_sceneobject.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_statemanager.h"
#include "bloo/bl_timer.h"

#include <cstdlib>
#include <cstring>

// 0040f30c..0040f330: the pet's animation and timer names (static init 001fc508, after zamf_utilities.h's).
static u32 s_moveStart = BlHash("move_start");
static u32 s_moveCycle = BlHash("move_cycle");
static u32 s_moveEnd = BlHash("move_end");
static u32 s_tiredStart = BlHash("tired_start");
static u32 s_tiredCycle = BlHash("tired_cycle");
static u32 s_tiredEnd = BlHash("tired_end");
static u32 s_attack = BlHash("attack");
static u32 s_idleAnimations[1] = {BlHash("idle01")};
static u32 s_petCooldown = BlHash("pet_cooldown");
static u32 s_placementMarker = BlHash("placement_marker");

// bss: the pet_defs.zfpt records.
static u32 s_numDefinitions;
static Pet::SPetDefinition* s_pDefinitions;

// the character decorator of a scene object's level object.
static CharacterBase* L_GetCharacter(blSceneObject* object)
{
    blLevelObject* level = static_cast<blLevelObject*>(object->GetLevelObject());
    blObjComponent* component = level->GetComponent(kDecoratorComponent_Name);
    if (component == nullptr)
        return nullptr;
    return static_cast<CharacterBase*>(component);
}

static u32 L_GetMetatype(blSceneObject* object)
{
    return static_cast<blLevelObject*>(object->GetLevelObject())->GetMetatype();
}

// 001f92a0
Pet::Pet(u32 id, blSceneObject* owner, u32 atlas)
{
    m_pCollectIcon = nullptr;
    BlMemZero(&m_definition, sizeof(m_definition));
    m_pScene = nullptr;
    m_pOwner = nullptr;
    m_pCollectIcon = nullptr;
    m_chatHidden = 0;

    u32 i;
    for (i = 0; i < s_numDefinitions; i++) {
        if (s_pDefinitions[i].id == id) {
            memcpy(&m_definition, &s_pDefinitions[i], sizeof(m_definition));
            i = (u32)-1;
            break;
        }
    }
    if (i != (u32)-1)
        return;

    u32 useAtlas = atlas;
    if (atlas == 0)
        useAtlas = kZAMF_PetAtlas;
    blLevelObject* level =
        blSingleton<ObjectFactory>::Instance()->Create(BlHash("Basic"), id, kZAMF_DefaultMaterial, useAtlas, 0, 0, 0);
    m_pScene = level->GetSceneObject();
    static_cast<blLevelObject*>(m_pScene->GetLevelObject())->SetLocked();
    m_pScene->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 1);
    m_pScene->SetPosition(100.0f, 125.0f);
    m_pScene->AddEventCallback(0x12d, this, &Pet::OnAnimStart, nullptr);
    m_pOwner = owner;
    blSingleton<blTimer>::Instance()->AddDelay(5000, this, &Pet::Update, nullptr, 0);
    m_pOwner->GetNode()->AddChild(m_pScene);

    if (L_GetMetatype(m_pOwner) == kMetatype_Player) {
        m_pOwner->AddEventCallback(0x12d, this, &Pet::OnPlayerMoved, nullptr);
        m_pOwner->AddEventCallback(0x12c, this, &Pet::OnAnimComplete, nullptr);
        GetApp()->AddEventCallback(0x151b, this, &Pet::OnRefreshChat, nullptr);
        CharacterBase* character = L_GetCharacter(m_pOwner);
        character->GetHeadDecorator()->AddEventCallback(0x1451, this, &Pet::OnOwnerAttacked, nullptr);
        character->GetHeadDecorator()->AddEventCallback(0x1452, this, &Pet::OnPlayerDied, nullptr);

        m_pCollectIcon = blSceneObject::CreateAsBl2D("movement_pet.bl2d", kZAMF_DefaultMaterial, 0, kZAMF_HUDAtlas);
        m_pCollectIcon->AddEventCallback(1, this, &Pet::OnCollectionIconDestroyed, nullptr);
        m_pScene->HideBl2DSprite(s_placementMarker);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, s_placementMarker,
            m_pCollectIcon);
        m_pCollectIcon->AddEventCallback(kBlEventTouchDown, this, &Pet::OnCollectRewards, nullptr);

        blTimer* timer = blSingleton<blTimer>::Instance();
        if (timer->HasPersistentDelay(GetBasicData()->id + s_petCooldown)) {
            // the cooldown outlived the last run: put the callback back, with this pet's own save if the owner has it.
            SSaveData* save = GetActivePetData();
            SPlayerSaveData* playerSave = static_cast<DPlayer*>(L_GetCharacter(m_pOwner)->GetHeadDecorator())->GetSaveData();
            for (u32 k = 0; k < playerSave->petCount; k++) {
                if (playerSave->pets[k].id == GetBasicData()->id) {
                    save = &playerSave->pets[k];
                    break;
                }
            }
            if (save == nullptr) {
                u32 seconds = blSingleton<blTimer>::Instance()->GetPersistentDelay(GetBasicData()->id + s_petCooldown);
                blSingleton<blTimer>::Instance()->AddPersistentDelay(GetBasicData()->id + s_petCooldown, seconds, this,
                    &Pet::OnFetchReady, 0);
            } else {
                for (u32 k = 0; k < m_definition.fetchCount; k++) {
                    if (save->item == m_definition.fetchItems[k].item) {
                        blSingleton<blTimer>::Instance()->AddPersistentDelay(GetBasicData()->id + s_petCooldown,
                            m_definition.fetchItems[k].cooldown, this, &Pet::OnFetchReady, 0);
                        break;
                    }
                }
            }
        }
    }
    m_pOwner->AddEventCallback(1, this, &Pet::OnOwnerDestroyed, nullptr);
}

// 001f995c
void Pet::OnCollectionIconDestroyed(blEvent*)
{
    m_pCollectIcon = nullptr;
}

// 001f9970
Pet::~Pet()
{
    CleanUp();
}

// 001f9988
void Pet::ReAttachOwnerCBs()
{
    if (m_pOwner == nullptr)
        return;
    if (L_GetMetatype(m_pOwner) != kMetatype_Player)
        return;
    CharacterBase* character = L_GetCharacter(m_pOwner);
    character->GetHeadDecorator()->RemoveEventCallback(0x1452, this, &Pet::OnPlayerDied);
    character->GetHeadDecorator()->AddEventCallback(0x1452, this, &Pet::OnPlayerDied, nullptr);
}

// 001f9a70
void Pet::CleanUp()
{
    m_pCollectIcon = nullptr;
    GetApp()->RemoveEventCallback(0x151b, this, &Pet::OnRefreshChat);
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    blSingleton<blTimer>::Instance()->RemoveDelay(m_pScene);
    if (m_pOwner != nullptr) {
        CharacterBase* character = L_GetCharacter(m_pOwner);
        character->GetHeadDecorator()->RemoveEventCallback(0x1451, this, &Pet::OnOwnerAttacked);
        character->GetHeadDecorator()->RemoveEventCallback(0x1452, this, &Pet::OnPlayerDied);
        m_pOwner->RemoveEventCallback(1, this, &Pet::OnOwnerDestroyed);
        m_pOwner->RemoveEventCallback(0x12d, this, &Pet::OnPlayerMoved);
        m_pOwner->RemoveEventCallback(0x12c, this, &Pet::OnAnimComplete);
    }
    if (!static_cast<blLevelObject*>(m_pScene->GetLevelObject())->Locked()) {
        if (m_pScene != nullptr) {
            blSingleton<blObjectManager>::Instance()->PrepareToDelete(m_pScene);
            m_pScene = nullptr;
        }
    } else {
        m_pScene->RemoveAllRegisteredParents();
        if (m_pScene->GetNode()->GetParentNode() != nullptr)
            m_pScene->GetNode()->GetParentNode()->RemoveChild(m_pScene);
        static_cast<blLevelObject*>(m_pScene->GetLevelObject())->ClearLocked();
        static_cast<blLevelObject*>(m_pScene->GetLevelObject())->Recycle();
    }
}

// 001f9ce4
void Pet::OnOwnerDestroyed(blEvent*)
{
    m_pOwner = nullptr;
}

// 001f9cf8
void Pet::OnPlayerDied(blEvent*)
{
    if (L_GetMetatype(m_pOwner) == kMetatype_Player) {
        m_pOwner->AddEventCallback(0x12d, this, &Pet::OnPlayerMoved, nullptr);
        m_pOwner->AddEventCallback(0x12c, this, &Pet::OnAnimComplete, nullptr);
    }
}

// 001f9da4
int Pet::ReadInPetDefs()
{
    void* buffer = BlMutableBuffer_Create(0, nullptr);
    blErrorCode error = BlResourceMgr_LoadBlFile("pet_defs.zfpt", 0x5450465a, 2, buffer, nullptr);
    if (error != 0)
        return error;
    u32* data = (u32*)BlMutableBuffer_GetData(buffer);
    u32 count = data[0];
    SPetDefinition* definitions = (SPetDefinition*)malloc(count * sizeof(SPetDefinition));
    BlMemCpy(definitions, data + 1, count * sizeof(SPetDefinition));
    s_numDefinitions = count;
    s_pDefinitions = definitions;
    BlMutableBuffer_Destroy(buffer);
    return 0;
}

// 001f9e68: a pet back from fetching shows the collect marker.
void Pet::CheckForLoot()
{
    bool ready;
    if (L_GetMetatype(m_pOwner) == kMetatype_Player && GetActivePetData()->fetching != 0)
        ready = true;
    else
        ready = false;
    if (!ready)
        return;
    m_pScene->ShowBl2DSprite(s_placementMarker, 0);
    m_pScene->QueueAnimation(BlHash("gift"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    if (m_pCollectIcon == nullptr) {
        m_pCollectIcon = blSceneObject::CreateAsBl2D("movement_pet.bl2d", kZAMF_DefaultMaterial, 0, kZAMF_HUDAtlas);
        m_pCollectIcon->AddEventCallback(1, this, &Pet::OnCollectionIconDestroyed, nullptr);
        blSingleton<blRenderManager>::Instance()->RegisterBl2DSpriteReplacement(m_pScene, s_placementMarker,
            m_pCollectIcon);
        m_pCollectIcon->AddEventCallback(kBlEventTouchDown, this, &Pet::OnCollectRewards, nullptr);
    }
    // added a second time when the marker was just made
    m_pCollectIcon->AddEventCallback(kBlEventTouchDown, this, &Pet::OnCollectRewards, nullptr);
}

// 001f9ffc
void Pet::ReleaseData()
{
    if (s_pDefinitions != nullptr)
        free(s_pDefinitions);
    s_pDefinitions = nullptr;
}

// 001fa02c
Pet::SPetDefinition* Pet::GetPetDataByID(u32 id)
{
    if (s_pDefinitions != nullptr) {
        for (u32 i = 0; i < s_numDefinitions; i++) {
            if (s_pDefinitions[i].id == id)
                return &s_pDefinitions[i];
        }
    }
    return nullptr;
}

// 001fa0a4: the player's save entry for the active pet.
Pet::SSaveData* Pet::GetActivePetData()
{
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    Pet* pet = player->GetActivePet();
    if (pet != nullptr) {
        SPlayerSaveData* save = player->GetSaveData();
        for (u32 i = 0; i < save->petCount; i++) {
            if (save->pets[i].id == pet->GetBasicData()->id)
                return &save->pets[i];
        }
    }
    return nullptr;
}

// 001fa14c
void Pet::Place()
{
    blTimer* timer = blSingleton<blTimer>::Instance();
    // m_definition.id is read straight here, through GetBasicData below.
    if (timer->HasPersistentDelay(m_definition.id) && timer->GetPersistentDelay(m_definition.id) == 0) {
        timer->ClearPersistentDelay(m_definition.id);
        OnReturn(nullptr);
    }
    if (timer->HasPersistentDelay(GetBasicData()->id + s_petCooldown) &&
        timer->GetPersistentDelay(GetBasicData()->id + s_petCooldown) == 0) {
        u32 cooldown = GetBasicData()->id + s_petCooldown;
        u32 seconds = timer->GetPersistentTimeRemaining(GetBasicData()->id + s_petCooldown);
        timer->AddPersistentDelay(cooldown, seconds, this, &Pet::OnFetchReady, 0);
    }
    if (m_pCollectIcon != nullptr)
        m_pCollectIcon->RemoveEventCallback(0x12e, this, &Pet::OnCollectComplete);

    if (blSingleton<blTimer>::Instance()->GetPersistentDelay(m_definition.id) != 0) {
        // still out fetching
        m_pScene->ClearAnimationQueue();
        m_pScene->SetVisible(0);
        return;
    }
    if (m_pScene == nullptr)
        return;
    m_pScene->SetVisible(1);
    m_pScene->SetPosition(100.0f, 125.0f);
    m_pScene->ClearAnimationQueue();
    if (L_GetMetatype(m_pOwner) == kMetatype_Player) {
        m_pScene->HideBl2DSprite(s_placementMarker);
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 1);
        if (blSingleton<blTimer>::Instance()->GetPersistentDelay(GetBasicData()->id + s_petCooldown) == 0)
            m_pScene->SetTouchable(1);
        else
            m_pScene->SetTouchable(0);
    } else {
        m_pScene->SetTouchable(0);
    }
}

// 001fa410: event user data is unused; the pet's chat comes from the quests once nothing is pending.
void Pet::OnRefreshChat(blEvent*)
{
    if (blSingleton<blTimer>::Instance()->HasPersistentDelay(GetBasicData()->id + s_petCooldown))
        return;
    if (blSingleton<blTimer>::Instance()->HasPersistentDelay(m_definition.id))
        return;
    bool notPlayer;
    if (m_pOwner->GetLevelObject() != nullptr && L_GetMetatype(m_pOwner) != kMetatype_Player)
        notPlayer = true;
    else
        notPlayer = false;
    if (!notPlayer && GetActivePetData()->fetching == 0) {
        blSingleton<EpisodeManager>::Instance()->GetQuestManager()->GetChatForNPC(BlHash("NO_LOC"), m_definition.id,
            0, m_pScene, nullptr);
        if (m_chatHidden != 0)
            HideChatBubble();
    }
}

// 001fa52c: follows the owner's run animations.
void Pet::OnAnimComplete(blEvent* event)
{
    blAnimationEvent* anim = static_cast<blAnimationEvent*>(event);
    if (anim->m_animation == kPlayer_StartRunAnimation)
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState2, s_moveCycle, 1);
    else if (anim->m_animation == kPlayer_LoopRunAnimation)
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState2, s_moveEnd, 1);
    else if (anim->m_animation == kPlayer_EndRunAnimation)
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 1);
    if (anim->m_animation == kPlayer_StartTiredRunAnimation)
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState2, s_tiredCycle, 1);
    else if (anim->m_animation == kPlayer_LoopTiredRunAnimation)
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState2, s_tiredEnd, 1);
    else if (anim->m_animation == kPlayer_EndTiredRunAnimation)
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 1);
}

// 001fa66c
void Pet::OnAnimStart(blEvent* event)
{
    blAnimationEvent* anim = static_cast<blAnimationEvent*>(event);
    u32 sound = 0;
    if (anim->m_animation == s_attack)
        sound = BlHash("ZAMF_DogGrowl1.wav");
    else if (anim->m_animation == (u32)BlHash("gift"))
        sound = BlHash("ZAMF_DogBark3.wav");
    if (sound != 0)
        blSingleton<blSoundManager>::Instance()->Play(sound, 0, 0);
}

// 001fa6f4
void Pet::OnOwnerAttacked(blEvent*)
{
    if (blSingleton<blTimer>::Instance()->GetPersistentDelay(m_definition.id) == 0 &&
        m_pScene->GetBl2DInfo()->animation != s_attack && m_pScene->IsVisible(0)) {
        m_pScene->ClearAnimationQueue();
        m_pScene->QueueAnimation(s_attack, 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    }
}

// 001fa7a4: copies the owner's movement and dodges with it.
void Pet::OnPlayerMoved(blEvent* event)
{
    blAnimationEvent* anim = static_cast<blAnimationEvent*>(event);
    if (blSingleton<blTimer>::Instance()->GetPersistentDelay(m_definition.id) != 0)
        return;
    u32 queued;
    if (anim->m_animation == kPlayer_StartRunAnimation)
        queued = s_moveStart;
    else if (anim->m_animation == kPlayer_LoopRunAnimation)
        queued = s_moveCycle;
    else if (anim->m_animation == kPlayer_EndRunAnimation)
        queued = s_moveEnd;
    else if (anim->m_animation == kPlayer_StartTiredRunAnimation)
        queued = s_tiredStart;
    else if (anim->m_animation == kPlayer_LoopTiredRunAnimation)
        queued = s_tiredCycle;
    else if (anim->m_animation == kPlayer_EndTiredRunAnimation)
        queued = s_tiredEnd;
    else {
        if (anim->m_animation == (u32)BlHash("bite_1") || anim->m_animation == (u32)BlHash("swipe_1") ||
            anim->m_animation == (u32)BlHash("critical_attack_1") || anim->m_animation == (u32)BlHash("dodge")) {
            m_pScene->ClearAnimationQueue();
            m_pScene->QueueAnimation(BlHash("bite_dodge"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
        } else if (anim->m_animation == (u32)BlHash("tired")) {
            m_pScene->ClearAnimationQueue();
            m_pScene->QueueAnimation(BlHash("tired"), 0.0f, 1, (blSceneObject::EBl2DAnim_State)3, (u32)-1);
        }
        return;
    }
    m_pScene->ClearAnimationQueue();
    m_pScene->QueueAnimation(queued, 0.0f, 1, blSceneObject::kBl2DAnimState0, 1);
}

// 001fab60: true while the pet plays a movement animation (so the idle timer leaves it alone).
static int L_IsMoving(blSceneObject* scene)
{
    if (scene->GetBl2DInfo()->state == blSceneObject::kBl2DAnimState2)
        return 0;
    u32 animation = scene->GetBl2DInfo()->pScene->pAnimations[scene->GetBl2DInfo()->animation].id;
    bool moving;
    if (animation == s_moveStart || animation == s_moveCycle || animation == s_moveEnd || animation == s_tiredStart ||
        animation == s_tiredCycle || animation == s_tiredEnd || (u32)BlHash("bite_dodge") == animation ||
        (u32)BlHash("tired") == animation)
        moving = true;
    else
        moving = false;
    if (moving)
        return 1;
    return 0;
}

// 001fac50: plays an idle now and then.
void Pet::Update(blEvent*)
{
    if (blSingleton<blTimer>::Instance()->GetPersistentDelay(m_definition.id) == 0 && L_IsMoving(m_pScene) == 0) {
        m_pScene->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 1);
        m_pScene->QueueAnimation(s_idleAnimations[BlRandom_NextUInt(0, 0)], 0.0f, 1, blSceneObject::kBl2DAnimState0,
            (u32)-1);
    }
    blSingleton<blTimer>::Instance()->AddDelay(BlRandom_NextUInt(5000, 10000), this, &Pet::Update, nullptr, 0);
}

// 001fad48: the pet's bonuses, scaled by the player's save multipliers (0x1a4..0x1b4).
void Pet::ApplyBonus()
{
    if (L_GetMetatype(m_pOwner) != kMetatype_Player)
        return;
    SSaveData* save = GetActivePetData();
    if (save == nullptr)
        return;
    if (save != nullptr && save->applied != 0)
        return;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    f32 scale[5];
    BlMemCpy(scale, player->GetSaveData()->petBonusScale, sizeof(scale));
    player->ModifyAttribute((ICharacter::ECharacterAttribute_Type)2, (int)((f32)m_definition.bonus34 * scale[2]),
        0);
    player->ModifyAttribute(ICharacter::kAttributeEnergy, (int)((f32)m_definition.energyBonus * scale[1]), 1);
    player->ModifyAttribute(ICharacter::kAttributeMaxEnergy, (int)((f32)m_definition.energyBonus * scale[1]),
        0);
    player->ModifyAttribute(ICharacter::kAttributeHealth, (int)((f32)m_definition.healthBonus * scale[0]), 0);
    player->ModifyAttribute(ICharacter::kAttributeMaxHealth, (int)((f32)m_definition.healthBonus * scale[0]),
        0);
    player->ModifyAttribute((ICharacter::ECharacterAttribute_Type)5, (int)((f32)m_definition.bonus38 * scale[4]),
        0);
    save->applied = 1;
}

// 001faf28
void Pet::RemoveBonus()
{
    if (L_GetMetatype(m_pOwner) != kMetatype_Player)
        return;
    SSaveData* save = GetActivePetData();
    if (save == nullptr)
        return;
    if (save != nullptr && save->applied == 0)
        return;
    DPlayer* player = blSingleton<EpisodeManager>::Instance()->GetPlayer();
    f32 scale[5];
    BlMemCpy(scale, player->GetSaveData()->petBonusScale, sizeof(scale));
    player->ModifyAttribute((ICharacter::ECharacterAttribute_Type)2,
        (int)((f32)-m_definition.bonus34 * scale[2]), 0);
    player->ModifyAttribute(ICharacter::kAttributeEnergy, (int)((f32)-m_definition.energyBonus * scale[1]), 0);
    player->ModifyAttribute(ICharacter::kAttributeMaxEnergy, (int)((f32)-m_definition.energyBonus * scale[1]),
        0);
    player->ModifyAttribute(ICharacter::kAttributeHealth, (int)((f32)-m_definition.healthBonus * scale[0]), 0);
    player->ModifyAttribute(ICharacter::kAttributeMaxHealth, (int)((f32)-m_definition.healthBonus * scale[0]),
        0);
    player->ModifyAttribute((ICharacter::ECharacterAttribute_Type)5,
        (int)((f32)-m_definition.bonus38 * scale[4]), 0);
    save->applied = 0;
}

// 001fb114
Pet::SSaveData Pet::GetInitialSaveData()
{
    SSaveData save;
    save.applied = 0;
    save.id = m_definition.id;
    save.fetching = 0;
    save.item = 0;
    return save;
}

// 001fb13c: runs off for one of the given items; back in ten seconds.
void Pet::Fetch(u32* items, u32 count)
{
    blSingleton<blTimer>::Instance()->RemoveDelay(this);
    if (m_pScene == nullptr)
        return;
    m_pScene->ClearAnimationQueue();
    f32 direction = -1.0f;
    m_pScene->QueueAnimation(s_moveStart, direction * 122.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    m_pScene->QueueAnimation(s_moveCycle, direction * 244.0f, 0xc, blSceneObject::kBl2DAnimState0, (u32)-1);
    m_pScene->SetTouchable(0);
    GetActivePetData()->fetching = 1;
    GetActivePetData()->item = items[BlRandom_NextUInt(0, count - 1)];
    GetApp()->FlagDirty();
    blSingleton<blTimer>::Instance()->AddPersistentDelay(m_definition.id, 10, this, &Pet::OnReturn, 0);
}

// 001fb270
void Pet::OnReturn(blEvent*)
{
    if (m_pOwner == nullptr)
        return;
    if (L_GetMetatype(m_pOwner) != kMetatype_Player)
        return;
    blSingleton<blTimer>::Instance()->AddDelay(100, this, &Pet::Update, nullptr, 0);
    if (m_pScene != nullptr)
        m_pScene->SetTouchable(1);
}

// 001fb318
void Pet::OnFetchReady(blEvent*)
{
    if (m_pScene != nullptr)
        m_pScene->SetTouchable(1);
}

// 001fb340: hands out the fetched item and starts the cooldown.
void Pet::OnCollectRewards(blEvent*)
{
    if (L_GetMetatype(m_pOwner) != kMetatype_Player)
        return;
    GameplayState* gameplay = blSingleton<GameplayState>::Instance();
    blGameState* gameplayState = gameplay != nullptr ? static_cast<blGameState*>(gameplay) : nullptr;
    if (blSingleton<blStateManager>::Instance()->CurrentState() != gameplayState)
        return;
    m_pCollectIcon->QueueAnimation(BlHash("down state"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    m_pCollectIcon->QueueAnimation(BlHash("down state"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    m_pCollectIcon->QueueAnimation(BlHash("down state"), 0.0f, 1, blSceneObject::kBl2DAnimState0, (u32)-1);
    m_pCollectIcon->AddEventCallback(0x12e, this, &Pet::OnCollectComplete, nullptr);
    m_pCollectIcon->RemoveEventCallback(kBlEventTouchDown, this, &Pet::OnCollectRewards);

    LootManager::SLoot* loot = blSingleton<LootManager>::Instance()->CreateLootContainer(nullptr);
    SSaveData* save = GetActivePetData();
    for (u32 i = 0; i < m_definition.fetchCount; i++) {
        if (save->item != m_definition.fetchItems[i].item)
            continue;
        u32 cooldown = GetBasicData()->id + s_petCooldown;
        blSingleton<blTimer>::Instance()->AddPersistentDelay(cooldown, m_definition.fetchItems[i].cooldown, this,
            &Pet::OnFetchReady, 0);
        if (save->item == (u32)BlHash("cash")) {
            u32 amount = BlRandom_NextUInt(m_definition.fetchItems[i].min, m_definition.fetchItems[i].max);
            blSingleton<LootManager>::Instance()->AddReward(loot, (DPlayer::EPlayerReward_Type)1, amount, 1,
                m_pScene->GetWorldPos(1).x, 0);
        } else {
            u32 item = m_definition.fetchItems[i].item;
            u32 count = BlRandom_NextUInt(m_definition.fetchItems[i].min, m_definition.fetchItems[i].max);
            blSingleton<LootManager>::Instance()->AddLootItem(loot, item, count, 1, 1, m_pScene->GetWorldPos(1).x, 0);
        }
    }
    m_pScene->SetAnimState(blSceneObject::kBl2DAnimState1, BlHash("idle00"), 1);
    GetActivePetData()->fetching = 0;
}

// 001fb6bc
void Pet::OnCollectComplete(blEvent*)
{
    if (m_pCollectIcon == nullptr)
        return;
    m_pCollectIcon->RemoveEventCallback(0x12e, this, &Pet::OnCollectComplete);
    m_pScene->HideBl2DSprite(s_placementMarker);
}

// 001fb728: the chat bubble is the pet scene's first child when it is a render style 5 object.
void Pet::ShowChatBubble()
{
    m_chatHidden = 0;
    if (m_pScene == nullptr)
        return;
    if (m_pScene->GetNode()->GetNumChildren() == 0)
        return;
    if (m_pScene->GetNode()->GetFirstChild()->GetObject()->GetRenderStyle() == 5)
        m_pScene->GetNode()->GetFirstChild()->GetObject()->SetVisible(1);
}

// 001fb7c4
void Pet::HideChatBubble()
{
    m_chatHidden = 1;
    if (m_pScene == nullptr)
        return;
    if (m_pScene->GetNode()->GetNumChildren() == 0)
        return;
    if (m_pScene->GetNode()->GetFirstChild()->GetObject()->GetRenderStyle() == 5)
        m_pScene->GetNode()->GetFirstChild()->GetObject()->SetVisible(0);
}

// 001fb860
void Pet::HidePet()
{
    if (m_pScene != nullptr)
        m_pScene->SetVisible(0);
}

// the base character: stats, look (gender, colours, clothing parts) and the scene of every character.
#include "character_base.h"
#include "Decomp.h"
#include "bl_commandbuffer.h"
#include "customization_manager.h"
#include "episode_manager.h"
#include "global.h"
#include "decorator_player.h"
#include "zamf_utilities.h"
#include "bloo/bl_effectmanager.h"
#include "bloo/bl_stringmanager.h"
#include "bl_func.h"
#include "bl_random.h"
#include "bloo/bl_soundmanager.h"
#include "bloo/bl_levelobject.h"
#include "bloo/bl_sceneobject.h"

// 00155e18
int CharacterBase::GetAttributeValue(ECharacterAttribute_Type type)
{
    return m_pData->attributes[type];
}

// 00155e40
int* CharacterBase::GetAttributeValuePtr(ECharacterAttribute_Type type)
{
    return &m_pData->attributes[type];
}

// 00155e68
void CharacterBase::SetAttribute(ECharacterAttribute_Type type, u32 value)
{
    m_pData->attributes[type] = value;
}

// 00155e94
int* CharacterBase::GetAttributeTable()
{
    return m_pData->attributes.GetData();
}

// 001585b0
CharacterBase::CharacterBase(blSceneObject* scene, blLevelObject* object)
    : blObjComponent(kDecoratorComponent_Name, object)
{
    m_pHeadDecorator = nullptr;
    m_pSpawnData = nullptr;
    m_pScene = scene;
    scene->SetAnchor((bl2DAnchor)4);
    m_pScene->AddEventCallback(1, this, &CharacterBase::OnObjectDestroyed, nullptr);
    m_pData = &m_data;
    m_pName = m_name;
    // port: the original leaves m_data as malloc gave it (usually zero on android); a fresh spawn copies it into its
    // save before customizing, which does not set every field.
    BlMemZero(&m_data, sizeof(m_data));
}

// 001586b8 (and the thunk 001586a4, deleting 00158730 / 0015871c)
CharacterBase::~CharacterBase()
{
    m_pSpawnData = nullptr;
    // port: the original keeps the scene's destroyed callback, so a recycle (components go before the scene
    // object) writes into this freed component.
    if (m_pScene != nullptr)
        m_pScene->RemoveEventCallback(1, this, &CharacterBase::OnObjectDestroyed);
}

// 00158750
void CharacterBase::OnObjectDestroyed(blEvent*)
{
    m_pScene = nullptr;
}

// 00158764: a fresh spawn resets the whole decorator chain.
void CharacterBase::Init()
{
    if (m_pSpawnData->unknown20 != 0) {
        GetHeadDecorator()->Reset();
        m_pSpawnData->unknown20 = 0;
    }
    m_unknown298 = 0;
}

// 001587a8
void CharacterBase::Reset()
{
    BlMemZero(m_pData, 4);
    SetAttribute(kAttributeLevel, 1);
    ResetStats();
}

// 001587dc
int CharacterBase::HasSpentSkillPoints()
{
    return GetAttributeValue(kAttributeStatAttack) + GetAttributeValue(kAttributeStatEnergy) +
               GetAttributeValue(kAttributeStatHealth) + GetAttributeValue(kAttributeStatLuck) >
        0;
}

// 00158858
void CharacterBase::ResetStats()
{
    SetAttribute(kAttributeStatAttack, 0);
    SetAttribute(kAttributeStatEnergy, 0);
    SetAttribute(kAttributeStatHealth, 0);
    SetAttribute(kAttributeStatLuck, 0);
}

// 001588ac
void CharacterBase::Attack(ICharacter*)
{
}

// 001588b8
void CharacterBase::React(u32, int, u32)
{
}

// 001588c8
void CharacterBase::TakeHit(u32 damage, u32 type, int critical, f32 scale)
{
    char text[0x20];
    // the damage numbers rise from the top of the character.
    blVec2 position;
    if (!GetSceneObject()->IsSubRendered(0)) {
        position = GetSceneObject()->GetFinalPosition();
        position.y = position.y + GetSceneObject()->GetHeight();
        position.x = position.x + BlAbs(GetSceneObject()->GetWidth()) / 2.0f;
    } else {
        position = GetSceneObject()->GetPosition();
        position.x = position.x - GetSceneObject()->GetWidth() / 2.0f;
        position.y = position.y - GetSceneObject()->GetHeight() / 4.0f;
    }
    if (critical != 0) {
        blSingleton<EpisodeManager>::Instance()->Shake();
        blSingleton<blSoundManager>::Instance()->Play(BlHash("ZAMF_CriticalHit.wav"), 0, 0);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Critical Attack!", 0x81));
        position.y = position.y - 40.0f;
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
        position.x = position.x - 2.0f;
        position.y = position.y + 2.0f;
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, BlColour_FromHexString("fff000"));
        position.y = position.y - 40.0f;
    }
    // red for the player's hits taken, yellow otherwise; damage types colour their own.
    u32 colour = BlColour_FromHexString("C31758");
    if (GetHeadDecorator() == (ICharacter*)blSingleton<EpisodeManager>::Instance()->GetPlayer())
        colour = BlColour_FromHexString("F4CA03");
    if (BlHash("poison") == type) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Poison: %u", 0x81), damage);
        colour = BlColour_FromHexString("00ff84");
    } else if (BlHash("electric") == type) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Electric: %u", 0x81), damage);
        colour = BlColour_FromHexString("70e9ff");
    } else if (BlHash("fire") == type) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Fire: %u", 0x81), damage);
        colour = BlColour_FromHexString("ff7a38");
    } else if (BlHash("frost") == type) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("Frost: %u", 0x81), damage);
        colour = BlColour_FromHexString("ffffffff");
    } else if (type == s_damageNormal || type == 0) {
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text), "%u", damage);
    }
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
    position.x = position.x - 2.0f;
    position.y = position.y + 2.0f;
    blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, colour);
    // a scaled hit shows what the scale took off.
    if ((f64)scale < 0.99) {
        position.y = position.y + 50.0f;
        damage = (u32)((f32)damage / scale - (f32)damage);
        BlStrPrintf(__FILE__, __LINE__, text, sizeof(text),
            blSingleton<blStringManager>::Instance()->GetLocalizedString("(%u resisted)", 0x81), damage);
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, 0xff000000);
        position.x = position.x - 2.0f;
        position.y = position.y + 2.0f;
        blSingleton<blEffectManager>::Instance()->AddTextHalo(text, position, colour);
    }
}

// 00158f90
int CharacterBase::CheckRange(blSceneObject* target, int face)
{
    blSceneObject* scene = GetSceneObject();
    blVec2 own = scene->GetWorldPos(1);
    blVec2 other = target->GetWorldPos(1);
    f32 distance;
    if (own.x > other.x)
        distance = own.x - other.x;
    else
        distance = other.x - own.x;
    int direction = own.x < other.x ? 1 : -1;
    // signed steps of 244 past the first.
    int steps = BlFloatRound((distance - 244.0f - 0.5f) / 244.0f);
    if (face != 0 && ((direction == 1 && !scene->IsFlippedX()) || (direction == -1 && scene->IsFlippedX())))
        scene->FlipX();
    return direction * steps;
}

// 001590b4
int CharacterBase::IsAlive()
{
    if (m_pSpawnData->unknown14 == 0)
        return 0;
    return m_pSpawnData->attributes[kAttributeHealth] != 0;
}

// 001590f8
void CharacterBase::Die()
{
    m_pSpawnData->unknown14 = 0;
    if (m_pScene == nullptr)
        return;
    m_pScene->SetTouchable(0);
    blLevelObject* object = (blLevelObject*)m_pScene->GetLevelObject();
    m_pScene->RemoveEventCallback(0x12c, this, &CharacterBase::IdleAnimationCompleteCallback);
    object->Recycle();
}

// 00159184: keeps choosing idle animations while alive.
void CharacterBase::IdleAnimationCompleteCallback(blEvent*)
{
    GetSceneObject()->RemoveEventCallback(0x12c, this, &CharacterBase::IdleAnimationCompleteCallback);
    if (m_pSpawnData == nullptr || m_pSpawnData->unknown14 != 0) {
        m_pHeadDecorator->ChooseIdleAnimation();
        GetSceneObject()->AddEventCallback(0x12c, this, &CharacterBase::IdleAnimationCompleteCallback, nullptr);
    }
}

// 00159238
void CharacterBase::ChooseIdleAnimation()
{
    char name[0x20];
    blSceneObject* scene = GetSceneObject();
    // every other idle is the plain one.
    if (m_unknown298 == 0) {
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle00"), 1);
        m_unknown298 = 1;
        return;
    }
    m_unknown298 = 0;
    int count = 0;
    bool done = false;
    for (u32 i = 1; !done; i++) {
        BlStrPrintf(__FILE__, __LINE__, name, sizeof(name), "idle0%u", i);
        if (scene->HasAnim(BlHash(name)) == 0)
            done = true;
        else
            count++;
    }
    switch (BlRandom_NextInt(0, count) - 1) {
    case 0: {
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle01"), 1);
        // zombies moan (rats squeak) on their first idle; others skip the plain idle next time.
        if (GetLevelObject()->GetMetatype() != kMetatype_Zombie) {
            m_unknown298 = 1;
            break;
        }
        u32 sound = 0;
        if (BlHash(scene->GetBl2DInfo()->name) != BlHash("animalzombie.bl2d"))
            sound = GetCustomiztions()->gender == 2 ? BlHash("ZAMF_ZombieMoan2.wav") : BlHash("ZAMF_ZombieMoan.wav");
        else if (BlHash(scene->GetBl2DInfo()->name) == BlHash("animalzombie.bl2d"))
            sound = BlHash("ZAMF_RatIdle.wav");
        blSingleton<blSoundManager>::Instance()->Play(sound, 0, 1);
        break;
    }
    case 1:
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle02"), 1);
        break;
    case 2:
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle03"), 1);
        break;
    case 3:
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle04"), 1);
        break;
    case 4:
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle05"), 1);
        break;
    default:
        scene->SetAnimState((blSceneObject::EBl2DAnim_State)1, BlHash("idle00"), 0);
        break;
    }
}

// 00159524: attributes never go below 0.
void CharacterBase::ModifyAttribute(ECharacterAttribute_Type type, int delta, int)
{
    m_pData->attributes[type] = BlMax(m_pData->attributes[type] + delta, 0);
}

// 00159578
void CharacterBase::SetSlotColour(u32 slot, u32 colour)
{
    if (colour != 0)
        m_pData->customization.slotColours[slot] = colour;
}

// 001595ac
void CharacterBase::SetEyeColour(u32 colour)
{
    if (colour == 0)
        return;
    if (m_pData->customization.gender == 1) {
        GetSceneObject()->ColourBl2DSprite(BlHash("pupil_boy"), colour);
    } else if (m_pData->customization.gender == 2) {
        GetSceneObject()->ColourBl2DSprite(BlHash("pupil_girl"), colour);
        GetSceneObject()->ColourBl2DSprite(BlHash("makeup"), BlColour_FromHexString("723d6c"));
        GetSceneObject()->ColourBl2DSprite(BlHash("mouth_girl1"), BlColour_FromHexString("723d6c"));
    }
    m_pData->customization.colours[2] = colour;
}

// 001596b8
void CharacterBase::SetSkinColour(u32 colour)
{
    blSceneObject* scene = GetSceneObject();
    if (colour == 0)
        return;
    static const char* const parts[] = {"head", "body_boy", "body_girl", "legleftA", "legleftB", "legrightA",
        "legrightB", "armleftA", "armleftB", "armrightA", "armrightB", "handleftA", "handleftB", "handrightA"};
    for (const char* part : parts)
        scene->ColourBl2DSprite(BlHash(part), colour);
    blSingleton<CustomizationManager>::Instance()->RecolourExistingCustomization(this, 0, colour, 2);
    m_pData->customization.colours[0] = colour;
}

// 001598d0
void CharacterBase::SetHairColour(u32 colour)
{
    blSceneObject* scene = GetSceneObject();
    if (colour == 0)
        return;
    scene->ColourBl2DSprite(BlHash("eyebrows_boy"), colour);
    scene->ColourBl2DSprite(BlHash("eyebrows_girl"), colour);
    scene->ColourBl2DSprite(BlHash("hat2"), colour);
    scene->ColourBl2DSprite(BlHash("hat3"), colour);
    blSingleton<CustomizationManager>::Instance()->RecolourExistingCustomization(this, 0, colour, 1);
    blSingleton<CustomizationManager>::Instance()->RecolourExistingCustomization(this, 1, colour, 1);
    blSingleton<CustomizationManager>::Instance()->RecolourExistingCustomization(this, 3, colour, 1);
    m_pData->customization.colours[1] = colour;
}

// 001599d8
void CharacterBase::SetGender(u32 gender)
{
    if (gender == 1) {
        HideGirlParts();
        ShowBoyParts();
    } else if (gender == 2) {
        HideBoyParts();
        ShowGirlParts();
    }
    m_pData->customization.gender = gender;
}

// 00159a20
void CharacterBase::BaseZombieComponents()
{
    // every sprite shows.
    GetSceneObject()->ShowBl2DSprite(0, 1);
}

// 00159a44
void CharacterBase::BaseCharacterComponents()
{
    blSceneObject* scene = GetSceneObject();
    // no weapon or clothing shows until equipped.
    const u32 weapons[] = {kCharacter_Weapon_OneHandGun, kCharacter_Weapon_TwoHandMachineGun,
        kCharacter_Weapon_OneHandMelee, kCharacter_Weapon_TwoHandShotgun, kCharacter_Weapon_Chainsaw,
        kCharacter_Weapon_Flamethrower, kCharacter_Weapon_Wand, kCharacter_Weapon_RocketLauncher,
        kCharacter_Weapon_Fist, kCharacter_Weapon_Fist2, kCharacter_Weapon_MagicWand,
        kCharacter_Weapon_RockerLauncher};
    for (u32 weapon : weapons)
        scene->HideBl2DSprite(weapon);
    static const char* const parts[] = {"handleftB", "makeup", "shirt1", "shirt2", "bodyx", "backx", "headx", "beltx",
        "armright1", "armright2", "armleft1", "armleft2", "foot1", "foot2", "legleft1", "legleft2", "legright1",
        "legright2", "handleft1", "handleft2", "handright1", "hat1", "hat2", "hat3"};
    for (const char* part : parts)
        scene->HideBl2DSprite(BlHash(part));
    // the extra mouths hide (the girl's set for boys, the boy's set otherwise).
    if (GetGender() == 1) {
        static const char* const mouths[] = {"mouth_girl1", "mouth_girl2", "mouth_girl3", "mouth_girl4", "mouth_girl5"};
        for (const char* mouth : mouths)
            scene->HideBl2DSprite(BlHash(mouth));
    } else {
        static const char* const mouths[] = {"mouth1", "mouth2", "mouth3", "mouth4"};
        for (const char* mouth : mouths)
            scene->HideBl2DSprite(BlHash(mouth));
    }
}

// 00159ec8
void CharacterBase::ShowBaseClothing()
{
    blSceneObject* scene = GetSceneObject();
    static const char* const parts[] = {"shirt1", "shirt2", "armright1", "armright2", "armleft1", "armleft2", "foot1",
        "foot2", "legleft1", "legleft2", "legright1", "legright2", "handleft1", "handleft2", "handright1"};
    for (const char* part : parts)
        scene->ShowBl2DSprite(BlHash(part), 0);
}

// 0015a084
void CharacterBase::HideGirlParts()
{
    blSceneObject* scene = GetSceneObject();
    static const char* const parts[] = {"makeup", "eye_girl", "pupil_girl", "teeth_girl", "body_girl", "eyebrows_girl", "mouth_girl1"};
    for (const char* part : parts)
        scene->HideBl2DSprite(BlHash(part));
}

// 0015a150
void CharacterBase::ShowGirlParts()
{
    blSceneObject* scene = GetSceneObject();
    blLevelObject* object = GetLevelObject();
    static const char* const parts[] = {"makeup", "eye_girl", "pupil_girl", "teeth_girl", "body_girl", "eyebrows_girl", "mouth_girl1"};
    for (const char* part : parts)
        scene->ShowBl2DSprite(BlHash(part), 0);
    // zombies wear all three hats.
    if (object->GetMetatype() == kMetatype_Zombie) {
        scene->ShowBl2DSprite(BlHash("hat1"), 0);
        scene->ShowBl2DSprite(BlHash("hat2"), 0);
        scene->ShowBl2DSprite(BlHash("hat3"), 0);
    }
}

// 0015a2b0
void CharacterBase::HideBoyParts()
{
    blSceneObject* scene = GetSceneObject();
    static const char* const parts[] = {"eye_boy", "pupil_boy", "teeth_boy", "body_boy", "eyebrows_boy", "mouth1", "mouth2", "mouth3", "mouth4"};
    for (const char* part : parts)
        scene->HideBl2DSprite(BlHash(part));
}

// 0015a3b0
void CharacterBase::ShowBoyParts()
{
    blSceneObject* scene = GetSceneObject();
    blLevelObject* object = GetLevelObject();
    static const char* const parts[] = {"eye_boy", "pupil_boy", "teeth_boy", "body_boy", "eyebrows_boy", "mouth1",
        "mouth2", "mouth3", "mouth4"};
    for (const char* part : parts)
        scene->ShowBl2DSprite(BlHash(part), 0);
    // boy zombies wear hats one and three.
    if (object->GetMetatype() == kMetatype_Zombie) {
        scene->ShowBl2DSprite(BlHash("hat1"), 0);
        scene->HideBl2DSprite(BlHash("hat2"));
        scene->ShowBl2DSprite(BlHash("hat3"), 0);
    }
}

// 0015a548
void CharacterBase::SetCustomization(const SCustomization* customization)
{
    BlMemCpy(&m_pData->customization, customization, 0x74);
    SetGender(customization->gender);
    SetHairColour(customization->colours[1]);
    SetSkinColour(customization->colours[0]);
    SetEyeColour(customization->colours[2]);
}

// 0015a670
void CharacterBase::SetFacing(int facing)
{
    if (facing == 0) {
        if (m_pScene->IsFlippedX())
            m_pScene->FlipX();
    } else if (!m_pScene->IsFlippedX()) {
        m_pScene->FlipX();
    }
}

// 0015a6e8 (and the thunk 0015a6d4): the component deletes the whole decorator chain.
void CharacterBase::Cleanup()
{
    ICharacter* head = GetHeadDecorator();
    if (head != nullptr)
        delete head;
}

// 0015a724
void CharacterBase::OnConflictingSaveData(blEvent*)
{
}

// 0015a730: a spawn's saved data takes over; fresh spawns (and npcs after a version update) are customized again.
void CharacterBase::SetSpawnData(SSpawnSaveData* data)
{
    CustomizationManager* customizations = blSingleton<CustomizationManager>::Instance();
    CharacterBase* base = As<CharacterBase>(nullptr);
    bool customize = false;
    m_pSpawnData = data;
    if (m_pSpawnData->unknown20 != 0) {
        if (m_pSpawnData->unknown20 != 0)
            BlMemCpy((u8*)m_pSpawnData + 0x24, &m_data, 0xc0);
        if (m_pSpawnData->unknown20 != 0)
            m_pSpawnData->unknown14 = 1;
        customize = true;
    }
    if (blSingleton<EpisodeManager>::Instance()->ShouldResetNPCCustomizationsAfterVersionUpdate() != 0 &&
        base->GetLevelObject()->GetMetatype() == kMetatype_NPC)
        customize = true;
    m_pData = (SData*)((u8*)m_pSpawnData + 0x24);
    BlMemCpy(&base->m_pData->customization, &m_pData->customization, 0x74);
    if (customize)
        blSingleton<CustomizationManager>::Instance()->Customize(base);
    base->SetGender(m_pData->customization.gender);
    customizations->UpdateCustomizations(base, 0, 0);
    base->SetHairColour(base->GetHairColour());
    base->SetEyeColour(base->GetEyeColour());
    base->SetSkinColour(base->GetSkinColour());
}

// 0016d218
void CharacterBase::SetName(const char* name)
{
    BlStrCpy(m_pName, name, 0x20);
}

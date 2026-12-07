#include "bl_sceneobject.h"
#include "PortFrame.h"

#include "bl_app.h"
#include "bl_buffermanager.h"
#include "bl_levelobject.h"
#include "bl_popup.h"
#include "bl_stringmanager.h"
#include "bl_rendermanager.h"
#include "bl_scenenode.h"
#include "bl_sceneobjectmanager.h"
#include "bl_batch2dloader.h"
#include "bl_func.h"
#include "bl_textureatlas.h"
#include "bl_emittermanager.h"
#include "bl_timer.h"
#include "bl_objectmanager.h"
#include "bl_tweener.h"
#include "bl_resourcemgr.h"
#include "global.h"
#include "bl_2dscene.h"

#include <cstdlib>
#include <cstring>
#include <new>

// render manager events a scene object listens for (names invented).
static const u32 kBlEventRenderCycleCompleted = 0x5dc;
static const u32 kBlEventReloadResources = 0x5dd;

blHashTable<blSceneObject::SBl2DSceneCache*, 4>* blSceneObject::s_bl2dScenesCache;
blHashTable<u32, 4>* blSceneObject::s_zamfTimeExcludeList;

// 003ff8cc, set by this object's static init 000f2d48 (_INIT_9 000f2d84); unused here.
static u32 s_fontTextBuffer = BlHash("font_text_buffer");

// 000f1e88
void blSceneObject::ConstructSceneCache()
{
    if (s_bl2dScenesCache == nullptr)
        s_bl2dScenesCache = new blHashTable<SBl2DSceneCache*, 4>(0x100);
    if (s_zamfTimeExcludeList == nullptr)
        s_zamfTimeExcludeList = new blHashTable<u32, 4>(10);
}

// 000f1efc: the cached scenes themselves are not unloaded.
void blSceneObject::DestroySceneCache()
{
    if (s_bl2dScenesCache != nullptr) {
        s_bl2dScenesCache->RemoveAll();
        delete s_bl2dScenesCache;
        s_bl2dScenesCache = nullptr;
    }
    if (s_zamfTimeExcludeList != nullptr) {
        s_zamfTimeExcludeList->RemoveAll();
        delete s_zamfTimeExcludeList;
        s_zamfTimeExcludeList = nullptr;
    }
}

// 000ee290
blSceneObject::SBl2DInfo::SBl2DInfo()
{
}

// 000ed9f4
blSceneObject::SBl2DInfo::~SBl2DInfo()
{
}

// 000ed698: the "2x" name of a resource, with no check that it exists (no callers).
[[maybe_unused]] static char* L_GetRetinaName(const char* src, u32 size, char* dst)
{
    if (dst == nullptr || src == nullptr || size == 0)
        return nullptr;
    L_BlStrCpy(dst, src, size, __FILE__, 0x14);
    char suffix[32] = {};
    L_BlStrCpy(suffix, "2x", 0x20, __FILE__, 0x16);
    char* extension = BlStrGetExtension(dst);
    if (extension != nullptr)
        BlStrCat(suffix, extension, 0x20);
    BlStrCat(dst, suffix, size);
    return dst;
}

// 000ed784
blSceneObject::blSceneObject()
{
}

// 000ed7cc
blSceneObject::~blSceneObject()
{
}

// 000ed848: a visible, plain object with no render style, white, full alpha and an identity sub transform.
void blSceneObject::Create(u32 id, blSceneNode* node)
{
    CreateGO();
    m_uniqueId = id;
    m_pNode = node;
    m_pNode->Create(this);
    m_alive = 1;
    m_visible = 1;
    m_renderStyle = 0;
    m_renderDepth = 0;
    m_colour = 0xffffffff;
    m_fade = 0.0f;
    m_alpha = 1.0f;
    m_spriteColourExclusion = 0;
    m_registeredParentCount = 0;
    m_constraintCount = 0;
    m_subTransform.a = 1.0f;
    m_subTransform.b = 0.0f;
    m_subTransform.c = 0.0f;
    m_subTransform.d = 1.0f;
    m_subTransform.tx = 0.0f;
    m_subTransform.ty = 0.0f;
    m_subRender = 0;
    m_finalPosition.x = 0.0f;
    m_finalPosition.y = 0.0f;
    m_clippingOffset.x = 0.0f;
    m_clippingOffset.y = 0.0f;
    m_unknown660 = 0;
    m_boundsAdjustment.x = 0.0f;
    m_boundsAdjustment.y = 0.0f;
    m_anchor = kBlAnchorCenter;
    m_persistent = 0;
    m_forcedToMain = 0;
    m_clipping = 0;
    m_boundsOffset.x = 0.0f;
    m_boundsOffset.y = 0.0f;
    m_pLevelObject = nullptr;
    m_animationQueue.Clear();
    m_autoScale = 0;
    m_autoScaleDims.x = 0.0f;
    m_autoScaleDims.y = 0.0f;
    m_pInfo = nullptr;
}

// 000eda0c: frees the style info, then the node and the game object. CleanUp comes first (callers do both).
void blSceneObject::Destroy()
{
    switch (m_renderStyle) {
    case 1:
        if (static_cast<SFontInfo*>(m_pInfo)->pText != nullptr)
            free(static_cast<SFontInfo*>(m_pInfo)->pText);
        if (m_pInfo != nullptr) {
            delete static_cast<SFontInfo*>(m_pInfo);
            m_pInfo = nullptr;
        }
        break;
    case 2:
        if (m_pInfo != nullptr) {
            delete static_cast<SBl2DInfo*>(m_pInfo);
            m_pInfo = nullptr;
        }
        break;
    case 3:
        if (m_pInfo != nullptr) {
            delete static_cast<SSpriteInfo*>(m_pInfo);
            m_pInfo = nullptr;
        }
        break;
    case 4:
    case 5:
        if (m_pInfo != nullptr) {
            operator delete(m_pInfo);
            m_pInfo = nullptr;
        }
        break;
    case 6:
        if (m_pInfo != nullptr) {
            blEmitterManager::Instance()->RemoveParticleEmitter(
                static_cast<SParticleEmitterInfo*>(m_pInfo)->emitterId, 0);
            if (m_pInfo != nullptr) {
                delete static_cast<SParticleEmitterInfo*>(m_pInfo);
                m_pInfo = nullptr;
            }
        }
        break;
    }
    if (m_pNode != nullptr) {
        m_pNode->m_unknown14 = 1;
        m_pNode->Destroy();
    }
    blEvent event(2, this);
    RaiseEvent(&event);
    DestroyGO();
}

// 000edbb0: detaches the object and drops its shared 2d scene, tweens and delays.
void blSceneObject::CleanUp()
{
    DisableAutomaticReload();
    m_visible = 0;
    m_autoScale = 0;
    m_autoScaleDims.x = 0.0f;
    m_autoScaleDims.y = 0.0f;
    if (GetNode() != nullptr) {
        blSceneNode* parent = GetNode()->GetParentNode();
        if (parent != nullptr)
            parent->RemoveChild(this);
        GetNode()->m_pParent = nullptr;
    }
    if (m_renderStyle == 2) {
        blRenderManager::Instance()->RemoveEventCallback(kBlEventRenderCycleCompleted, this,
            &blSceneObject::OnRenderCycleCompleted);
        char name[64];
        if (BlGetDeviceType() == 7)
            GetSceneResourceForDevice(name, 64, static_cast<SBl2DInfo*>(m_pInfo)->name);
        else
            BlStrCpy(name, static_cast<SBl2DInfo*>(m_pInfo)->name, 64);
        SBl2DSceneCache** cache = s_bl2dScenesCache->GetItem(BlHash(name));
        if (cache != nullptr) {
            (*cache)->refCount--;
            if ((*cache)->refCount == 0) {
                BlResourceMgr_Unload2DScene(static_cast<SBl2DInfo*>(m_pInfo)->pScene, 0);
                s_bl2dScenesCache->RemoveItem(BlHash(name));
            }
        }
        blRenderManager::Instance()->CleanUpBl2DSpriteReplacement(m_uniqueId);
    }
    RemoveAllRegisteredParents();
    blTweener::Instance()->RemoveTween(this);
    blTimer::Instance()->RemoveDelay(this);
    blEvent event(1, this);
    RaiseEvent(&event);
    m_alive = 0;
}

// 000ee0ec: null when neither the atlas nor the batch loader can give the scene.
blSceneObject* blSceneObject::CreateAsBl2D(const char* name, u32 unknown, u32 atlas, u32 batch)
{
    char resource[64];
    GetSceneResourceForDevice(resource, 64, name);
    u32 id = BlHash(resource);
    if (batch != 0) {
        void* loader = blRenderManager::Instance()->GetBatchLoaderByID(batch);
        if (!BlBatch2DLoader_CanLoadScene(loader, BlHash(resource)))
            batch = 0;
        else
            atlas = 0;
    }
    if (batch == 0 && atlas == 0)
        return nullptr;
    blSceneObject* object = blSceneObjectManager::Instance()->CreateSceneObject(id);
    object->m_pInfo = CreateBl2DInfo(resource, unknown, atlas, batch);
    if (object->m_pInfo == nullptr) {
        object->CleanUp();
        blSceneObjectManager::Instance()->DestroySceneObject(object);
        return nullptr;
    }
    object->m_renderStyle = 2;
    object->SetWidth(static_cast<f32>(static_cast<SBl2DInfo*>(object->m_pInfo)->pScene->width));
    object->SetHeight(static_cast<f32>(static_cast<SBl2DInfo*>(object->m_pInfo)->pScene->height));
    BlStrCpy(static_cast<SBl2DInfo*>(object->m_pInfo)->name, name, 64);
    blRenderManager::Instance()->AddEventCallback(kBlEventRenderCycleCompleted, object,
        &blSceneObject::OnRenderCycleCompleted, nullptr);
    return object;
}

// 000ee2a8: the scene comes from the cache when another object loaded it.
blSceneObject::SBl2DInfo* blSceneObject::CreateBl2DInfo(const char* name, u32 unknown, u32 atlas, u32 batch)
{
    blRenderManager* renderManager = blRenderManager::Instance();
    blStaticBuffer* primary = blBufferManager::Instance()->GetPrimaryLoadBuffer();
    blStaticBuffer* secondary = blBufferManager::Instance()->GetSecondaryLoadBuffer();
    blStaticBuffer* persistent = nullptr;
    blBufferManager::SPersistentBuffer* buffer;
    if (atlas != 0)
        buffer = blBufferManager::Instance()->GetPersistentBuffer(atlas);
    else
        buffer = blBufferManager::Instance()->GetPersistentBuffer(batch);
    if (buffer != nullptr)
        persistent = &buffer->buffer;
    blBufferManager::Instance()->SanityCheck();
    void* memory = operator new(sizeof(SBl2DInfo));
    memset(memory, 0, sizeof(SBl2DInfo));
    SBl2DInfo* info = new (memory) SBl2DInfo();
    if (info == nullptr)
        return nullptr;
    bl2DScene* cached = nullptr;
    if (s_bl2dScenesCache->ItemExists(BlHash(name))) {
        SBl2DSceneCache* cache = *s_bl2dScenesCache->GetItem(BlHash(name));
        cache->refCount++;
        cached = cache->pScene;
    }
    if (batch == 0) {
        blTextureAtlas* textureAtlas = renderManager->GetTextureAtlas(atlas);
        blBufferManager::Instance()->SanityCheck();
        info->pScene = cached != nullptr ? cached
                                         : BlResourceMgr_Load2DSceneExInt(name, textureAtlas, nullptr, primary,
                                               secondary, persistent, 0, nullptr, 0.0f, 1, __FILE__, 0x1f0);
        info->batch = 0;
    } else {
        info->batch = batch;
        void* loader = blRenderManager::Instance()->GetBatchLoaderByID(batch);
        info->pScene = cached != nullptr ? cached
                                         : BlResourceMgr_Load2DSceneExInt(name, nullptr, loader, primary, secondary,
                                               persistent, 0, nullptr, 0.0f, 1, __FILE__, 0x205);
    }
    if (!s_bl2dScenesCache->ItemExists(BlHash(name))) {
        SBl2DSceneCache* cache = new SBl2DSceneCache;
        cache->pScene = nullptr;
        cache->refCount = 0;
        cache->refCount = 1;
        cache->pScene = info->pScene;
        s_bl2dScenesCache->SetItem(BlHash(name), cache);
    }
    if (info == nullptr || info->pScene == nullptr)
        return nullptr;
    info->atlas = atlas;
    info->unknown4 = unknown;
    info->frame = 0;
    info->animation = 0;
    info->renderCallback = nullptr;
    info->state = kBl2DAnimState1;
    info->callback.Clear();
    info->unknown20 = 0;
    info->visualCount = 0;
    BlMemZero(info->visuals, 0x1c00);
    blBufferManager::Instance()->SanityCheck();
    return info;
}

// the event the render manager raises to reload an atlas (layout invented past blEvent).
struct SReloadEvent : blEvent {
    u32 unknownC; // 0x0c
    u32 atlas;    // 0x10
};

// 000ee94c: reloads the 2d scene or the sprite file when its atlas is reloaded.
void blSceneObject::Reload(blEvent* event)
{
    blRenderManager* renderManager = blRenderManager::Instance();
    blStaticBuffer* primary = blBufferManager::Instance()->GetPrimaryLoadBuffer();
    blStaticBuffer* secondary = blBufferManager::Instance()->GetSecondaryLoadBuffer();
    u32 atlas = static_cast<SReloadEvent*>(event)->atlas;
    blBufferManager::SPersistentBuffer* persistent = blBufferManager::Instance()->GetPersistentBuffer(atlas);
    atlas = static_cast<SReloadEvent*>(event)->atlas;
    if (m_renderStyle == 2) {
        SBl2DInfo* info = GetBl2DInfo();
        if (info->atlas != atlas)
            return;
        BlResourceMgr_Unload2DScene(info->pScene, 0);
        char name[128];
        GetSceneResourceForDevice(name, 64, static_cast<SBl2DInfo*>(m_pInfo)->name);
        if (info->batch == 0) {
            info->pScene = BlResourceMgr_Load2DSceneExInt(name, renderManager->GetTextureAtlas(atlas), nullptr,
                primary, secondary, &persistent->buffer, 0, nullptr, 0.0f, 1, __FILE__, 0x2e3);
        } else {
            void* loader = renderManager->GetBatchLoaderByID(info->batch);
            info->pScene = BlResourceMgr_Load2DSceneExInt(name, nullptr, loader, primary, secondary,
                &persistent->buffer, 0, nullptr, 0.0f, 1, __FILE__, 0x2f9);
        }
        SBl2DSceneCache** cache = s_bl2dScenesCache->GetItem(BlHash(name));
        if (cache != nullptr)
            (*cache)->pScene = info->pScene;
    } else if (m_renderStyle == 3) {
        SSpriteInfo* info = GetSpriteInfo();
        if (info == nullptr || info->atlas != atlas)
            return;
        blTextureAtlas* textureAtlas = blRenderManager::Instance()->GetTextureAtlas(atlas);
        if (info->name[0] != '\0') {
            blStaticBuffer* buffer = blBufferManager::Instance()->GetSecondaryLoadBuffer();
            char path[128];
            GetSceneResourceForDevice(path, 128, info->name);
            // the base name is cut but never used.
            char base[128];
            char* dot = BlStrGetFirstCharOccurrence(info->name, '.');
            L_BlStrCpy(base, info->name, static_cast<u32>(dot + 1 - info->name), __FILE__, 800);
            blErrorCode error = renderManager->LoadSpriteIntoAtlas(path, textureAtlas->pTexture->format,
                info->atlas, buffer, info->sprite);
            if (error == kBlErrorDuplicate || error == kBlErrorSuccess)
                info->pSprite = BlTextureAtlas_GetSpriteByName(textureAtlas, info->sprite);
        }
    }
    blBufferManager::Instance()->SanityCheck();
}

// 000ee760: a new 2d scene or sprite object from the same source, with an id made unique by the time.
blSceneObject* blSceneObject::Duplicate()
{
    blSceneObject* copy = nullptr;
    if (m_renderStyle == 2) {
        u32 unknown = GetBl2DInfoConst()->unknown4;
        u32 atlas = GetBl2DInfoConst()->atlas;
        u32 batch = GetBl2DInfoConst()->batch;
        copy = CreateAsBl2D(GetBl2DInfoConst()->name, unknown, atlas, batch);
        copy->SetUniqueID(m_uniqueId + BlHash("duplicate") + BlGetTimeInMs(1));
        copy->SetPosition(0.0f, 0.0f);
    } else if (m_renderStyle == 3) {
        u32 material = GetSpriteInfoConst()->material;
        u32 atlas = GetSpriteInfoConst()->atlas;
        copy = CreateAsSprite(GetSpriteInfoConst()->pSprite->id, material, atlas);
        copy->SetUniqueID(m_uniqueId + BlHash("duplicate") + BlGetTimeInMs(1));
        copy->FlipY();
    }
    return copy;
}

// 000ee58c: a 16 x 16 object; null when the emitter manager has no room.
blSceneObject* blSceneObject::CreateAsParticleEmitter(const char* name, u32 effect, u32 atlas, u32 material)
{
    blSceneObject* object = blSceneObjectManager::Instance()->CreateSceneObject(BlHash(name));
    object->m_pInfo = CreateParticleEmitterInfo(effect, atlas, material, object);
    if (object->m_pInfo == nullptr) {
        if (object != nullptr)
            delete object;
        return nullptr;
    }
    object->m_renderStyle = 6;
    object->SetWidth(16.0f);
    object->SetHeight(16.0f);
    return object;
}

// 000ee630: the persistent buffer lookup has no effect.
blSceneObject::SParticleEmitterInfo* blSceneObject::CreateParticleEmitterInfo(u32 effect, u32 atlas, u32 material,
    blSceneObject* object)
{
    if (atlas != 0)
        blBufferManager::Instance()->GetPersistentBuffer(atlas);
    blBufferManager::Instance()->SanityCheck();
    SParticleEmitterInfo* info = new SParticleEmitterInfo;
    info->pEmitter = nullptr;
    info->buffer = 0;
    info->atlas = 0;
    info->emitterId = 0;
    info->emitterId = blEmitterManager::Instance()->CreateParticleEmitter(atlas, material, object);
    if (info->emitterId == 0)
        return nullptr;
    info->pEmitter = blEmitterManager::Instance()->GetParticleEmitter(info->emitterId);
    info->atlas = material;
    info->buffer = atlas;
    blEmitterManager::Instance()->SetParticleEmitterEffect("particles.blpe", info->emitterId, effect, 0, 0.0f);
    return info;
}

// 000ee710
void blSceneObject::StartParticleEffect()
{
    blEmitterManager* manager = blEmitterManager::Instance();
    manager->StartParticleEmitterEffect(static_cast<SParticleEmitterInfo*>(GetParticleEmitterInfo())->emitterId);
}

// 000ee738
void blSceneObject::StopParticleEffect()
{
    blEmitterManager* manager = blEmitterManager::Instance();
    manager->StopParticleEmitterEffect(static_cast<SParticleEmitterInfo*>(GetParticleEmitterInfo())->emitterId);
}

// 000f1df8: the emitters among the direct children are deleted at the end of the frame.
void blSceneObject::RemoveAttachedParticleEmitters()
{
    blSceneNode* node = GetNode()->GetFirstChild();
    while (node != nullptr) {
        blSceneObject* child = node->GetObject();
        blSceneNode* next = child->GetNode()->GetNextSibling();
        if (child->GetRenderStyle() == 6 && node->GetObject() != nullptr)
            blObjectManager::Instance()->PrepareToDelete(node->GetObject());
        node = next;
    }
}

// 000eec14: 100 wide, as tall as the middle sprite; the atlas may be a batch loader's.
blSceneObject* blSceneObject::CreateAsThreePatch(u32 left, u32 middle, u32 right, u32 atlas, u32 material)
{
    blSceneObject* object = blSceneObjectManager::Instance()->CreateSceneObject(middle);
    SThreePatchInfo* info = new SThreePatchInfo();
    object->m_pInfo = info;
    blTextureAtlas* textureAtlas = blRenderManager::Instance()->GetTextureAtlas(atlas);
    if (textureAtlas == nullptr) {
        void* loader = blRenderManager::Instance()->GetBatchLoaderByID(atlas);
        if (loader != nullptr)
            textureAtlas = BlBatch2DLoader_GetTextureAtlas(loader);
    }
    info->sprites[0] = BlTextureAtlas_GetSpriteByName(textureAtlas, left);
    info->sprites[1] = BlTextureAtlas_GetSpriteByName(textureAtlas, middle);
    info->sprites[2] = BlTextureAtlas_GetSpriteByName(textureAtlas, right);
    info->atlas = atlas;
    info->material = material;
    object->SetWidth(100.0f);
    object->SetHeight(info->sprites[1]->size.y);
    object->m_renderStyle = 4;
    return object;
}

// 000eed64: 200 x 200, made from the centre sprite's id.
blSceneObject* blSceneObject::CreateAsNinePatch(u32 sprite0, u32 sprite1, u32 sprite2, u32 sprite3, u32 sprite4,
    u32 sprite5, u32 sprite6, u32 sprite7, u32 sprite8, u32 atlas, u32 material)
{
    blSceneObject* object = blSceneObjectManager::Instance()->CreateSceneObject(sprite4);
    SNinePatchInfo* info = new SNinePatchInfo();
    object->m_pInfo = info;
    blTextureAtlas* textureAtlas = blRenderManager::Instance()->GetTextureAtlas(atlas);
    const u32 ids[9] = {sprite0, sprite1, sprite2, sprite3, sprite4, sprite5, sprite6, sprite7, sprite8};
    for (u32 i = 0; i < 9; i++)
        info->sprites[i] = BlTextureAtlas_GetSpriteByName(textureAtlas, ids[i]);
    info->material = material;
    info->atlas = atlas;
    object->SetWidth(200.0f);
    object->SetHeight(200.0f);
    object->m_renderStyle = 5;
    return object;
}

// 000ee888: the user data is the atlas of the 2d scene or sprite.
void blSceneObject::EnableAutomaticReload()
{
    u32 atlas = 0;
    if (m_renderStyle == 2)
        atlas = GetBl2DInfo()->atlas;
    else if (m_renderStyle == 3)
        atlas = GetSpriteInfo()->atlas;
    blRenderManager::Instance()->AddEventCallback(kBlEventReloadResources, this, &blSceneObject::Reload,
        reinterpret_cast<void*>(static_cast<uintptr_t>(atlas)));
}

// 000ee908
void blSceneObject::DisableAutomaticReload()
{
    blRenderManager::Instance()->RemoveEventCallback(kBlEventReloadResources, this, &blSceneObject::Reload);
}

// 000f12fc: visible up the tree. with an id, only that object (under the grand parent) is asked.
int blSceneObject::IsVisible(u32 within)
{
    if (m_visible == 0)
        return 0;
    blSceneObject* grandParent = IGame::GetGrandParent();
    int visible = m_visible;
    if (within != 0) {
        grandParent->GetNode();
        blSceneNode* node = blSceneNode::GetChildNodeByID(within);
        if (node != nullptr)
            return node->GetObject()->IsVisible(0) == 0 ? 0 : 1;
    }
    if (GetNode() == nullptr)
        return 0;
    blSceneNode* parent = GetNode()->GetParentNode();
    if (parent != nullptr)
        visible = parent->GetObject()->IsVisible(within);
    return visible;
}

// 000f1744: up the tree and through the registered parents.
int blSceneObject::IsParent(blSceneObject* parent)
{
    blSceneNode* node = GetNode()->GetParentNode();
    if (node != nullptr) {
        if (node->GetObject() == parent || node->GetObject()->IsParent(parent) != 0)
            return 1;
    }
    for (u32 i = 0; i < m_registeredParentCount; i++) {
        if (m_registeredParents[i] == parent || m_registeredParents[i]->IsParent(parent) != 0)
            return 1;
    }
    return 0;
}

// 000f1610: the clipping dims around the final position, shifted by the clipping offset and half the size
// difference.
blRect blSceneObject::GetFinalClippingRect()
{
    blRect rect = {{0.0f, 0.0f}, {0.0f, 0.0f}};
    rect.max.x = m_clippingDims.x;
    rect.max.y = m_clippingDims.y;
    blVec2 half = {0.0f, 0.0f};
    half.x = BlAbs(m_clippingDims.x - GetWidth()) * 0.5f;
    half.y = BlAbs(m_clippingDims.y - GetHeight()) * 0.5f;
    rect = BlRect_MakeValid(rect);
    blVec2 position = GetFinalPosition() + m_clippingOffset + half;
    rect = BlRect_Move(rect, position);
    return rect;
}

// 000f14f8: the clipping dims scaled by the transform, centred, shifted by the clipping offset.
blRect blSceneObject::GetClippingRect()
{
    blMat2x3 transform = GetTransform();
    blRect rect = {{0.0f, 0.0f}, {0.0f, 0.0f}};
    rect.min.x = -(m_clippingDims.x * transform.a) / 2.0f;
    rect.min.y = -(m_clippingDims.y * transform.d) / 2.0f;
    rect.max.x = (m_clippingDims.x * transform.a) / 2.0f;
    rect.max.y = (m_clippingDims.y * transform.d) / 2.0f;
    rect = blRect_CalcBoundingRect(rect, transform);
    return BlRect_Move(rect, m_clippingOffset);
}

// 000f1818: times the parents' alpha.
f32 blSceneObject::GetAlpha()
{
    blSceneNode* node = GetNode();
    if (node == nullptr || node->GetParentNode() == nullptr)
        return m_alpha;
    return m_alpha * node->GetParentNode()->GetObject()->GetAlpha();
}

// 000c0b18
void* blSceneObject::GetLevelObject()
{
    return m_pLevelObject;
}

// 000c0b2c
blSceneNode* blSceneObject::GetNode()
{
    return m_pNode;
}

// 000c0b40
void blSceneObject::SetVisible(int visible)
{
    m_visible = visible;
}

// 000c0b58
u32 blSceneObject::GetRenderStyle()
{
    return m_renderStyle;
}

// 000c0b6c
u32 blSceneObject::GetNumRegisteredParents()
{
    return m_registeredParentCount;
}

// 000c0b80
void blSceneObject::EnableClipping()
{
    m_clipping = 1;
}

// 000c0b94
void blSceneObject::DisableClipping()
{
    m_clipping = 0;
}

// 000c0ba8
blVec2 blSceneObject::GetClippingDims()
{
    return m_clippingDims;
}

// 000c0bc8
u32 blSceneObject::GetColour()
{
    return m_colour;
}

// 000c0bdc
void blSceneObject::SetAlpha(f32 alpha)
{
    m_alpha = alpha;
}

// 000c0bf4
bool blSceneObject::IsFlippedX()
{
    return m_transform.a < 0.0f;
}

// 000c0c20
bool blSceneObject::IsFlippedY()
{
    return m_transform.d < 0.0f;
}

// 000c0c4c
void blSceneObject::SetSubRender(int subRender)
{
    m_subRender = subRender;
}

// 000c0c60
blVec2 blSceneObject::GetFinalPosition()
{
    return m_finalPosition;
}

// 000c3cfc
void blSceneObject::SetPersistent(int persistent)
{
    m_persistent = persistent;
}

// 000cb69c
int blSceneObject::IsForcedToMainRenderer()
{
    return m_forcedToMain;
}

// 000dccfc
const char* blSceneObject::GetText()
{
    return static_cast<SFontInfo*>(m_pInfo)->pText;
}

// 000dcd14
void blSceneObject::ForceToMainRenderer()
{
    m_forcedToMain = 1;
}

// 000dcd28
void blSceneObject::AdjustBounds(f32 x, f32 y)
{
    m_boundsAdjustment.x = x;
    m_boundsAdjustment.y = y;
}

// 000e6474
u32 blSceneObject::GetFontMaterial()
{
    return static_cast<SFontInfo*>(m_pInfo)->material;
}

// 000e648c
u32 blSceneObject::GetFontName()
{
    return static_cast<SFontInfo*>(m_pInfo)->name;
}

// 000e64a4
u32 blSceneObject::GetTextAlign()
{
    return static_cast<SFontInfo*>(m_pInfo)->align;
}

// 000e64bc
u32 blSceneObject::GetSpriteColourExlusion()
{
    return m_spriteColourExclusion;
}

// 000e64d0
u32 blSceneObject::GetIconColour()
{
    return m_iconColour;
}

// 000e64e4
void blSceneObject::SetSubFade(f32 fade)
{
    m_subFade = fade;
}

// 000e64fc
void blSceneObject::SetSubTransform(blMat2x3 transform)
{
    m_subRender = 1;
    m_subTransform = transform;
}

// 000e653c
void blSceneObject::SetFinalPosition(blVec2 position)
{
    m_finalPosition = position;
}

// 000e6560
u32 blSceneObject::GetAnchor()
{
    return m_anchor;
}

// 000e6574
int blSceneObject::IsPersistent()
{
    return m_persistent;
}

// 000e6588
blVec2 blSceneObject::GetBoundsAdjustment()
{
    return m_boundsAdjustment;
}

// 000e65a8
blVec2 blSceneObject::GetBoundsOffset()
{
    return m_boundsOffset;
}

// 000f05a4
u32 blSceneObject::GetUniqueID()
{
    return m_uniqueId;
}

// 000f05b8: only while the object is alive.
void blSceneObject::SetUniqueID(u32 id)
{
    if (m_alive != 0)
        m_uniqueId = id;
}

// 000ef2bc: count copies, while there is room.
void blSceneObject::QueueAnimation(u32 animation, f32 speed, u32 count, EBl2DAnim_State state, u32 unknown)
{
    for (u32 i = 0; i < count; i++) {
        if (m_animationQueue.GetNumItems() < 0x10) {
            SAnimationQueueInfo info;
            info.animation = animation;
            info.unknown4 = speed;
            info.unknown8 = state;
            info.unknownC = unknown;
            m_animationQueue.Push(info);
        }
    }
}

// 000ef33c: also puts the 2d scene back to the animation and state saved when the queue started.
void blSceneObject::ClearAnimationQueue()
{
    m_animationQueue.Clear();
    m_unknown660 = 0;
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    info->state = static_cast<EBl2DAnim_State>(info->unknown1C);
    info->animation = info->unknown20;
}

// 000ef384
void blSceneObject::TrimAnimationQueue()
{
    m_animationQueue.Clear();
}

// 000ef39c
u32 blSceneObject::AnimationQueueLength()
{
    return m_animationQueue.GetNumItems();
}

// 000f023c: no check for a full list.
void blSceneObject::AddRegisteredParent(blSceneObject* parent)
{
    m_registeredParents[m_registeredParentCount++] = parent;
}

// 000f0274
void blSceneObject::RemoveRegisteredParent(u32 id)
{
    for (u32 i = 0; i < m_registeredParentCount; i++) {
        if (m_registeredParents[i]->GetUniqueID() == id) {
            m_registeredParents.RemoveAt(i);
            m_registeredParentCount--;
            return;
        }
    }
}

// 000f02f8
bool blSceneObject::HasRegisteredParent(u32 id)
{
    for (u32 i = 0; i < m_registeredParentCount; i++) {
        if (m_registeredParents[i]->GetUniqueID() == id)
            return true;
    }
    return false;
}

// 000f0360
void blSceneObject::RemoveAllRegisteredParents()
{
    for (u32 i = 0; i < m_registeredParentCount; i++)
        blSingleton<blRenderManager>::Instance()->UnregisterBl2DSpriteReplacement(m_registeredParents[i]->GetUniqueID(),
            m_uniqueId);
    m_registeredParentCount = 0;
}

// 000f03d4
blSceneObject* blSceneObject::GetRegisteredParentAt(u32 index)
{
    return m_registeredParents[index];
}

// 000f03fc: one constraint per id; a full list shows a debug popup.
void blSceneObject::AddConstraint(u32 id, u32 value)
{
    for (u32 i = 0; i < m_constraintCount; i++) {
        if (m_constraints[i].id == id)
            return;
    }
    if (m_constraintCount < 0x30) {
        SConstaint& constraint = m_constraints[m_constraintCount++];
        constraint.id = id;
        constraint.value = value;
    } else {
        blSingleton<blPopup>::Instance()->ShowDebugPopup("D_ ERROR",
            "D_ There's a problem registering this object contstraint to the parent. It's greater than "
            "kMaxRegisteredParents. Either something isn't cleaning up, or they're not being removed. Tell a developer.");
    }
}

// 000f04c0: the index is not stepped back after a removal, so a following match is skipped, as in the original.
void blSceneObject::RemoveConstraint(u32 id)
{
    for (u32 i = 0; i < m_constraintCount; i++) {
        if (m_constraints[i].id == id) {
            m_constraints.RemoveAt(i);
            m_constraintCount--;
        }
    }
}

// 000f0534
u32 blSceneObject::GetContaints(u32 id)
{
    for (u32 i = 0; i < m_constraintCount; i++) {
        if (m_constraints[i].id == id)
            return m_constraints[i].value;
    }
    return 0;
}

// 000eddc4: render style 3, sized from the sprite (half size on device type 7).
blSceneObject* blSceneObject::CreateAsSprite(u32 id, u32 unknown, u32 atlas)
{
    blSceneObject* object = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(id);
    object->m_pInfo = CreateSpriteInfo(id, unknown, atlas);
    f32 scale = 1.0f;
    if (BlGetDeviceType() == 7)
        scale = 0.5f;
    SSpriteInfo* info = static_cast<SSpriteInfo*>(object->m_pInfo);
    object->SetWidth(info->pSprite->size.x * scale);
    object->SetHeight(info->pSprite->size.y * scale);
    object->m_renderStyle = 3;
    return object;
}

// 000ede74: the atlas is looked up among the atlases, then the batch loaders.
blSceneObject::SSpriteInfo* blSceneObject::CreateSpriteInfo(u32 sprite, u32 material, u32 atlas)
{
    SSpriteInfo* info = static_cast<SSpriteInfo*>(operator new(sizeof(SSpriteInfo)));
    memset(info, 0, sizeof(SSpriteInfo));
    info->material = material;
    info->atlas = atlas;
    info->sprite = sprite;
    BlMemZero(info->name, sizeof(info->name));
    blTextureAtlas* textureAtlas = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(atlas);
    if (textureAtlas == nullptr) {
        void* loader = blSingleton<blRenderManager>::Instance()->GetBatchLoaderByID(atlas);
        textureAtlas = BlBatch2DLoader_GetTextureAtlas(loader);
        if (textureAtlas == nullptr)
            return nullptr;
    }
    info->pSprite = BlTextureAtlas_GetSpriteByName(textureAtlas, sprite);
    return info;
}

// 000edf1c
void blSceneObject::ResetSpriteSource()
{
    SSpriteInfo* info = static_cast<SSpriteInfo*>(m_pInfo);
    blTextureAtlas* atlas = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(info->atlas);
    info->pSprite = BlTextureAtlas_GetSpriteByName(atlas, info->sprite);
}

u32 blSceneObject::s_fontBufferId;

// 000cdf08: replaces a text variable with its string, or an empty string.
const char* BLOOReplacementStringLookupFunc(void* context, const char* name)
{
    if (name != nullptr) {
        const char* string = blSingleton<blStringManager>::Instance()->GetString(BlHash(name));
        if (string != nullptr)
            return string;
    }
    return "";
}

// 000edf64: render style 1, 100 wide, not touchable; the last two arguments are not used.
blSceneObject* blSceneObject::CreateAsFont(u32 id, const char* text, u32 name, u32 material, u32 minSize,
    blTextAlign align, u32 unknown, const char* unused1, u32 unused2)
{
    blSceneObject* object = blSingleton<blSceneObjectManager>::Instance()->CreateSceneObject(id);
    object->m_pInfo = CreateFontInfo(text, name, material, minSize, align, unknown);
    object->m_renderStyle = 1;
    object->m_iconColour = 0xffffffff;
    object->SetWidth(100.0f);
    object->SetTouchable(0);
    return object;
}

// 000edfe4: the text buffer is at least the text's length plus one, with its variables filled in.
blSceneObject::SFontInfo* blSceneObject::CreateFontInfo(const char* text, u32 name, u32 material, u32 minSize,
    blTextAlign align, u32 unknown)
{
    SFontInfo* info = new SFontInfo();
    BlMemZero(info, sizeof(SFontInfo));
    info->name = name;
    info->material = material;
    info->align = align;
    u32 size = BlMax(static_cast<u32>(BlStrLen(text) + 1), minSize);
    info->bufferSize = size;
    info->pText = static_cast<char*>(malloc(size));
    if (BlHash(BlGetDeviceLanguage()) == BlHash("en"))
        info->unknownC = 0;
    else
        info->unknownC = unknown;
    BlStrFillInVars_s(info->pText, size, text, BLOOReplacementStringLookupFunc, nullptr);
    info->unknown18 = 0;
    return info;
}

// 000ee0c4
void blSceneObject::CreateFontBuffer(u32 size)
{
    blSingleton<blBufferManager>::Instance()->CreatePersistentBuffer(s_fontBufferId, size);
}

// 000f05dc
void blSceneObject::SetMaterial(u32 material)
{
    // the original writes the word at arm offset 4 of whatever info the object has. port: the same field per style,
    // since the host infos differ (a bl2d info's pScene is 8 bytes, so a raw +4 write broke it).
    switch (m_renderStyle) {
    case 1:
        static_cast<SFontInfo*>(m_pInfo)->name = material;
        break;
    case 2:
        static_cast<SBl2DInfo*>(m_pInfo)->unknown4 = material;
        break;
    case 3:
        static_cast<SSpriteInfo*>(m_pInfo)->pSprite = reinterpret_cast<const blSprite*>(static_cast<uintptr_t>(material));
        break;
    case 4:
        static_cast<SThreePatchInfo*>(m_pInfo)->sprites[1] =
            reinterpret_cast<const blSprite*>(static_cast<uintptr_t>(material));
        break;
    case 5:
        static_cast<SNinePatchInfo*>(m_pInfo)->sprites[1] =
            reinterpret_cast<const blSprite*>(static_cast<uintptr_t>(material));
        break;
    case 6:
        static_cast<SParticleEmitterInfo*>(m_pInfo)->buffer = material;
        break;
    }
}

// 000f05f4
void blSceneObject::SetColour(u32 colour, u32 exclusion)
{
    m_colour = colour;
    m_spriteColourExclusion = exclusion;
}

// 000f0618: a zero depth takes the parent's.
u32 blSceneObject::GetRenderDepth()
{
    if (m_renderDepth == 0) {
        m_pNode->GetParentNode();
        if (m_pNode->GetParentNode() != nullptr)
            return m_pNode->GetParentNode()->GetObject()->GetRenderDepth();
    }
    return m_renderDepth;
}

// 000f0684
blSceneObject::SSpriteInfo* blSceneObject::GetSpriteInfo()
{
    return m_renderStyle == 3 ? static_cast<SSpriteInfo*>(m_pInfo) : nullptr;
}

// 000f06ac
blSceneObject::SBl2DInfo* blSceneObject::GetBl2DInfo()
{
    return m_renderStyle == 2 ? static_cast<SBl2DInfo*>(m_pInfo) : nullptr;
}

// 000f06d4
blSceneObject::SFontInfo* blSceneObject::GetFontInfo()
{
    return m_renderStyle == 1 ? static_cast<SFontInfo*>(m_pInfo) : nullptr;
}

// 000f06fc
void* blSceneObject::GetParticleEmitterInfo()
{
    return m_pInfo;
}

// 000f0710
const void* blSceneObject::GetParticleEmitterInfoConst()
{
    return m_pInfo;
}

// 000f0724
const blSceneObject::SSpriteInfo* blSceneObject::GetSpriteInfoConst()
{
    return static_cast<SSpriteInfo*>(m_pInfo);
}

// 000f0738
const blSceneObject::SBl2DInfo* blSceneObject::GetBl2DInfoConst()
{
    return static_cast<SBl2DInfo*>(m_pInfo);
}

// 000f074c
const blSceneObject::SFontInfo* blSceneObject::GetFontInfoConst()
{
    return static_cast<SFontInfo*>(m_pInfo);
}

// 000f0760
blSceneObject::SThreePatchInfo* blSceneObject::GetThreePatchInfo()
{
    return static_cast<SThreePatchInfo*>(m_pInfo);
}

// 000f0774
blSceneObject::SNinePatchInfo* blSceneObject::GetNinePatchInfo()
{
    return static_cast<SNinePatchInfo*>(m_pInfo);
}

// 000f0788: the atlas id from the 2d scene (+8), sprite (+0) or particle emitter (+4) info.
u32 blSceneObject::GetTextureAtlasName()
{
    u32 name = 0;
    if (m_renderStyle == 2)
        name = GetBl2DInfo()->atlas;
    else if (m_renderStyle == 3)
        name = GetSpriteInfo()->atlas;
    else if (m_renderStyle == 6)
        name = static_cast<u32*>(GetParticleEmitterInfo())[1];
    return name;
}

// 000f0884
blVec2 blSceneObject::GetPosition()
{
    blMat2x3 transform = GetTransform();
    blVec2 position = {transform.tx, transform.ty};
    return position;
}

// 000f09a0
f32 blSceneObject::GetScaleX()
{
    blMat2x3 transform = GetTransform();
    blVec2 axis = {transform.a, transform.b};
    return BlVec2_Length(axis);
}

// 000f09c8
f32 blSceneObject::GetScaleY()
{
    blMat2x3 transform = GetTransform();
    blVec2 axis = {transform.c, transform.d};
    return BlVec2_Length(axis);
}

// 000f0e80
void blSceneObject::SetRenderDepth(ERenderDepth_Level depth)
{
    m_renderDepth = depth;
}

// 000f0e94
void blSceneObject::SetFade(f32 fade)
{
    m_fade = fade;
}

// 000f0ea8: fades add up the tree; a sub rendered object adds its sub fade instead.
f32 blSceneObject::GetFade()
{
    if (m_subRender != 0)
        return m_fade + m_subFade;
    if (m_pNode != nullptr && m_pNode->GetParentNode() != nullptr)
        return m_pNode->GetParentNode()->GetObject()->GetFade() + m_fade;
    return m_fade;
}

// 000f0f44: flips the sign bit of the x scale.
void blSceneObject::FlipX()
{
    m_transform.a = -m_transform.a;
}

// 000f0f64
void blSceneObject::FlipY()
{
    m_transform.d = -m_transform.d;
}

// 000f0f84: the 2d scene's name, at +0x1c3c in its info.
const char* blSceneObject::GetResourceName()
{
    if (GetRenderStyle() == 2)
        return GetBl2DInfo()->name;
    return nullptr;
}

// 000f0fbc
void blSceneObject::AttachToLevelObject(blLevelObject* levelObject)
{
    m_pLevelObject = levelObject;
    if (m_pLevelObject != nullptr)
        static_cast<blLevelObject*>(m_pLevelObject)->SetSceneObject(this);
}

// 000f0ff0
f32 blSceneObject::GetWidth()
{
    f32 width = m_width;
    return width * GetTransform().a;
}

// 000f1024
f32 blSceneObject::GetHeight()
{
    f32 height = m_height;
    return height * GetTransform().d;
}

// 000f13c0: only checks that there is a world object.
bool blSceneObject::IsInView()
{
    return IGame::GetWorldObject() != nullptr;
}

// 000f1494
void blSceneObject::SetClippingDims(f32 width, f32 height)
{
    EnableClipping();
    m_clippingDims.x = width;
    m_clippingDims.y = height;
}

// 000f14c0
void blSceneObject::SetClippingOffset(f32 x, f32 y)
{
    m_clippingOffset.x = x;
    m_clippingOffset.y = y;
}

// 000f14e4
int blSceneObject::IsClipping()
{
    return m_clipping;
}

// 00155da4
void blSceneObject::SetAnchor(bl2DAnchor anchor)
{
    m_anchor = anchor;
}

// 0015b1ac
u32 blSceneObject::GetTextBufferSize()
{
    return static_cast<SFontInfo*>(m_pInfo)->bufferSize;
}

// 001909a8
void blSceneObject::OffsetBounds(blVec2 offset)
{
    m_boundsOffset = offset;
}

// 0019c924
void blSceneObject::SetAutoScale(int autoScale)
{
    m_autoScale = autoScale;
    AutoScale();
}

// 0019c944
void blSceneObject::SetAutoScaleDims(blVec2 dims)
{
    m_autoScaleDims = dims;
    AutoScale();
}

// 0019c978
bool blSceneObject::IsAnimationQueued()
{
    return m_animationQueue.GetNumItems() != 0;
}

// 000ef5e0
void blSceneObject::OnRenderCycleCompleted(blEvent* event)
{
    m_unknown420 = 0;
}

// 000ef420
void blSceneObject::AutoScale()
{
    if (m_autoScale == 0)
        return;
    if (!(static_cast<double>(m_autoScaleDims.x) > 0.01 || static_cast<double>(m_autoScaleDims.y) > 0.01))
        return;
    f32 scale = 1.0f;
    if (GetRealHeight() > m_autoScaleDims.y && static_cast<double>(m_autoScaleDims.y) > 0.01)
        scale = m_autoScaleDims.y / GetRealHeight();
    if (GetRealWidth() > m_autoScaleDims.x && static_cast<double>(m_autoScaleDims.x) > 0.01) {
        f32 widthScale = m_autoScaleDims.x / GetRealWidth();
        if (widthScale < scale)
            scale = widthScale;
    }
    SetScale(scale, scale);
}

// 000eef3c
int blSceneObject::HasAnim(u32 animation)
{
    if (GetBl2DInfo() != nullptr) {
        SBl2DInfo* info = GetBl2DInfo();
        for (u32 i = 0; i < info->pScene->animationCount; i++) {
            bl2DSceneAnimation anim = info->pScene->pAnimations[i];
            if (anim.id == animation)
                return 1;
        }
    }
    return 0;
}

// 000eefbc: an unknown animation keeps the old one; while m_unknown660 is set the change is undone at the end.
void blSceneObject::SetAnimState(EBl2DAnim_State state, u32 animation, int restart)
{
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    EBl2DAnim_State oldState = info->state;
    u32 oldFrame = info->frame;
    u32 oldAnimation = info->animation;
    u32 oldUnknown20 = info->unknown20;
    info->state = state;
    if (animation != 0xffffffff) {
        if (info->animation != Bl2DScene_GetAnimationIndexFromId(info->pScene, animation))
            info->frame = 0;
        if (restart != 0)
            info->frame = 0;
        info->animation = Bl2DScene_GetAnimationIndexFromId(info->pScene, animation);
        info->unknown20 = Bl2DScene_GetAnimationIndexFromId(info->pScene, animation);
        if (info->animation == 0xffffffff) {
            info->state = oldState;
            info->frame = oldFrame;
            info->animation = oldAnimation;
            info->unknown20 = oldUnknown20;
        } else {
            blAnimationEvent event(0x12d, animation, info->frame,
                Bl2DScene_GetAnimationFrameCountByIndex(info->pScene, info->animation), this, 0.0f);
            RaiseEvent(&event);
        }
    }
    if (m_unknown660 != 0) {
        info->state = oldState;
        info->frame = oldFrame;
        info->animation = oldAnimation;
    }
}

// 000ef134: like SetAnimState with a start frame (-1 keeps it); an unknown animation also resets the frame.
void blSceneObject::SetAnimStateFromQueue(EBl2DAnim_State state, u32 animation, int restart, u32 frame)
{
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    EBl2DAnim_State oldState = info->state;
    u32 oldAnimation = info->animation;
    u32 oldUnknown20 = info->unknown20;
    info->state = state;
    if (animation == 0xffffffff)
        return;
    if (info->animation != Bl2DScene_GetAnimationIndexFromId(info->pScene, animation))
        info->frame = 0;
    if (restart != 0)
        info->frame = 0;
    if (frame != 0xffffffff)
        info->frame = frame;
    info->animation = Bl2DScene_GetAnimationIndexFromId(info->pScene, animation);
    if (info->animation == 0xffffffff) {
        info->state = oldState;
        info->frame = 0;
        info->animation = oldAnimation;
        info->unknown20 = oldUnknown20;
    } else {
        blAnimationEvent event(0x12d, animation, info->frame,
            Bl2DScene_GetAnimationFrameCountByIndex(info->pScene, info->animation), this, 0.0f);
        RaiseEvent(&event);
    }
}

// 000ef268
int blSceneObject::IsAnimState(EBl2DAnim_State state, u32 animation)
{
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    if (info->state != state)
        return 0;
    return info->animation == Bl2DScene_GetAnimationIndexFromId(info->pScene, animation) ? 1 : 0;
}

// 000ef3b8: playing some other animation from a later frame.
int blSceneObject::IsAnimating(u32 animation)
{
    if (m_renderStyle != 2)
        return 0;
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    u32 index = Bl2DScene_GetAnimationIndexFromId(info->pScene, animation);
    if (info->animation == index || info->state == kBl2DAnimState2 || info->frame == 0)
        return 0;
    return 1;
}

// the frame step times (zombie_game.cpp).
extern f32 ZAMF_UpdateTime;
extern f32 REAL_UpdateTime;

// 000ef5f8: starts the queued animation when the current one allows it, then steps the 2d scene a frame each
// update over a thirtieth of a second (real time for scenes on the exclude list, otherwise game time and only once
// per render cycle). raises 0x12f every update, 0x12c at the end of an animation, 0x12d on a loop, 0x130 when a
// queued one with an offset starts and 0x12e when the queue empties.
void blSceneObject::UpdateAnimation(blMat2x3 transform)
{
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    if (!PortFrame_Tick()) { // port: between ticks the frame only moves with its object
        Bl2DScene_UpdateAnimation(info->pScene, info->animation, info->frame, &transform);
        return;
    }
    if (m_animationQueue.GetNumItems() != 0) {
        SAnimationQueueInfo queued = *m_animationQueue.Peek();
        u32 frames = Bl2DScene_GetAnimationFrameCountByIndex(info->pScene, info->animation);
        bool next = (m_unknown660 != 0 && info->frame == 0) ||
            (m_unknown660 != 0 && info->frame == frames - 1 && info->state == 3);
        if (next) {
            SetAnimStateFromQueue(static_cast<EBl2DAnim_State>(queued.unknown8), queued.animation, 0, queued.unknownC);
            if (queued.unknown4 != 0.0f) {
                blAnimationEvent event(0x130, queued.animation, info->frame, frames, this, queued.unknown4);
                RaiseEvent(&event);
            }
        } else if (m_unknown660 == 0) {
            info->unknown20 = info->animation;
            info->unknown1C = info->state;
            m_unknown660 = 1;
            SetAnimStateFromQueue(static_cast<EBl2DAnim_State>(queued.unknown8), queued.animation, 1, queued.unknownC);
            if (queued.unknown4 != 0.0f) {
                frames = Bl2DScene_GetAnimationFrameCountByIndex(info->pScene, info->animation);
                blAnimationEvent event(0x130, queued.animation, info->frame, frames, this, queued.unknown4);
                RaiseEvent(&event);
            }
        }
    }
    Bl2DScene_UpdateAnimation(info->pScene, info->animation, info->frame, &transform);
    u32 frames = Bl2DScene_GetAnimationFrameCountByIndex(info->pScene, info->animation);
    if (info->state != kBl2DAnimState2) {
        if (s_zamfTimeExcludeList->GetItem(BlHash(info->name)) == nullptr) {
            if (static_cast<double>(ZAMF_UpdateTime) > 0.033 && m_unknown420 == 0)
                info->frame++;
        } else {
            if (static_cast<double>(REAL_UpdateTime) > 0.033)
                info->frame++;
        }
        {
            blAnimationEvent event(0x12f, info->pScene->pAnimations[info->animation].id, info->frame, frames, this,
                0.0f);
            RaiseEvent(&event);
        }
        if (info->frame >= frames) {
            if (info->state == kBl2DAnimState0)
                SetAnimState(kBl2DAnimState2, 0xffffffff, 0);
            if (info->state == 3) {
                info->frame = frames - 1;
                if (m_unknown660 == 0)
                    info->state = kBl2DAnimState2;
            } else {
                info->frame = 0;
                if (info->state == kBl2DAnimState1) {
                    blAnimationEvent event(0x12d, info->pScene->pAnimations[info->animation].id, info->frame,
                        Bl2DScene_GetAnimationFrameCountByIndex(info->pScene, info->animation), this, 0.0f);
                    RaiseEvent(&event);
                }
            }
            if (m_unknown660 == 0) {
                blAnimationEvent event(300, info->pScene->pAnimations[info->animation].id, info->frame, frames, this,
                    0.0f);
                RaiseEvent(&event);
            } else {
                if (m_animationQueue.Peek() == nullptr)
                    return;
                SAnimationQueueInfo* queued = m_animationQueue.Peek();
                u32 animation = queued->animation;
                f32 offset = queued->unknown4;
                u32 state = queued->unknown8;
                SetX(blGameObject::GetPosition().x + offset);
                m_animationQueue.Pop();
                {
                    blAnimationEvent event(300, animation, info->frame, frames, this, 0.0f);
                    RaiseEvent(&event);
                }
                if (m_animationQueue.GetNumItems() == 0) {
                    m_unknown660 = 0;
                    blAnimationEvent event(0x12e, animation, info->frame, frames, this, 0.0f);
                    RaiseEvent(&event);
                    if (state != 3) {
                        info->state = static_cast<EBl2DAnim_State>(info->unknown1C);
                        info->animation = info->unknown20;
                    }
                }
            }
        }
    }
    m_unknown420 = 1;
}

// 000efc54: marks the name's override hidden, or adds one.
void blSceneObject::HideBl2DSprite(u32 name)
{
    if (GetRenderStyle() != 2)
        return;
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    for (u32 i = 0; i < info->visualCount; i++) {
        if (info->visuals[i].name == name) {
            info->visuals[i].hidden = 1;
            return;
        }
    }
    if (info->visualCount < 0x100) {
        info->visuals[info->visualCount].name = name;
        info->visuals[info->visualCount].hidden = 1;
        info->visualCount++;
    } else {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x518, false);
    }
}

// 000efd58: with all set every sprite is shown and nothing is added.
void blSceneObject::ShowBl2DSprite(u32 name, int all)
{
    if (GetRenderStyle() != 2)
        return;
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    for (u32 i = 0; i < info->visualCount; i++) {
        if (all == 0) {
            if (info->visuals[i].name == name) {
                info->visuals[i].hidden = 0;
                return;
            }
        } else {
            info->visuals[i].hidden = 0;
        }
    }
    if (all != 0)
        return;
    if (info->visualCount < 0x100) {
        info->visuals[info->visualCount].name = name;
        info->visuals[info->visualCount].hidden = 0;
        info->visualCount++;
    } else {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x543, false);
    }
}

// 000efe8c: like HideBl2DSprite, for the fade.
void blSceneObject::FadeBl2DSprite(u32 name, f32 fade)
{
    if (GetRenderStyle() != 2)
        return;
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    for (u32 i = 0; i < info->visualCount; i++) {
        if (info->visuals[i].name == name) {
            info->visuals[i].fade = fade;
            info->visuals[i].faded = 1;
            return;
        }
    }
    if (info->visualCount < 0x100) {
        info->visuals[info->visualCount].name = name;
        info->visuals[info->visualCount].fade = fade;
        info->visuals[info->visualCount].faded = 1;
        info->visualCount++;
    } else {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x564, false);
    }
}

// 000effd0
void blSceneObject::ColourBl2DSprite(u32 name, u32 colour)
{
    if (GetRenderStyle() != 2)
        return;
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    for (u32 i = 0; i < info->visualCount; i++) {
        if (info->visuals[i].name == name) {
            info->visuals[i].colour = colour;
            info->visuals[i].coloured = 1;
            return;
        }
    }
    if (info->visualCount < 0x100) {
        info->visuals[info->visualCount].name = name;
        info->visuals[info->visualCount].colour = colour;
        info->visuals[info->visualCount].coloured = 1;
        info->visualCount++;
    } else {
        BlDebug_PushError(kBlErrorOutOfSpace, __FILE__, 0x585, false);
    }
}

// 000f0114: white when there is no override.
u32 blSceneObject::GetBl2DSpriteColour(u32 name)
{
    if (GetRenderStyle() == 2) {
        SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
        for (u32 i = 0; i < info->visualCount; i++) {
            if (info->visuals[i].name == name)
                return info->visuals[i].colour;
        }
    }
    return 0xffffffff;
}

// 000f01a8
f32 blSceneObject::GetSpriteFade(u32 name)
{
    if (GetRenderStyle() == 2) {
        SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
        for (u32 i = 0; i < info->visualCount; i++) {
            if (info->visuals[i].name == name)
                return info->visuals[i].fade;
        }
    }
    return 0.0f;
}

// 000f1264: grows the text buffer when the size asked is larger.
void blSceneObject::SetText(const char* text, u32 size, const char*, u32)
{
    if (text == nullptr || m_renderStyle != 1)
        return;
    SFontInfo* info = static_cast<SFontInfo*>(m_pInfo);
    if (info->bufferSize < size) {
        if (info->pText != nullptr)
            free(info->pText);
        info->pText = static_cast<char*>(malloc(size));
        info->bufferSize = size;
    }
    BlStrFillInVars_s(info->pText, size, text, BLOOReplacementStringLookupFunc, nullptr);
}

// 000f13e0: a zero scale keeps the current one; flips are kept.
void blSceneObject::SetScale(f32 x, f32 y)
{
    blMat2x3 transform = m_transform;
    if (IsFlippedX())
        x = -x;
    if (IsFlippedY())
        y = -y;
    if (x != 0.0f)
        transform.a = x;
    if (y != 0.0f)
        transform.d = y;
    SetTransform(transform);
}

// 000f1d90
int blSceneObject::IsSubRendered(int upTree)
{
    if (upTree == 0)
        return m_subRender;
    for (blSceneNode* node = GetNode(); node != nullptr; node = node->GetParentNode()) {
        if (node->GetObject()->IsSubRendered(0) != 0)
            return 1;
    }
    return 0;
}

// 000f07ec: how far through the queued animation the current frame is, times its speed.
f32 blSceneObject::GetLinearRootMotionOffset()
{
    if (m_unknown660 == 0)
        return 0.0f;
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    u32 frames = Bl2DScene_GetAnimationFrameCountByIndex(info->pScene, info->animation);
    SAnimationQueueInfo* queued = m_animationQueue.Peek();
    if (queued == nullptr || frames == 0)
        return 0.0f;
    return static_cast<f32>(info->frame) / static_cast<f32>(frames) * queued->unknown4;
}

// 000f08b0: the parent's transform (or the sub render transform) times the object's own.
blMat2x3 blSceneObject::GetTransform()
{
    if (m_pNode == nullptr)
        return {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    blMat2x3 own = blGameObject::GetTransform();
    blMat2x3 parent = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    blMat2x3 sub = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    if (m_pNode->GetParentNode() != nullptr)
        parent = m_pNode->GetParentNode()->GetObject()->GetTransform();
    if (m_subRender == 0)
        return parent * own;
    sub = m_subTransform;
    return sub * own;
}

// 000f09f4: the size and bounds adjustment through the transform, moved by the bounds offset and cut to every
// clipping ancestor.
blRect blSceneObject::GetBounds()
{
    blMat2x3 transform = GetTransform();
    blRect bounds = {{0.0f, 0.0f}, {0.0f, 0.0f}};
    bounds.min.x = -(m_width * transform.a) / 2.0f;
    bounds.min.y = -(m_height * transform.d) / 2.0f;
    bounds.max.x = (m_width * transform.a) / 2.0f;
    bounds.max.y = (m_height * transform.d) / 2.0f;
    bounds = BlRect_MakeValid(bounds);
    bounds.min.x = bounds.min.x - m_boundsAdjustment.x;
    bounds.max.x = bounds.max.x + m_boundsAdjustment.x;
    bounds.min.y = bounds.min.y - m_boundsAdjustment.y;
    bounds.max.y = bounds.max.y + m_boundsAdjustment.y;
    bounds = BlRect_MakeValid(bounds);
    bounds = blRect_CalcBoundingRect(bounds, transform);
    bounds = BlRect_Move(bounds, m_boundsOffset);
    for (blSceneNode* node = m_pNode->GetParentNode(); node != nullptr; node = node->GetParentNode()) {
        blSceneObject* parent = node->GetObject();
        if (parent->IsClipping() != 0) {
            blRect clip = node->GetObject()->GetFinalClippingRect();
            bounds.min.x = BlMax(clip.min.x, bounds.min.x);
            bounds.min.y = BlMax(clip.min.y, bounds.min.y);
            bounds.max.x = BlMin(clip.max.x, bounds.max.x);
            bounds.max.y = BlMin(clip.max.y, bounds.max.y);
        }
    }
    return bounds;
}

// 000f0c7c: the size less the bounds adjustment, at the final position plus the bounds offset, cut to every
// clipping ancestor.
blRect blSceneObject::GetFinalbounds()
{
    blRect bounds = {{0.0f, 0.0f}, {0.0f, 0.0f}};
    bounds.max.x = GetWidth();
    bounds.max.y = GetHeight();
    bounds = BlRect_MakeValid(bounds);
    bounds.min.x = bounds.min.x + m_boundsAdjustment.x;
    bounds.max.x = bounds.max.x - m_boundsAdjustment.x;
    bounds.min.y = bounds.min.y + m_boundsAdjustment.y;
    bounds.max.y = bounds.max.y - m_boundsAdjustment.y;
    bounds = BlRect_MakeValid(bounds);
    bounds = BlRect_Move(bounds, GetFinalPosition());
    bounds = BlRect_Move(bounds, m_boundsOffset);
    for (blSceneNode* node = m_pNode->GetParentNode(); node != nullptr; node = node->GetParentNode()) {
        if (node->GetObject()->IsClipping() != 0) {
            blRect clip = node->GetObject()->GetFinalClippingRect();
            bounds.min.x = BlMax(clip.min.x, bounds.min.x);
            bounds.min.y = BlMax(clip.min.y, bounds.min.y);
            bounds.max.x = BlMin(clip.max.x, bounds.max.x);
            bounds.max.y = BlMin(clip.max.y, bounds.max.y);
        }
    }
    return bounds;
}

// 000efb80: a node's frame of the current animation frame, placed at the final position (y up from the scene's
// bottom).
bl2DSceneFrame* blSceneObject::GetBl2DSceneFrame(u32 name)
{
    blMat2x3 transform = {1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f};
    blVec2 position = GetFinalPosition();
    if (position.x != 0.0f && position.y != 0.0f) {
        transform.tx = position.x;
        transform.ty = position.y;
    }
    SBl2DInfo* info = static_cast<SBl2DInfo*>(m_pInfo);
    Bl2DScene_UpdateAnimation(info->pScene, info->animation, info->frame, &transform);
    bl2DSceneFrame* frame = Bl2DScene_GetNodeFrameByName(info->pScene, name, nullptr, 0);
    if (frame != nullptr)
        frame->transform.ty = static_cast<f32>(info->pScene->height) + frame->transform.ty;
    return frame;
}

// 000f1058: a sprite's rect at its node in the 2d scene (or the origin), its size scaled by the node's transform.
// unflipped, the rect reaches twice the height below the node.
blRect blSceneObject::GetSpriteBounds(u32 sprite, u32 atlas)
{
    blRect bounds = {{0.0f, 0.0f}, {0.0f, 0.0f}};
    blMat2x3 transform = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    if (m_renderStyle == 2) {
        bl2DSceneFrame* frame = GetBl2DSceneFrame(sprite);
        if (frame == nullptr)
            return bounds;
        transform = frame->transform;
    }
    f32 right = transform.tx;
    f32 top = transform.ty;
    blTextureAtlas* textureAtlas = blRenderManager::Instance()->GetTextureAtlas(atlas);
    if (textureAtlas == nullptr) {
        void* loader = blRenderManager::Instance()->GetBatchLoaderByID(atlas);
        if (loader != nullptr)
            textureAtlas = BlBatch2DLoader_GetTextureAtlas(loader);
    }
    const blSprite* found = BlTextureAtlas_GetSpriteByName(textureAtlas, sprite);
    if (found == nullptr)
        return bounds;
    blVec2 column0 = {transform.a, transform.b};
    blVec2 column1 = {transform.c, transform.d};
    f32 width = static_cast<f32>(BlRound(found->size.x * BlVec2_Length(column0)));
    f32 height = static_cast<f32>(BlRound(found->size.y * BlVec2_Length(column1)));
    f32 left;
    if (!IsFlippedX()) {
        left = right;
        right = right + width;
    } else {
        left = right - width;
    }
    f32 bottom;
    if (!IsFlippedY()) {
        bottom = top - (height + height);
        top = top - height;
    } else {
        bottom = top - height;
    }
    bounds.max.x = right;
    bounds.max.y = top;
    bounds.min.x = left;
    bounds.min.y = bottom;
    return bounds;
}

// 000f1888: the position in the world object's space (its bottom left, unscaled). the world can be an ancestor,
// a registered parent of this object (a sprite replacement: the position of its node in the world's 2d scene,
// with parallax when asked) or a registered parent of an ancestor.
blVec2 blSceneObject::GetWorldPos(int parallax)
{
    blSceneObject* world = IGame::GetWorldObject();
    if (world == nullptr)
        return GetPosition();
    u32 worldId = world->GetUniqueID();
    blVec2 position = {0.0f, 0.0f};
    blVec2 half = {BlAbs(world->GetWidth()) * 0.5f, BlAbs(world->GetHeight()) * 0.5f};
    blVec2 origin = world->GetPosition() - half;
    blVec2 scale = {world->GetScaleX(), world->GetScaleY()};
    if (GetNode() == nullptr)
        return position;
    u32 relation = 0;
    for (blSceneNode* node = GetNode()->GetParentNode(); node != nullptr; node = node->GetParentNode()) {
        if (node->GetObject() == world)
            relation = 1;
    }
    if (relation == 0) {
        for (u32 i = 0; i < m_registeredParentCount; i++) {
            if (m_registeredParents[i]->GetUniqueID() == worldId)
                relation = 2;
        }
    }
    if (relation == 0) {
        for (blSceneNode* node = GetNode()->GetParentNode(); node != nullptr; node = node->GetParentNode()) {
            blSceneObject* ancestor = node->GetObject();
            for (u32 i = 0; i < ancestor->m_registeredParentCount; i++) {
                if (ancestor->m_registeredParents[i]->GetUniqueID() == worldId)
                    relation = 3;
            }
        }
    }
    switch (relation) {
    case 0:
        position = GetPosition();
        position.x = position.x - origin.x;
        position.y = position.y - origin.y;
        break;
    case 1:
        position = GetPosition();
        break;
    case 2: {
        blHashTable<blSceneObject*, 4>* replacements =
            blRenderManager::Instance()->GetBl2DSpriteReplacementTable(worldId);
        if (replacements == nullptr)
            break;
        u32 key = 0;
        blSceneObject** item = nullptr;
        while (replacements->IterationHasNext(item)) {
            item = replacements->IterationNext(item, &key);
            if (*item != this)
                continue;
            int subRender = m_subRender;
            m_subRender = 0;
            bl2DScene* scene = world->GetBl2DInfo()->pScene;
            bl2DSceneFrame* frame = Bl2DScene_GetNodeFrameByName(scene, key, nullptr, 0);
            // the original returns here without restoring the sub render flag.
            if (frame == nullptr)
                return GetPosition();
            position.x = frame->transform.tx;
            position.y = frame->transform.ty;
            if (parallax != 0)
                position.x = Bl2DScene_CalcParallaxPos(scene, position.x, frame->unknown2C);
            blVec2 own = GetPosition();
            position.x = position.x + own.x * scale.x;
            position.y = position.y + own.y * scale.y;
            position.x = (position.x - origin.x) / scale.x;
            position.y = (position.y - origin.y) / scale.y;
            m_subRender = subRender;
            break;
        }
        break;
    }
    case 3:
        position = GetPosition();
        position.x = (position.x - origin.x) / scale.x;
        position.y = (position.y - origin.y) / scale.y;
        break;
    }
    return position;
}

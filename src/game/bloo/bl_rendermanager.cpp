#include <set> // PROBE
#include <unistd.h> // PROBE
#include <cstdio> // PROBE
#include "bl_rendermanager.h"

#include "bl_batch2dloader.h"
#include "bl_material.h"
#include "bl_particleemitter.h"
#include "bl_colour.h"
#include "bl_2dscene.h"
#include "bl_graphics.h"
#include "bl_scenenode.h"
#include "bl_networkmanager.h"
#include "bl_eventmanager.h"
#include "bl_app.h"
#include "bl_buffermanager.h"
#include "bl_fontrenderer.h"
#include "bl_func.h"
#include "bl_objectmanager.h"
#include "bl_resourcemgr.h"
#include "bl_sceneobject.h"
#include "bl_spriterenderer.h"
#include "bl_text_manager.h"
#include "bl_textureatlas.h"

#include <cstring>

// 000e65e8: renderers, the resource tables and 128 spare sprite replacement tables.
blRenderManager::blRenderManager()
{
    m_pMaterials = nullptr;
    m_pAtlases = nullptr;
    m_pFonts = nullptr;
    m_pTextManagers = nullptr;
    m_batchCount = 0;
    m_pSpriteReplacements = nullptr;
    m_processingDown = 0;
    m_processingMove = 0;
    m_processingUp = 0;
    m_3078 = 0;
    m_307c = 0;
    m_fps = 0.0f;
    m_clearColour = 0xffffffff;
    blSceneObject::ConstructSceneCache();
    m_pSpriteRenderer = BlSpriteRenderer_Create(0x80, 0, BlGetDeviceType() == 1);
    m_pFontRenderer = static_cast<blFontRenderer*>(BlFontRenderer_Create(0x1000));
    m_pMaterials = new blHashTable<blMaterial*, 4>(0x20);
    m_pAtlases = new blHashTable<blTextureAtlas*, 4>(0x20);
    m_pFonts = new blHashTable<const blTTFont*, 4>(0x20);
    m_pTextManagers = new blHashTable<void*, 4>(0x20);
    m_pSpriteReplacements = new blHashTable<blHashTable<blSceneObject*, 4>*, 4>(0x80);
    while (!m_freeReplacementTables.IsFull())
        m_freeReplacementTables.Push(new blHashTable<blSceneObject*, 4>(0x60));
    for (u32 i = 1; i < 4; i++) {
        m_levels[i] = static_cast<SRenderLevelData*>(operator new(sizeof(SRenderLevelData)));
        memset(m_levels[i], 0, sizeof(SRenderLevelData));
    }
    for (u32 i = 1; i < 4; i++) {
        m_subLevels[i] = static_cast<SRenderLevelData*>(operator new(sizeof(SRenderLevelData)));
        memset(m_subLevels[i], 0, sizeof(SRenderLevelData));
    }
    m_processingDown = 0;
    m_processingMove = 0;
    m_processingUp = 0;
    m_clearColour = BlColour_FromRGBA(0, 0, 0, 0xff);
    m_307c = 0;
}

// 000c3d10
void* blRenderManager::GetSpriteRenderer()
{
    return m_pSpriteRenderer;
}

// 000cb6b0
void blRenderManager::ProcessTouchDown()
{
    m_processingDown = 1;
}

// 000cb6c4
void blRenderManager::ProcessTouchMove()
{
    m_processingMove = 1;
}

// 000cb6d8
void blRenderManager::ProcessTouchUp()
{
    m_processingUp = 1;
}

// 000cb6ec
int blRenderManager::IsProcessingDown()
{
    return m_processingDown;
}

// 000cb700
int blRenderManager::IsProcessingMove()
{
    return m_processingMove;
}

// 000cb714
int blRenderManager::IsProcessingUp()
{
    return m_processingUp;
}

// 000e7320
void blRenderManager::ResetLevel(SRenderLevelData* level)
{
    if (level == nullptr)
        return;
    level->bl2DCount = 0;
    level->fontCount = 0;
    level->spriteCount = 0;
    level->emitterCount = 0;
}

// 000e7358
void blRenderManager::ResetFontIconSource(u32 atlas, u32 material)
{
    blTextureAtlas* iconAtlas = blSingleton<blRenderManager>::Instance()->GetTextureAtlas(atlas);
    BlFontRenderer_ResetIconSource(m_pFontRenderer, iconAtlas, GetMaterial(material));
}

// 000e73a0
void* blRenderManager::GetTextManager(u32 font)
{
    void** manager = m_pTextManagers->GetItem(font);
    if (manager == nullptr)
        return nullptr;
    return *manager;
}

// 000e9afc
void blRenderManager::LoadMaterial(const char* name)
{
    blMaterial* material = BlResourceMgr_LoadMaterialInt(name, nullptr, nullptr, __FILE__, __LINE__);
    m_pMaterials->SetItem(BlHash(name), material);
}

// 000e9b48: the atlas's sprites go in the persistent buffer named after it.
void blRenderManager::LoadTextureAtlas(const char* name)
{
    blBufferManager::SPersistentBuffer* persistent =
        blSingleton<blBufferManager>::Instance()->GetPersistentBuffer(BlHash(name));
    blStaticBuffer* primary = blSingleton<blBufferManager>::Instance()->GetPrimaryLoadBuffer();
    blStaticBuffer* secondary = blSingleton<blBufferManager>::Instance()->GetSecondaryLoadBuffer();
    blTextureAtlas* atlas = BlResourceMgr_LoadTextureAtlasInt(name, primary, secondary, &persistent->buffer,
        __FILE__, __LINE__);
    m_pAtlases->SetItem(BlHash(name), atlas);
    blSingleton<blBufferManager>::Instance()->SanityCheck();
}

// 000e9be4: the font and a text manager for it, once.
void blRenderManager::LoadFont(const char* name, u32 charCapacity, u32 stateCapacity)
{
    u32 hash = BlHash(name);
    if (m_pFonts->ItemExists(hash))
        return;
    const blTTFont* font = BlResourceMgr_LoadTTFontInt(name, nullptr, nullptr, nullptr, __FILE__, __LINE__);
    m_pFonts->SetItem(hash, font);
    void* manager = BlTextManager_Create2(charCapacity, stateCapacity, GetFontRenderer(), font, __FILE__, __LINE__);
    BlTextManager_Reset(manager);
    m_pTextManagers->SetItem(hash, manager);
}

// 000e9d7c: the persistent buffer of that id is looked up but not used, as in the original.
void blRenderManager::CreateTextureAtlas(u32 id, blUIntPoint2 dims, blPixelFormat format, u32 capacity)
{
    blTextureAtlas* atlas = GetTextureAtlas(id);
    if (atlas != nullptr)
        return;
    blSingleton<blBufferManager>::Instance()->GetPersistentBuffer(id);
    atlas = BlResourceMgr_CreateDynamicTextureAtlasInt(dims, format, capacity, nullptr, __FILE__, __LINE__);
    m_pAtlases->SetItem(id, atlas);
}

// 000e9df4
void blRenderManager::DestroyTextureAtlas(u32 id)
{
    blTextureAtlas* atlas = GetTextureAtlas(id);
    m_pAtlases->RemoveItem(id);
    BlResourceMgr_UnloadTextureAtlas(atlas);
    blSingleton<blBufferManager>::Instance()->ReleaseBuffer(id);
}

// 000ea14c
blMaterial* blRenderManager::GetMaterial(u32 id)
{
    return *m_pMaterials->GetItem(id);
}

// 000ea170
blTextureAtlas* blRenderManager::GetTextureAtlas(u32 id)
{
    if (!m_pAtlases->ItemExists(id))
        return nullptr;
    return *m_pAtlases->GetItem(id);
}

// 000ea1b8
const blTTFont* blRenderManager::GetFont(u32 id)
{
    return *m_pFonts->GetItem(id);
}

// 000ea974
f32 blRenderManager::GetFPS()
{
    return m_fps;
}

// 000ea988
void blRenderManager::SetFPS(f32 fps)
{
    m_fps = fps;
}

// 0025afb8
void blRenderManager::SetClearColour(u32 colour)
{
    m_clearColour = colour;
}

// 000e9ea8: loads a sprite file into the atlas (or the batch loader's atlas) unless it is there already.
blErrorCode blRenderManager::LoadSpriteIntoAtlas(const char* name, blPixelFormat format, u32 atlas,
    blStaticBuffer* buffer, u32 id)
{
    static const blUIntPoint2 kNoPadding = {0, 0}; // 0038380c
    blTextureAtlas* textureAtlas = GetTextureAtlas(atlas);
    if (textureAtlas == nullptr) {
        textureAtlas = BlBatch2DLoader_GetTextureAtlas(GetBatchLoaderByID(atlas));
        if (textureAtlas == nullptr)
            return kBlErrorBadOperation;
    }
    if (BlTextureAtlas_HasSpriteByName(textureAtlas, BlHash(name)))
        return kBlErrorSuccess;
    blLoadedSprite* loaded = BlResourceMgr_LoadSpriteInt(name, format, buffer, __FILE__, 0x5cc);
    if (loaded == nullptr)
        return kBlErrorUnknown;
    blUIntPoint2 size = {loaded->width, loaded->height};
    blSprite sprite;
    memcpy(&sprite, &loaded->sprite, sizeof(blSprite));
    sprite.id = id != 0 ? id : BlHash(name);
    if (BlTextureAtlas_AddSprite(textureAtlas, sprite, size, loaded->pPixels, 0.0f, 1, 0, kNoPadding) == nullptr) {
        BlResourceMgr_UnloadSprite(loaded);
        return kBlErrorOutOfSpace;
    }
    BlResourceMgr_UnloadSprite(loaded);
    return kBlErrorSuccess;
}

// 000ea1e0: the replacement object for a sprite of a 2d scene object.
blSceneObject* blRenderManager::GetBl2DSpriteSceneObject(u32 parent, u32 sprite)
{
    if (m_pSpriteReplacements->ItemExists(parent)) {
        blHashTable<blSceneObject*, 4>* replacements = *m_pSpriteReplacements->GetItem(parent);
        if (replacements->ItemExists(sprite))
            return *replacements->GetItem(sprite);
    }
    return nullptr;
}

// 000ea254
blHashTable<blSceneObject*, 4>* blRenderManager::GetBl2DSpriteReplacementTable(u32 parent)
{
    if (!m_pSpriteReplacements->ItemExists(parent))
        return nullptr;
    return *m_pSpriteReplacements->GetItem(parent);
}

// 000ea544: each sprite once.
void blRenderManager::PushBl2DSpriteUnderTouch(u32 sprite)
{
    for (u32 i = 0;; i++) {
        if (i >= m_3078)
            m_spritesUnderTouch[m_3078++] = sprite;
        if (m_spritesUnderTouch[i] == sprite)
            break;
    }
}

// 000e6df4: updates each visible object and files it in its render level by style, children after parents.
void blRenderManager::BatchRenderables(blSceneObject* object)
{
    object->Update();
    if (object->IsVisible(0) == 0)
        return;
    SRenderLevelData* level = m_levels[object->GetRenderDepth()];
    switch (object->GetRenderStyle()) {
    case 1:
        level->fonts[level->fontCount++] = object;
        break;
    case 2:
        level->bl2Ds[level->bl2DCount++] = object;
        break;
    case 3:
    case 4:
    case 5:
        level->sprites[level->spriteCount++] = object;
        break;
    case 6:
        level->emitters[level->emitterCount++] = object;
        break;
    }
    for (blSceneNode* child = object->GetNode()->GetFirstChild(); child != nullptr; child = child->GetNextSibling())
        BatchRenderables(child->GetObject());
}

// files an object in a render level by style.
static void L_FileByStyle(blRenderManager::SRenderLevelData* level, blSceneObject* object)
{
    switch (object->GetRenderStyle()) {
    case 1:
        level->fonts[level->fontCount++] = object;
        break;
    case 2:
        level->bl2Ds[level->bl2DCount++] = object;
        break;
    case 3:
    case 4:
    case 5:
        level->sprites[level->spriteCount++] = object;
        break;
    case 6:
        level->emitters[level->emitterCount++] = object;
        break;
    }
}

// 000e6fa4: objects forced to the main renderer go in the main levels, the rest in the sub levels.
void blRenderManager::BatchSubRenderables(blSceneObject* object)
{
    if (object->IsVisible(0) == 0)
        return;
    SRenderLevelData* level;
    if (object->IsForcedToMainRenderer() != 0)
        level = m_levels[object->GetRenderDepth()];
    else
        level = m_subLevels[object->GetRenderDepth()];
    L_FileByStyle(level, object);
    for (blSceneNode* child = object->GetNode()->GetFirstChild(); child != nullptr; child = child->GetNextSibling())
        BatchSubRenderables(child->GetObject());
}

// 000e7184: one object (not its children) into the main levels.
void blRenderManager::PushToMainRender(blSceneObject* object, blMat2x3 transform)
{
    object->SetTransform(transform);
    if (object->IsVisible(0) == 0)
        return;
    L_FileByStyle(m_levels[object->GetRenderDepth()], object);
}

// 000e76ec: draws an object's children with a transform and fade of their own.
void blRenderManager::SubRender(blSceneObject* object, blMat2x3 transform, f32 fade)
{
    ResetLevel(m_subLevels[1]);
    ResetLevel(m_subLevels[2]);
    ResetLevel(m_subLevels[3]);
    for (blSceneNode* child = object->GetNode()->GetFirstChild(); child != nullptr; child = child->GetNextSibling()) {
        blSceneObject* childObject = child->GetObject();
        childObject->SetSubTransform(transform);
        childObject->SetSubFade(fade);
        BatchSubRenderables(childObject);
    }
    RenderLevel(m_subLevels[1]);
    RenderLevel(m_subLevels[2]);
    RenderLevel(m_subLevels[3]);
}

// 000e7840
void blRenderManager::RenderLevel(SRenderLevelData* level)
{
    if (level == nullptr)
        return;
    RenderEmitters(&level->emitters, level->emitterCount);
    RenderBl2Ds(&level->bl2Ds, level->bl2DCount);
    RenderSprites(&level->sprites, level->spriteCount);
    RenderFonts(&level->fonts, level->fontCount);
}

// 000e73d4: a frame. touches flagged for processing are cleared once drawn; while a touch moves, the sprites under
// it that were not under it last frame get 0x1f7 and the ones it left get 0x1f8.
void blRenderManager::Render()
{
    BlGraphics_ClearScreen(m_clearColour);
    ResetLevel(m_levels[1]);
    ResetLevel(m_levels[2]);
    ResetLevel(m_levels[3]);
    if (blNetworkManager::Instance()->ShouldPreventAppUpdate() != 0)
        return;
    BatchRenderables(IGame::GetGrandParent());
    int down = m_processingDown;
    int move = m_processingMove;
    int up = m_processingUp;
    m_3078 = 0;
    RenderLevel(m_levels[1]);
    RenderLevel(m_levels[2]);
    RenderLevel(m_levels[3]);
    if (down != 0)
        m_processingDown = 0;
    if (move != 0)
        m_processingMove = 0;
    if (up != 0)
        m_processingUp = 0;
    if (move != 0) {
        blSceneObject* target = blEventManager::Instance()->GetActiveDownTarget();
        if (target != nullptr) {
            for (u32 i = 0; i < m_3078; i++) {
                u32 sprite = m_spritesUnderTouch[i];
                bool wasUnder = false;
                for (u32 j = 0; j < m_307c; j++) {
                    if (m_lastSpritesUnderTouch[j] == sprite) {
                        wasUnder = true;
                        m_lastSpritesUnderTouch.RemoveAt(j);
                        m_307c--;
                        break;
                    }
                }
                if (!wasUnder) {
                    bl2dSceneSpriteEvent event(0x1f7, target, sprite, {0.0f, 0.0f});
                    target->RaiseEvent(&event);
                }
            }
            for (u32 i = 0; i < m_307c; i++) {
                bl2dSceneSpriteEvent event(0x1f8, target, m_lastSpritesUnderTouch[i], {0.0f, 0.0f});
                target->RaiseEvent(&event);
            }
            m_307c = m_3078;
            memcpy(&m_lastSpritesUnderTouch, &m_spritesUnderTouch, 0x80);
        }
    }
    blRenderManagerEvent event(0x5dc, 0);
    RaiseEvent(&event);
}

// the user data of a 2d scene render: the manager and the scene object being drawn.
struct SBl2DRenderData {
    blRenderManager* pManager;
    blSceneObject* pObject;
};

// 003ff8bc, set by the static init 000ed178 (_INIT_8).
static u32 s_performanceSprite = BlHash("performance");

// 000e78c0: called for each sprite a 2d scene draws. the scene's own callback goes first. a sprite with a scene
// object registered in its place draws that object there instead (text, a nested 2d scene, a sprite, three or nine
// patch, or particles), takes the touches for that rect and sub renders its children; it returns 2 for that, 1 to
// draw the plain sprite and 0 to skip it. the "performance" sprite is hidden on devices 0, 1, 4 and 6.
static u32 L_RenderingBl2DCb(void* userData, const bl2DScene* scene, void* renderer, blMaterial* material,
    const bl2DSceneFrame& frame, const blSprite& sprite, f32 fade, f32 alpha)
{
    blMaterial* sceneMaterial = material;
    blTextureAtlas* sceneAtlas = scene->pAtlases[0];
    blTextureFilter minFilter = kBlTextureFilterLinear;
    blTextureFilter magFilter = kBlTextureFilterLinear;
    if (sprite.id == s_performanceSprite) {
        u32 device = BlGetDeviceType();
        if (device <= 6 && ((1u << device) & 0x53) != 0)
            return 0;
    }
    SBl2DRenderData* data = static_cast<SBl2DRenderData*>(userData);
    blRenderManager* manager = data->pManager;
    blSceneObject* object = data->pObject;
    if (object->GetBl2DInfo()->renderCallback != nullptr) {
        u32 result = object->GetBl2DInfo()->renderCallback(userData, scene, renderer, material, frame, sprite, fade,
            alpha);
        if (result != 1)
            return result;
    }
    blSceneObject* replacement = blRenderManager::Instance()->GetBl2DSpriteSceneObject(object->GetUniqueID(),
        sprite.id);
    if (replacement != nullptr && replacement->IsVisible(0) == 0)
        return 0;

    blMat2x3 transform = frame.transform;
    f32 scaleX = BlVec2_Length(*reinterpret_cast<const blVec2*>(&transform.a));
    f32 scaleY = BlVec2_Length(*reinterpret_cast<const blVec2*>(&transform.c));
    f32 width = sprite.size.x;
    f32 height = sprite.size.y;
    u32 constraints = 0;
    blMat2x3 own;
    blMat2x3 rootOwn;
    if (replacement == nullptr) {
        if (frame.transform.a < 0.0f)
            width = -width;
        if (frame.transform.d < 0.0f)
            height = -height;
        transform.tx = transform.tx + width * scaleX / 2.0f;
        transform.ty = transform.ty + height * scaleY / 2.0f;
    } else {
        own = replacement->blGameObject::GetTransform();
        scaleX = scaleX * BlVec2_Length(*reinterpret_cast<const blVec2*>(&own.a));
        scaleY = scaleY * BlVec2_Length(*reinterpret_cast<const blVec2*>(&own.c));
        // the transform without its position, for a replacement that keeps to its root.
        memcpy(&rootOwn, &own, 0x18);
        rootOwn.tx = 0.0f;
        rootOwn.ty = 0.0f;
        constraints = replacement->GetContaints(object->GetUniqueID());
        if ((constraints & 2) != 0)
            return 0;
        if ((constraints & 4) != 0) {
            transform.a = object->GetScaleX();
            transform.d = object->GetScaleY();
        }
        if (replacement->GetRenderStyle() == 1) {
            width = width * scaleX;
            height = height * scaleY;
            if (BlGetDeviceType() == 7) {
                replacement->SetWidth(width + width);
                replacement->SetHeight(height + height);
            } else {
                replacement->SetWidth(width);
                replacement->SetHeight(height);
            }
            width = width / 2.0f;
            height = height / 2.0f;
            if (transform.a < 0.0f)
                width = -width;
            if (transform.d < 0.0f)
                height = -height;
            transform.tx = transform.tx + width;
            transform.ty = transform.ty + height;
            if (BlGetDeviceType() == 7) {
                blVec2 position = blVec2{transform.tx, transform.ty} * 2.0f;
                transform.tx = position.x;
                transform.ty = position.y;
            }
        } else {
            own.tx = own.tx + width / 2.0f;
            own.ty = own.ty + height / 2.0f;
            if ((constraints & 1) != 0) {
                rootOwn.tx = rootOwn.tx + width / 2.0f;
                rootOwn.ty = rootOwn.ty + height / 2.0f;
            }
            width = replacement->GetRealWidth();
            height = replacement->GetRealHeight();
            if (BlGetDeviceType() == 7 && replacement->GetRenderStyle() == 3) {
                own.a = own.a * 0.5f;
                own.d = own.d * 0.5f;
            }
            if (own.a < 0.0f)
                width = -width;
            if (own.d < 0.0f && transform.d > 0.0f)
                height = -height;
        }
        if (replacement->GetRenderStyle() == 2 || replacement->GetRenderStyle() == 3) {
            own.tx = own.tx - width / 2.0f;
            own.ty = own.ty - height / 2.0f;
            if ((constraints & 1) != 0) {
                rootOwn.tx = rootOwn.tx - width / 2.0f;
                rootOwn.ty = rootOwn.ty - height / 2.0f;
            }
        }
        if ((constraints & 1) != 0)
            memcpy(&own, &rootOwn, 0x18);
        transform = transform * own;
    }
    transform.tx = Bl2DScene_CalcParallaxPos(scene, transform.tx, frame.unknown2C);
    blRect rect = {{-width / 2.0f, -height / 2.0f}, {width / 2.0f, height / 2.0f}};
    if (replacement != nullptr) {
        blVec2 offset = {0.0f, 0.0f};
        blVec2 adjustment = replacement->GetBoundsAdjustment();
        if (replacement->GetRenderStyle() == 2) {
            offset.x = static_cast<f32>((static_cast<f64>(BlAbs(width)) + adjustment.x) * scaleX / 2.0);
            offset.y = static_cast<f32>((static_cast<f64>(BlAbs(height)) + adjustment.y) * scaleY / 2.0);
        }
        if (replacement->GetRenderStyle() == 3) {
            offset.x = static_cast<f32>((static_cast<f64>(BlAbs(width)) + adjustment.x) * scaleX / 2.0);
            offset.y = static_cast<f32>((static_cast<f64>(BlAbs(height)) + adjustment.y) * scaleY / 2.0);
        }
        rect = BlRect_Move(rect, offset);
        rect.min.x = rect.min.x - adjustment.x;
        rect.max.x = rect.max.x + adjustment.x;
        rect.min.y = rect.min.y - adjustment.y;
        rect.max.y = rect.max.y + adjustment.y;
    }
    rect = blRect_CalcBoundingRect(rect, transform);
    if (replacement != nullptr)
        rect = BlRect_Move(rect, replacement->GetBoundsOffset());

    int check = 1;
    blSceneObject* downTarget = blEventManager::Instance()->GetActiveDownTarget();
    blSceneObject* upTarget = blEventManager::Instance()->GetActiveUpTarget();
    if (replacement != nullptr && replacement->GetTouchable() == 0 && constraints == 0)
        check = 0;
    if (downTarget == nullptr)
        check = 0;
    blEventManager::Instance()->RenderManager_TouchDownCheck(downTarget, object, replacement, scene, sprite, check,
        rect);
    if (upTarget == nullptr)
        check = 0;
    blEventManager::Instance()->RenderManager_TouchUpCheck(upTarget, object, replacement, scene, sprite, check,
        rect);
    if (replacement == nullptr)
        return 1;

    replacement->SetFinalPosition(rect.min);
    u32 colour = replacement->GetColour();
    f32 frameAlpha = static_cast<f32>(BlColour_GetA(frame.colour)) / 255.0f;
    f32 finalAlpha = replacement->GetAlpha() * alpha * frameAlpha * 255.0f;
    f32 finalFade = replacement->GetFade() + fade;
    BlColour_SetA(colour, static_cast<u32>(finalAlpha));
    colour = BlColour_Fade(colour, finalFade);
    if (replacement->IsClipping() != 0) {
        BlSpriteRenderer_Flush(renderer);
        manager->PushToClippingStack(replacement);
    }
    blVec2 position = {transform.tx, transform.ty};
    switch (replacement->GetRenderStyle()) {
    case 1: {
        // text, coloured by the frame unless the object has its own colour.
        u32 objectColour = replacement->GetColour();
        bool frameWhite = BlColour_NoAlphaEqu(frame.colour, 0xffffffff, 0);
        bool objectWhite = BlColour_NoAlphaEqu(objectColour, 0xffffffff, 0);
        if (frame.colour == objectColour)
            colour = BlColour_Fade(objectColour, fade);
        else if (objectWhite && frameWhite)
            colour = BlColour_Fade(frame.colour, fade);
        else if (objectWhite && !frameWhite)
            colour = BlColour_Fade(frame.colour, fade);
        else if (!objectWhite && frameWhite)
            colour = BlColour_Fade(objectColour, fade);
        BlColour_SetA(colour, static_cast<u32>(finalAlpha));
        const blTTFont* font = manager->GetFont(replacement->GetFontName());
        blMaterial* fontMaterial = manager->GetMaterial(replacement->GetFontMaterial());
        BlSpriteRenderer_End(renderer);
        BlFontRenderer_Begin(manager->GetFontRenderer(), fontMaterial, font);
        blMat2x3 textTransform = replacement->blGameObject::GetTransform();
        f32 textWidth = replacement->GetWidth();
        u32 align = replacement->GetTextAlign();
        u32 anchor = replacement->GetAnchor();
        if (BlGetDeviceType() == 7) {
            textTransform.a = textTransform.a * 0.5f;
            textTransform.d = textTransform.d * 0.5f;
        }
        if (align == 0 && anchor == 4) {
            // both device branches are the same.
            if (BlGetDeviceType() == 7)
                position.x = position.x - textWidth * 0.5f;
            else
                position.x = position.x - textWidth * 0.5f;
            anchor = 3;
        } else if (align == 1 && anchor == 4) {
            position.x = static_cast<f32>(position.x + textWidth * 0.5);
            anchor = 5;
        }
        blVec2 scale = {replacement->GetScaleX() * object->GetScaleX(),
            replacement->GetScaleY() * object->GetScaleY()};
        if (replacement->GetFontInfo()->unknownC != 0) {
            u32 lines = BlTextManager_GetNumLines(manager->GetFontRenderer(), manager->GetSpriteRenderer(), font,
                replacement->GetText(), position, static_cast<bl2DAnchor>(anchor), textWidth,
                static_cast<blTextAlign>(align), nullptr, textTransform, scale);
            if (replacement->GetFontInfo()->unknownC < lines) {
                scale.x = scale.x / (static_cast<f32>(lines - replacement->GetFontInfo()->unknownC) * 1.5f);
                scale.y = scale.y / (static_cast<f32>(lines - replacement->GetFontInfo()->unknownC) * 1.5f);
            }
        }
        BlTextManager_WriteImmediate(manager->GetFontRenderer(), manager->GetSpriteRenderer(), font,
            replacement->GetText(), position, static_cast<bl2DAnchor>(anchor), textWidth,
            static_cast<blTextAlign>(align), colour, colour, colour,
            BlColour_Fade(replacement->GetIconColour(), fade), nullptr, textTransform, scale);
        BlFontRenderer_End(manager->GetFontRenderer());
        BlSpriteRenderer_Begin(renderer, fontMaterial);
        break;
    }
    case 2: {
        if (replacement->IsForcedToMainRenderer() != 0) {
            manager->PushToMainRender(replacement, frame.transform);
            break;
        }
        BlSpriteRenderer_End(manager->GetSpriteRenderer());
        blSceneObject::SBl2DInfo* info = replacement->GetBl2DInfo();
        replacement->UpdateAnimation(transform);
        blRenderManager::Instance()->ColourBl2DScene(replacement, info);
        SBl2DRenderData nested = {blRenderManager::Instance(), replacement};
        Bl2DScene_Render(info->pScene, manager->GetSpriteRenderer(), manager->GetMaterial(info->unknown4),
            finalFade, replacement->GetAlpha() * frameAlpha * object->GetAlpha(), L_RenderingBl2DCb, &nested);
        BlSpriteRenderer_Begin(manager->GetSpriteRenderer(), material);
        break;
    }
    case 3:
    case 4:
    case 5: {
        blMaterial* spriteMaterial = nullptr;
        blTextureAtlas* atlas = nullptr;
        switch (replacement->GetRenderStyle()) {
        case 3: {
            blSceneObject::SSpriteInfo* info = replacement->GetSpriteInfo();
            atlas = manager->GetTextureAtlas(info->atlas);
            spriteMaterial = manager->GetMaterial(info->material);
            if (atlas == nullptr)
                atlas = BlBatch2DLoader_GetTextureAtlas(manager->GetBatchLoaderByID(info->atlas));
            break;
        }
        case 4: {
            blSceneObject::SThreePatchInfo* info = replacement->GetThreePatchInfo();
            atlas = manager->GetTextureAtlas(info->atlas);
            spriteMaterial = manager->GetMaterial(info->material);
            break;
        }
        case 5: {
            blSceneObject::SNinePatchInfo* info = replacement->GetNinePatchInfo();
            atlas = manager->GetTextureAtlas(info->atlas);
            spriteMaterial = manager->GetMaterial(info->material);
            break;
        }
        }
        bool changed = sceneAtlas != atlas || sceneMaterial != spriteMaterial;
        if (changed) {
            BlSpriteRenderer_End(manager->GetSpriteRenderer());
            BlSpriteRenderer_Begin(renderer, spriteMaterial);
        }
        if (atlas != nullptr && atlas->pTexture != nullptr) {
            if (replacement->GetRenderStyle() == 4 || replacement->GetRenderStyle() == 5)
                BlMaterial_SetTexture(spriteMaterial, 0, atlas->pTexture, kBlTextureFilterNearest,
                    kBlTextureFilterNearest);
            else
                BlMaterial_SetTexture(spriteMaterial, 0, atlas->pTexture, kBlTextureFilterLinear,
                    kBlTextureFilterLinear);
        }
        switch (replacement->GetRenderStyle()) {
        case 3:
            BlSpriteRenderer_AddSprite(renderer, *replacement->GetSpriteInfo()->pSprite, transform, colour, nullptr,
                static_cast<blBlendMode>(4));
            break;
        case 4: {
            f32 scale = BlGetDeviceType() == 7 ? 0.5f : 1.0f;
            BlSpriteRenderer_DrawThreePatch(renderer, replacement->GetThreePatchInfo()->sprites, position,
                static_cast<bl2DAnchor>(replacement->GetAnchor()), replacement->GetWidth() * scaleX, colour, scale);
            break;
        }
        case 5: {
            f32 scale = BlGetDeviceType() == 7 ? 0.5f : 1.0f;
            BlSpriteRenderer_DrawNinePatch(renderer, replacement->GetNinePatchInfo()->sprites, rect, colour, scale);
            break;
        }
        }
        if (changed) {
            BlSpriteRenderer_End(renderer);
            BlSpriteRenderer_Begin(manager->GetSpriteRenderer(), sceneMaterial);
            BlMaterial_SetTexture(sceneMaterial, 0, sceneAtlas->pTexture, minFilter, magFilter);
        }
        break;
    }
    case 6: {
        BlSpriteRenderer_End(renderer);
        void* emitter = static_cast<blSceneObject::SParticleEmitterInfo*>(replacement->GetParticleEmitterInfo())
                            ->pEmitter;
        BlParticleEmitter_Move(emitter, position);
        BlParticleEmitter_Render(static_cast<blSceneObject::SParticleEmitterInfo*>(
                                     replacement->GetParticleEmitterInfo())->pEmitter,
            renderer);
        BlSpriteRenderer_Begin(renderer, material);
        break;
    }
    default:
        break;
    }
    if (replacement->IsForcedToMainRenderer() == 0)
        replacement->SetRenderDepth(static_cast<blSceneObject::ERenderDepth_Level>(object->GetRenderDepth()));
    if (replacement->GetNode()->GetFirstChild() != nullptr) {
        BlSpriteRenderer_End(renderer);
        blMat2x3 child = frame.transform * replacement->blGameObject::GetTransform();
        if ((constraints & 4) != 0) {
            blMat2x3 parent = frame.transform;
            parent.a = object->GetScaleX();
            parent.d = object->GetScaleY();
            child = parent * replacement->blGameObject::GetTransform();
        }
        child.tx = Bl2DScene_CalcParallaxPos(scene, child.tx, frame.unknown2C);
        manager->SubRender(replacement, child, replacement->GetFade() + object->GetFade());
        BlSpriteRenderer_Begin(renderer, material);
    }
    if (replacement->IsClipping() != 0)
        manager->RemoveFromClippingStack(replacement);
    return 2;
}

// PROBE dump of the drawn object's info, called from the segv handler
void* g_probeObject;
void* g_probeInfo;
void ProbeDumpInfo()
{
    blSceneObject::SBl2DInfo* info = static_cast<blSceneObject::SBl2DInfo*>(g_probeInfo);
    blSceneObject* object = static_cast<blSceneObject*>(g_probeObject);
    if (info == nullptr || object == nullptr)
        return;
    char line[256];
    int n = snprintf(line, sizeof(line), "PROBE info name '%.63s' style %u id %08x visuals %u anim %u frame %u\n",
        info->name, object->m_renderStyle, object->GetUniqueID(), info->visualCount, info->animation, info->frame);
    write(2, line, n);
    const u8* bytes = reinterpret_cast<const u8*>(info) - 0x40;
    for (int row = 0; row < 8; row++) {
        n = snprintf(line, sizeof(line), "PROBE mem %+04x:", row * 16 - 0x40);
        for (int k = 0; k < 16; k++)
            n += snprintf(line + n, sizeof(line) - n, " %02x", bytes[row * 16 + k]);
        line[n++] = '\n';
        write(2, line, n);
    }
}

// 000e8dd8: places each 2d scene at its transform (centred, flips kept, rounded), animates, colours and sizes
// it, then draws it inside its clipping rect. a child constrained with bit 2 by its parent is skipped.
void blRenderManager::RenderBl2Ds(blGuardedArray<blSceneObject*, 96>* objects, u32 count)
{
    for (u32 i = 0; i < count; i++) {
        blSceneObject* object = (*objects)[i];
        blSceneObject::SBl2DInfo* info = object->GetBl2DInfo();
        { // PROBE
            extern std::set<void*>& ProbeLiveInfos();
            if (ProbeLiveInfos().count(info) == 0) {
                static int probeCount;
                if (probeCount++ < 20)
                    fprintf(stderr, "PROBE dead info obj %p info %p style %u id %08x res %s scene %p\n", (void*)object, (void*)info,
                        object->m_renderStyle, object->GetUniqueID(), object->GetResourceName() ? object->GetResourceName() : "-",
                        info ? (void*)info->pScene : nullptr);
                continue;
            }
        }
        blSceneNode* parent = object->GetNode()->GetParentNode();
        if (parent != nullptr && (object->GetContaints(parent->GetObject()->GetUniqueID()) & 2) != 0)
            continue;
        blMat2x3 transform = object->GetTransform();
        f32 width = object->GetRealWidth() * object->GetScaleX();
        f32 height = object->GetRealHeight() * object->GetScaleY();
        if (transform.a < 0.0f)
            width = -width;
        if (transform.d < 0.0f)
            height = -height;
        transform.tx = transform.tx - width / 2.0f;
        transform.ty = transform.ty - height / 2.0f;
        transform.tx = static_cast<f32>(BlRound(transform.tx));
        transform.ty = static_cast<f32>(BlRound(transform.ty));
        g_probeObject = object; g_probeInfo = info; // PROBE
        object->UpdateAnimation(transform);
        object->SetFinalPosition({transform.tx, transform.ty});
        ColourBl2DScene(object, info);
        blVec2 size = {object->GetRealWidth(), object->GetRealHeight()};
        Bl2DScene_Resize(info->pScene, size);
        if (!m_clipStack.IsEmpty() && object->IsParent(m_clipStack.Top()) == 0) {
            BlGraphics_DisableScissorTest();
            m_clipStack.Pop();
        }
        SBl2DRenderData data = {this, object};
        if (object->IsClipping() != 0) {
            blRect clip = object->GetClippingRect();
            BlGraphics_EnableScissorTest(clip);
            m_clipStack.Push(object);
        }
        Bl2DScene_Render(info->pScene, m_pSpriteRenderer, GetMaterial(info->unknown4), object->GetFade(),
            object->GetAlpha(), L_RenderingBl2DCb, &data);
        if (object->IsClipping() != 0 && object->GetNode()->GetFirstChild() == nullptr && !m_clipStack.IsEmpty()) {
            BlGraphics_DisableScissorTest();
            m_clipStack.Pop();
        }
    }
}

// 000e9154
void blRenderManager::RenderEmitters(blGuardedArray<blSceneObject*, 32>* objects, u32 count)
{
    for (u32 i = 0; i < count; i++) {
        blSceneObject* object = (*objects)[i];
        BlParticleEmitter_Render(static_cast<blSceneObject::SParticleEmitterInfo*>(object->GetParticleEmitterInfo())
                                     ->pEmitter,
            m_pSpriteRenderer);
    }
}

// 000ea744: the object's colour on the whole scene, then the per sprite overrides.
void blRenderManager::ColourBl2DScene(blSceneObject* object, blSceneObject::SBl2DInfo* info)
{
    u32 colour = object->GetColour();
    Bl2DScene_ColourModulateSprites(info->pScene, colour, 0, object->GetSpriteColourExlusion());
    for (u32 i = 0; i < info->visualCount; i++) {
        blSceneObject::SSpriteVisualData& visual = info->visuals[i];
        u32 name = visual.name;
        if (visual.hidden != 0) {
            Bl2DScene_HideNodeByName(info->pScene, name);
            continue;
        }
        if (visual.coloured != 0) {
            u32 spriteColour = BlColour_Fade(BlColour_Modulate(visual.colour, colour), visual.fade);
            Bl2DScene_ColourModulateSprites(info->pScene, spriteColour, name, 0);
        }
        if (visual.faded != 0)
            Bl2DScene_AlphaFade(info->pScene, name, visual.alpha);
    }
}

// 000e91b0: sprites, three and nine patches, batched while the material and atlas stay the same (a nine patch
// always restarts the batch).
void blRenderManager::RenderSprites(blGuardedArray<blSceneObject*, 64>* objects, u32 count)
{
    blTextureAtlas* currentAtlas = nullptr;
    blMaterial* currentMaterial = nullptr;
    for (u32 i = 0; i < count; i++) {
        blMaterial* material = nullptr;
        blTextureAtlas* atlas = nullptr;
        blSceneObject* object = (*objects)[i];
        if (!m_clipStack.IsEmpty() && object->IsParent(m_clipStack.Top()) == 0) {
            BlGraphics_DisableScissorTest();
            m_clipStack.Pop();
        }
        if (object->IsClipping() != 0) {
            blRect clip = object->GetClippingRect();
            BlGraphics_EnableScissorTest(clip);
            m_clipStack.Push(object);
        }
        u32 style = object->GetRenderStyle();
        if (style == 4) {
            blSceneObject::SThreePatchInfo* info = object->GetThreePatchInfo();
            atlas = GetTextureAtlas(info->atlas);
            material = GetMaterial(info->material);
        } else if (style == 5) {
            blSceneObject::SNinePatchInfo* info = object->GetNinePatchInfo();
            atlas = GetTextureAtlas(info->atlas);
            material = GetMaterial(info->material);
        } else if (style == 3) {
            blSceneObject::SSpriteInfo* info = object->GetSpriteInfo();
            atlas = GetTextureAtlas(info->atlas);
            material = GetMaterial(info->material);
        }
        if (object->GetRenderStyle() == 5) {
            if (currentMaterial != nullptr)
                BlSpriteRenderer_End(m_pSpriteRenderer);
            BlSpriteRenderer_Begin(m_pSpriteRenderer, material);
            BlMaterial_SetTexture(material, 0, atlas->pTexture, kBlTextureFilterNearest, kBlTextureFilterNearest);
            currentAtlas = atlas;
            currentMaterial = material;
        }
        if (currentMaterial != material || currentAtlas != atlas) {
            if (currentMaterial != nullptr)
                BlSpriteRenderer_End(m_pSpriteRenderer);
            BlSpriteRenderer_Begin(m_pSpriteRenderer, material);
            if (atlas != nullptr && atlas->pTexture != nullptr) {
                if (object->GetRenderStyle() == 4 || object->GetRenderStyle() == 5)
                    BlMaterial_SetTexture(material, 0, atlas->pTexture, kBlTextureFilterNearest,
                        kBlTextureFilterNearest);
                else
                    BlMaterial_SetTexture(material, 0, atlas->pTexture, kBlTextureFilterLinear,
                        kBlTextureFilterLinear);
                currentAtlas = atlas;
            }
            currentMaterial = material;
        }
        u32 colour = object->GetColour();
        f32 alpha = object->GetAlpha() * 255.0f;
        BlColour_SetA(colour, static_cast<u32>(alpha));
        colour = BlColour_Fade(colour, object->GetFade());
        style = object->GetRenderStyle();
        if (style == 4) {
            f32 scale = BlGetDeviceType() == 7 ? 0.5f : 1.0f;
            BlSpriteRenderer_DrawThreePatch(m_pSpriteRenderer, object->GetThreePatchInfo()->sprites,
                object->GetPosition(), static_cast<bl2DAnchor>(object->GetAnchor()), object->GetWidth(), colour, scale);
        } else if (style == 5) {
            f32 scale = BlGetDeviceType() == 7 ? 0.5f : 1.0f;
            BlSpriteRenderer_DrawNinePatch(m_pSpriteRenderer, object->GetNinePatchInfo()->sprites, object->GetBounds(),
                colour, scale);
        } else if (style == 3) {
            blMat2x3 transform = object->GetTransform();
            if (BlGetDeviceType() == 7) {
                transform.a = transform.a * 0.5f;
                transform.d = transform.d * 0.5f;
            }
            object->SetFinalPosition({transform.tx, transform.ty});
            BlSpriteRenderer_AddSprite(m_pSpriteRenderer, *object->GetSpriteInfo()->pSprite, transform, colour, nullptr,
                kBlBlendModeAlpha);
        }
        if (object->IsClipping() != 0 && object->GetNode()->GetFirstChild() == nullptr) {
            BlGraphics_DisableScissorTest();
            m_clipStack.Pop();
        }
    }
    if (currentMaterial != nullptr)
        BlSpriteRenderer_End(m_pSpriteRenderer);
}

// 000e96c0: text objects, batched by font and material. a centred anchor with left or right alignment is moved
// to that edge; the shadow flag draws the text in black 2 right and 2 down first. a zero height object takes the
// drawn text's height.
void blRenderManager::RenderFonts(blGuardedArray<blSceneObject*, 32>* objects, u32 count)
{
    static const blVec2 kOrigin = {0.0f, 0.0f}; // 003837e0
    blMaterial* currentMaterial = nullptr;
    const blTTFont* currentFont = nullptr;
    for (u32 i = 0; i < count; i++) {
        blSceneObject* object = (*objects)[i];
        const blTTFont* font = GetFont(object->GetFontName());
        blMaterial* material = GetMaterial(object->GetFontMaterial());
        u32 colour = object->GetColour();
        f32 alpha = object->GetAlpha() * 255.0f;
        BlColour_SetA(colour, static_cast<u32>(alpha));
        colour = BlColour_Fade(colour, object->GetFade());
        if (currentMaterial != material || currentFont != font) {
            if (currentMaterial != nullptr)
                BlFontRenderer_End(m_pFontRenderer);
            BlFontRenderer_Begin(m_pFontRenderer, material, font);
            currentMaterial = material;
            currentFont = font;
        }
        blSceneNode* parent = object->GetNode()->GetParentNode();
        blMat2x3 transform = object->GetTransform();
        transform.d = BlAbs(transform.d);
        if (parent != nullptr) {
            u32 constraints = object->GetContaints(parent->GetObject()->GetUniqueID());
            if ((constraints & 4) != 0) {
                blMat2x3 own = object->blGameObject::GetTransform();
                transform.a = own.a;
                transform.b = own.b;
                own = object->blGameObject::GetTransform();
                transform.c = own.c;
                transform.d = own.d;
            }
        }
        f32 width = object->GetWidth();
        if (BlGetDeviceType() == 7) {
            transform.a = transform.a * 0.5f;
            transform.d = transform.d * 0.5f;
            width = width + width;
        }
        u32 anchor = object->GetAnchor();
        u32 align = object->GetTextAlign();
        if (align == 0 && anchor == 4) {
            if (BlGetDeviceType() == 7)
                transform.tx = transform.tx - width * 0.25f;
            else
                transform.tx = transform.tx - width * 0.5f;
            anchor = 3;
        } else if (align == 1 && anchor == 4) {
            transform.tx = transform.tx + width * 0.5f;
            anchor = 5;
        }
        if (object->GetFontInfo()->unknown18 != 0) {
            transform.tx = transform.tx + 2.0f;
            transform.ty = transform.ty - 2.0f;
            blVec2 scale = {1.0f, 1.0f};
            BlTextManager_WriteImmediate(m_pFontRenderer, m_pSpriteRenderer, font, object->GetText(),
                kOrigin, static_cast<bl2DAnchor>(anchor), width,
                static_cast<blTextAlign>(align), 0xff000000, 0xff000000, 0xff000000, 0xff000000, nullptr, transform,
                scale);
            transform.tx = transform.tx - 2.0f;
            transform.ty = transform.ty + 2.0f;
        }
        blVec2 scale = {1.0f, 1.0f};
        BlTextManager_WriteImmediate(m_pFontRenderer, m_pSpriteRenderer, font, object->GetText(),
            kOrigin, static_cast<bl2DAnchor>(anchor), width,
            static_cast<blTextAlign>(align), colour, colour, colour, colour, nullptr, transform, scale);
        if (object->GetHeight() == 0.0f)
            object->SetHeight(BlTextManager_GetLastImmediateTextHeight());
    }
    if (currentMaterial != nullptr)
        BlFontRenderer_End(m_pFontRenderer);
}

// 000e9fd8: draws replacement in place of a sprite of parent's 2d scene; null removes it. a new parent takes a
// free table without checking the stack is empty.
void blRenderManager::RegisterBl2DSpriteReplacement(blSceneObject* parent, u32 sprite, blSceneObject* replacement)
{
    if (parent == nullptr)
        return;
    u32 id = parent->GetUniqueID();
    if (!m_pSpriteReplacements->ItemExists(id)) {
        if (replacement != nullptr) {
            m_freeReplacementTables.IsEmpty();
            blHashTable<blSceneObject*, 4>* replacements = m_freeReplacementTables.Top();
            m_freeReplacementTables.Pop();
            replacements->SetItem(sprite, replacement);
            m_pSpriteReplacements->SetItem(id, replacements);
            replacement->AddRegisteredParent(parent);
        }
        return;
    }
    blHashTable<blSceneObject*, 4>* replacements = *m_pSpriteReplacements->GetItem(id);
    blSceneObject** item = replacements->GetItem(sprite);
    blSceneObject* old = nullptr;
    if (item != nullptr)
        old = *item;
    if (old != nullptr)
        old->RemoveRegisteredParent(id);
    if (replacement == nullptr) {
        replacements->RemoveItem(sprite);
    } else {
        replacements->SetItem(sprite, replacement);
        replacement->AddRegisteredParent(parent);
    }
}

// 000ea3a4
void blRenderManager::UnregisterBl2DSpriteReplacement(u32 parent, u32 child)
{
    if (!m_pSpriteReplacements->ItemExists(parent))
        return;
    blHashTable<blSceneObject*, 4>* replacements = *m_pSpriteReplacements->GetItem(parent);
    if (replacements == nullptr)
        return;
    blSceneObject** item = nullptr;
    u32 key;
    do {
        if (!replacements->IterationHasNext(item))
            return;
        item = replacements->IterationNext(item, &key);
    } while ((*item)->GetUniqueID() != child);
    (*item)->RemoveRegisteredParent(parent);
    replacements->RemoveItem(key);
    if (replacements->GetNumItems() == 0) {
        m_pSpriteReplacements->RemoveItem(parent);
        m_freeReplacementTables.Push(replacements);
    } else {
        // the original starts over for any other replacement with the same id.
        UnregisterBl2DSpriteReplacement(parent, child);
    }
}

// 000ea29c: the replacements no other parent holds are deleted.
void blRenderManager::CleanUpBl2DSpriteReplacement(u32 parent)
{
    if (!m_pSpriteReplacements->ItemExists(parent))
        return;
    blHashTable<blSceneObject*, 4>* replacements = *m_pSpriteReplacements->GetItem(parent);
    if (replacements != nullptr) {
        blSceneObject** item = nullptr;
        u32 key;
        while (replacements->IterationHasNext(item)) {
            item = replacements->IterationNext(item, &key);
            (*item)->RemoveRegisteredParent(parent);
            bool keep = (*item)->GetNumRegisteredParents() != 0 || (*item)->IsPersistent() != 0;
            if (!keep && *item != nullptr) {
                blObjectManager::Instance()->PrepareToDelete(*item);
                *item = nullptr;
            }
        }
        replacements->RemoveAll();
        m_freeReplacementTables.Push(replacements);
    }
    m_pSpriteReplacements->RemoveItem(parent);
}

// 000ea4d0
void* blRenderManager::GetBatchLoaderByID(u32 id)
{
    for (u32 i = 0; i < m_batchCount; i++) {
        if (m_batches[i]->id == id)
            return m_batches[i]->pLoader;
    }
    return nullptr;
}

// 000e9e40: empties the atlas, refills its texture with the radial pixels and tells the reload listeners.
void blRenderManager::ClearTextureAtlas(u32 atlas, int releaseData)
{
    blTextureAtlas* textureAtlas = GetTextureAtlas(atlas);
    BlTextureAtlas_Clear(textureAtlas);
    BlTexture_FillRadialPixels(textureAtlas->pTexture);
    if (releaseData != 0)
        blBufferManager::Instance()->ReleaseData(atlas);
    blRenderManagerEvent event(0x5dd, atlas);
    RaiseEvent(&event);
}

// 000ea108
void blRenderManager::RegisterFontIcon(u32 id, blVec2 scale)
{
    static const blVec2 kNoPadding = {0.0f, 0.0f}; // 003837e0
    BlFontRenderer_AddIconType(GetFontRenderer(), id, scale, static_cast<blIconAlign>(1), kNoPadding, 0);
}

// 000ea4ac
int blRenderManager::HasSpriteReplacements(u32 parent)
{
    return m_pSpriteReplacements->ItemExists(parent) ? 1 : 0;
}

// lays out a text object's text in its font's text manager.
static void* L_LayoutText(blRenderManager* manager, blSceneObject* object, blTextAlign align)
{
    void* textManager = manager->GetTextManager(object->GetFontName());
    BlTextManager_Reset(textManager, manager->GetFontRenderer(), manager->GetFont(object->GetFontName()));
    BlTextManager_SetMaxLineWidth(textManager, object->GetWidth());
    BlTextManager_AddText(textManager, object->GetText(), align);
    BlTextManager_Finish(textManager);
    return textManager;
}

// 000ea5c4
f32 blRenderManager::GetTextHeight(blSceneObject* object, blTextAlign align)
{
    if (object->GetRenderStyle() != 1)
        return 0.0f;
    return BlTextManager_GetTextHeight(L_LayoutText(this, object, align));
}

// 000ea684
f32 blRenderManager::GetTextWidth(blSceneObject* object, blTextAlign align)
{
    if (object->GetRenderStyle() != 1)
        return 0.0f;
    return BlTextManager_GetTextWidth(L_LayoutText(this, object, align));
}

// 000ea8a4: like the render passes, but with the final clipping rect.
void blRenderManager::PushToClippingStack(blSceneObject* object)
{
    if (!m_clipStack.IsEmpty() && object->IsParent(m_clipStack.Top()) == 0) {
        BlGraphics_DisableScissorTest();
        m_clipStack.Pop();
    }
    if (object->IsClipping() != 0) {
        blRect clip = object->GetFinalClippingRect();
        BlGraphics_EnableScissorTest(clip);
        m_clipStack.Push(object);
    }
}

// 000ea940
void blRenderManager::RemoveFromClippingStack(blSceneObject* object)
{
    if (object->IsClipping() != 0) {
        BlGraphics_DisableScissorTest();
        m_clipStack.Pop();
    }
}

// 000e6990
blRenderManager::~blRenderManager()
{
    while (!m_freeReplacementTables.IsEmpty()) {
        blHashTable<blSceneObject*, 4>* table = m_freeReplacementTables.Top();
        table->GetNumItems();
        m_freeReplacementTables.Pop();
        if (table != nullptr)
            delete table;
    }
    if (m_pSpriteReplacements != nullptr) {
        delete m_pSpriteReplacements;
        m_pSpriteReplacements = nullptr;
    }
    if (m_pMaterials != nullptr) {
        delete m_pMaterials;
        m_pMaterials = nullptr;
    }
    if (m_pAtlases != nullptr) {
        delete m_pAtlases;
        m_pAtlases = nullptr;
    }
    if (m_pTextManagers != nullptr) {
        delete m_pTextManagers;
        m_pTextManagers = nullptr;
    }
    if (m_pFonts != nullptr) {
        delete m_pFonts;
        m_pFonts = nullptr;
    }
    BlFontRenderer_Destroy(m_pFontRenderer);
    BlSpriteRenderer_Destroy(m_pSpriteRenderer);
    blSceneObject::DestroySceneCache();
}

// 000e6b74: unloads every material, batch loader, atlas, text manager and font; the replacement tables in use are
// deleted but stay in the outer table.
void blRenderManager::CleanupLoadedResources()
{
    blHashTable<blSceneObject*, 4>** table = nullptr;
    u32 key;
    while (m_pSpriteReplacements->IterationHasNext(table)) {
        table = m_pSpriteReplacements->IterationNext(table, &key);
        (*table)->GetNumItems();
        if (*table != nullptr) {
            delete *table;
            *table = nullptr;
        }
    }
    blMaterial** material = nullptr;
    while (m_pMaterials->IterationHasNext(material)) {
        material = m_pMaterials->IterationNext(material, &key);
        BlResourceMgr_UnloadMaterial(*material);
    }
    m_pMaterials->RemoveAll();
    for (u32 i = 0; i < m_batchCount; i++) {
        BlResourceMgr_UnloadBatch2DLoader(m_batches[i]->pLoader);
        BlResourceMgr_UnloadTextureAtlas(m_batches[i]->pAtlas);
        if (m_batches[i] != nullptr) {
            delete m_batches[i];
            m_batches[i] = nullptr;
        }
    }
    m_batchCount = 0;
    blTextureAtlas** atlas = nullptr;
    while (m_pAtlases->IterationHasNext(atlas)) {
        atlas = m_pAtlases->IterationNext(atlas, &key);
        BlResourceMgr_UnloadTextureAtlas(*atlas);
    }
    m_pAtlases->RemoveAll();
    void** textManager = nullptr;
    while (m_pTextManagers->IterationHasNext(textManager)) {
        textManager = m_pTextManagers->IterationNext(textManager, &key);
        BlTextManager_Destroy(*textManager);
    }
    m_pTextManagers->RemoveAll();
    const blTTFont** font = nullptr;
    while (m_pFonts->IterationHasNext(font)) {
        font = m_pFonts->IterationNext(font, &key);
        BlResourceMgr_UnloadTTFont(*font);
    }
    m_pFonts->RemoveAll();
    BlResourceMgr_DestroyPermanentTextureSlots();
}

// 000e9cac: a batch loader with an atlas of its own.
void blRenderManager::CreateBlBatch2D(const char* name, blUIntPoint2 dims, u32 capacity, blPixelFormat format)
{
    SBatch2DInfo* info = new SBatch2DInfo;
    info->id = 0;
    info->pLoader = nullptr;
    info->pAtlas = nullptr;
    info->id = BlHash(name);
    info->pAtlas = BlResourceMgr_CreateDynamicTextureAtlasInt(dims, format, capacity, nullptr, __FILE__, 0x573);
    info->pLoader = BlResourceMgr_LoadBatch2DLoaderInt(name, info->pAtlas,
        blBufferManager::Instance()->GetPrimaryLoadBuffer(), nullptr, __FILE__, 0x574);
    m_batches[m_batchCount++] = info;
    blBufferManager::Instance()->SanityCheck();
}

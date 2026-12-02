// render manager. 0x3194 bytes on arm; only the members used so far are declared, with their arm offsets.
#pragma once

#include "bl_eventhandler.h"
#include "bl_guardedarray.h"
#include "bl_hashtable.h"
#include "bl_singleton.h"
#include "bl_stack.h"
#include "bl_sceneobject.h"

class blFontRenderer;
class blMaterial;
class blSceneObject;
class blTTFont;
struct blStaticBuffer;
struct blTextureAtlas;

// raised by the render manager (0x5dc after a frame is drawn). ARM size 0x14.
class blRenderManagerEvent : public blEvent {
public:
    // 000e6404
    blRenderManagerEvent(u32 type, u32 value)
    {
        m_type = type;
        m_unknownC = type;
        m_value = value;
    }

    u32 m_unknownC; // 0x0c
    u32 m_value;    // 0x10
};

class blRenderManager : public blSingleton<blRenderManager>, public blEventHandler<512> {
public:
    // what one render level holds this frame. ARM size 0x390.
    struct SRenderLevelData {
        u32 spriteCount;                                  // 0x000
        blGuardedArray<blSceneObject*, 64> sprites;       // 0x004
        u32 bl2DCount;                                    // 0x104
        blGuardedArray<blSceneObject*, 96> bl2Ds;         // 0x108
        u32 fontCount;                                    // 0x288
        blGuardedArray<blSceneObject*, 32> fonts;         // 0x28c
        u32 emitterCount;                                 // 0x30c
        blGuardedArray<blSceneObject*, 32> emitters;      // 0x310
    };

    // a batch 2d loader and its atlas.
    struct SBatch2DInfo {
        u32 id;        // 0x00
        void* pLoader; // 0x04
        blTextureAtlas* pAtlas; // 0x08
    };

    blRenderManager();
    ~blRenderManager();
    void CleanupLoadedResources();
    void CreateBlBatch2D(const char* name, blUIntPoint2 dims, u32 capacity, blPixelFormat format);
    void* GetBatchLoaderByID(u32 id);

    // 000bd86c
    blFontRenderer* GetFontRenderer() { return m_pFontRenderer; }
    void* GetSpriteRenderer();
    void ProcessTouchDown();
    void ProcessTouchMove();
    void ProcessTouchUp();
    int IsProcessingDown();
    int IsProcessingMove();
    int IsProcessingUp();
    void ResetLevel(SRenderLevelData* level);
    void ResetFontIconSource(u32 atlas, u32 material);
    void* GetTextManager(u32 font);
    void LoadMaterial(const char* name);
    void LoadTextureAtlas(const char* name);
    void LoadFont(const char* name, u32 charCapacity, u32 stateCapacity);
    void CreateTextureAtlas(u32 id, blUIntPoint2 dims, blPixelFormat format, u32 capacity);
    void DestroyTextureAtlas(u32 id);
    blMaterial* GetMaterial(u32 id);
    blTextureAtlas* GetTextureAtlas(u32 id);
    const blTTFont* GetFont(u32 id);
    void UnregisterBl2DSpriteReplacement(u32 parent, u32 child);
    void CleanUpBl2DSpriteReplacement(u32 parent);
    void RegisterBl2DSpriteReplacement(blSceneObject* parent, u32 sprite, blSceneObject* replacement);
    blSceneObject* GetBl2DSpriteSceneObject(u32 parent, u32 sprite);
    blHashTable<blSceneObject*, 4>* GetBl2DSpriteReplacementTable(u32 parent);
    void PushBl2DSpriteUnderTouch(u32 sprite);
    void Render();
    void BatchRenderables(blSceneObject* object);
    void BatchSubRenderables(blSceneObject* object);
    void PushToMainRender(blSceneObject* object, blMat2x3 transform);
    void SubRender(blSceneObject* object, blMat2x3 transform, f32 fade);
    void RenderLevel(SRenderLevelData* level);
    void ColourBl2DScene(blSceneObject* object, blSceneObject::SBl2DInfo* info);
    void ClearTextureAtlas(u32 atlas, int releaseData);
    void RegisterFontIcon(u32 id, blVec2 scale);
    int HasSpriteReplacements(u32 parent);
    f32 GetTextHeight(blSceneObject* object, blTextAlign align);
    f32 GetTextWidth(blSceneObject* object, blTextAlign align);
    void PushToClippingStack(blSceneObject* object);
    void RemoveFromClippingStack(blSceneObject* object);
    void RenderBl2Ds(blGuardedArray<blSceneObject*, 96>* objects, u32 count);
    void RenderEmitters(blGuardedArray<blSceneObject*, 32>* objects, u32 count);
    void RenderSprites(blGuardedArray<blSceneObject*, 64>* objects, u32 count);
    void RenderFonts(blGuardedArray<blSceneObject*, 32>* objects, u32 count);
    blErrorCode LoadSpriteIntoAtlas(const char* name, blPixelFormat format, u32 atlas, blStaticBuffer* buffer,
        u32 id);
    f32 GetFPS();
    void SetFPS(f32 fps);
    void SetClearColour(u32 colour);

    blGuardedArray<SRenderLevelData*, 4> m_levels;        // +3018
    blGuardedArray<SRenderLevelData*, 4> m_subLevels;     // +3028
    void* m_pSpriteRenderer;                              // +3038
    blFontRenderer* m_pFontRenderer;                      // +303c
    blHashTable<blMaterial*, 4>* m_pMaterials;            // +3040
    blHashTable<blTextureAtlas*, 4>* m_pAtlases;          // +3044
    blHashTable<const blTTFont*, 4>* m_pFonts;            // +3048
    blHashTable<void*, 4>* m_pTextManagers;               // +304c
    u32 m_batchCount;                                     // +3050
    blGuardedArray<SBatch2DInfo*, 2> m_batches;           // +3054
    blHashTable<blHashTable<blSceneObject*, 4>*, 4>* m_pSpriteReplacements; // +305c
    blStack<blHashTable<blSceneObject*, 4>*, 128> m_freeReplacementTables;  // +3060
    int m_processingDown;                                 // +306c
    int m_processingMove;                                 // +3070
    int m_processingUp;                                   // +3074
    u32 m_3078;                                           // +3078
    u32 m_307c;                                           // +307c
    blGuardedArray<u32, 32> m_spritesUnderTouch;          // +3080: m_3078 of them
    blGuardedArray<u32, 32> m_lastSpritesUnderTouch;      // +3100: m_307c of them, from the last frame
    blStack<blSceneObject*, 4> m_clipStack;               // +3180
    f32 m_fps;                                            // +318c
    u32 m_clearColour;                                    // +3190
};

// scene objects (bl_sceneobject.cpp): game objects placed in the scene tree and drawn by the render manager as a
// sprite, text, a 2d scene, a particle emitter or a patch. ARM size 0x7ec; only the members used so far are
// declared, with their arm offsets.
#pragma once

#include "bl_gameobject.h"
#include "bl_queue.h"
#include "bl_fontrenderer.h"
#include "bl_callbackwrapper.h"
#include "bl_hashtable.h"
#include "bl_2dscene.h"

class blLevelObject;
class blSceneNode;
struct blSprite;
class bl2DScene;
struct bl2DSceneFrame;

class blSceneObject : public blGameObject {
public:
    // a queued animation. ARM size 0x10.
    struct SAnimationQueueInfo {
        u32 animation; // 0x00
        f32 unknown4;  // 0x04
        u32 unknown8;  // 0x08
        u32 unknownC;  // 0x0c
    };

    // ARM size 8.
    struct SConstaint {
        u32 id;    // 0x00
        u32 value; // 0x04
    };

    enum EBl2DAnim_State {
        kBl2DAnimState0,
        kBl2DAnimState1, // set when the info is made
        kBl2DAnimState2, // never animating
    };

    blSceneObject();
    virtual ~blSceneObject();
    f32 GetWidth() override;
    f32 GetHeight() override;
    blVec2 GetPosition() override;
    blMat2x3 GetTransform() override;
    blRect GetBounds() override;

    // the per style info (font, sprite, 2d scene, ...). the font info starts with the material, then the name.
    struct SFontInfo {
        u32 material;    // 0x00
        u32 name;        // 0x04
        u32 bufferSize;  // 0x08
        u32 unknownC;    // 0x0c: only kept when the device language is not english
        u32 align;       // 0x10
        char* pText;     // 0x14
        u32 unknown18;   // 0x18: draws a black shadow under the text
    };

    // ARM size 0x10.
    struct SParticleEmitterInfo {
        void* pEmitter;  // 0x00: blEmitterManager::GetParticleEmitter
        u32 buffer;      // 0x04: the atlas id (also its persistent buffer id)
        u32 atlas;       // 0x08: the material id
        u32 emitterId;   // 0x0c
    };

    // ARM size 0x50.
    struct SSpriteInfo {
        u32 atlas;               // 0x00
        const blSprite* pSprite; // 0x04
        u32 material;            // 0x08
        u32 sprite;              // 0x0c: the sprite's id in the atlas
        char name[64];           // 0x10: the sprite file, empty for atlas sprites
    };

    // ARM size 0x1c.
    struct SSpriteVisualData {
        u32 name;    // 0x00
        u32 colour;  // 0x04
        f32 fade;    // 0x08
        f32 alpha;   // 0x0c
        int hidden;  // 0x10
        int coloured; // 0x14
        int faded;   // 0x18
    };

    // a 2d scene object. ARM size 0x1c7c (the callback wrapper is 0xc on arm).
    struct SBl2DInfo {
        SBl2DInfo();
        ~SBl2DInfo();

        bl2DScene* pScene;         // 0x00: shared through the scene cache
        u32 unknown4;              // 0x04
        u32 atlas;                 // 0x08
        u32 frame;                 // 0x0c
        u32 batch;                 // 0x10: batch loader id, 0 when loaded from the atlas
        u32 animation;             // 0x14: the animation index, -1 for none
        EBl2DAnim_State state;     // 0x18
        u32 unknown1C;             // 0x1c
        u32 unknown20;             // 0x20: the animation index again
        u32 visualCount;           // 0x24
        u32 unknown28;             // 0x28
        blCallbackWrapper callback; // 0x2c
        SSpriteVisualData visuals[256]; // 0x38: per sprite name colour, fade and hide overrides
        Bl2DSceneRenderCallback renderCallback; // 0x1c38: called first for each sprite; anything but 1 is returned
        char name[64];             // 0x1c3c: the resource name as given (before the device suffix)
    };

    // a loaded 2d scene shared by every object made from it. ARM size 8.
    struct SBl2DSceneCache {
        bl2DScene* pScene; // 0x00
        u32 refCount;      // 0x04
    };

    static blSceneObject* CreateAsBl2D(const char* name, u32 unknown, u32 atlas, u32 batch);
    static SBl2DInfo* CreateBl2DInfo(const char* name, u32 unknown, u32 atlas, u32 batch);
    void EnableAutomaticReload();
    void DisableAutomaticReload();
    void Reload(blEvent* event);
    f32 GetAlpha();
    int IsVisible(u32 within);
    int IsParent(blSceneObject* parent);
    blRect GetFinalClippingRect();
    blRect GetClippingRect();
    void UpdateAnimation(blMat2x3 transform);
    void HideBl2DSprite(u32 name);
    void ShowBl2DSprite(u32 name, int all);
    void FadeBl2DSprite(u32 name, f32 fade);
    void ColourBl2DSprite(u32 name, u32 colour);
    u32 GetBl2DSpriteColour(u32 name);
    f32 GetSpriteFade(u32 name);
    void SetText(const char* text, u32 size, const char* unused1, u32 unused2);
    void SetScale(f32 x, f32 y);
    int IsSubRendered(int upTree);
    f32 GetLinearRootMotionOffset();
    blRect GetFinalbounds();
    bl2DSceneFrame* GetBl2DSceneFrame(u32 name);
    blRect GetSpriteBounds(u32 sprite, u32 atlas);
    blVec2 GetWorldPos(int parallax);
    blSceneObject* Duplicate();
    static blSceneObject* CreateAsParticleEmitter(const char* name, u32 effect, u32 atlas, u32 material);
    static SParticleEmitterInfo* CreateParticleEmitterInfo(u32 effect, u32 atlas, u32 material,
        blSceneObject* object);
    void StartParticleEffect();
    void StopParticleEffect();
    void RemoveAttachedParticleEmitters();

    // ARM size 0x18.
    struct SThreePatchInfo {
        blGuardedArray<const blSprite*, 3> sprites; // 0x00: left, middle, right
        u32 atlas;                                  // 0x0c
        u32 material;                               // 0x10
        u32 unknown14;                              // 0x14
    };

    // ARM size 0x2c.
    struct SNinePatchInfo {
        blGuardedArray<const blSprite*, 9> sprites; // 0x00: row by row
        u32 atlas;                                  // 0x24
        u32 material;                               // 0x28
    };

    static blSceneObject* CreateAsThreePatch(u32 left, u32 middle, u32 right, u32 atlas, u32 material);
    static blSceneObject* CreateAsNinePatch(u32 sprite0, u32 sprite1, u32 sprite2, u32 sprite3, u32 sprite4,
        u32 sprite5, u32 sprite6, u32 sprite7, u32 sprite8, u32 atlas, u32 material);

    static blSceneObject* CreateAsSprite(u32 id, u32 material, u32 atlas);
    static SSpriteInfo* CreateSpriteInfo(u32 sprite, u32 material, u32 atlas);
    void ResetSpriteSource();

    enum ERenderDepth_Level {
        kRenderDepthInherit,
    };

    void SetMaterial(u32 material);
    void SetColour(u32 colour, u32 exclusion);
    u32 GetRenderDepth();
    SSpriteInfo* GetSpriteInfo();
    SBl2DInfo* GetBl2DInfo();
    SFontInfo* GetFontInfo();
    void* GetParticleEmitterInfo();
    const void* GetParticleEmitterInfoConst();
    const SSpriteInfo* GetSpriteInfoConst();
    const SBl2DInfo* GetBl2DInfoConst();
    const SFontInfo* GetFontInfoConst();
    SThreePatchInfo* GetThreePatchInfo();
    SNinePatchInfo* GetNinePatchInfo();
    u32 GetTextureAtlasName();
    f32 GetScaleX();
    f32 GetScaleY();
    void SetRenderDepth(ERenderDepth_Level depth);
    void SetFade(f32 fade);
    f32 GetFade();
    void FlipX();
    void FlipY();
    const char* GetResourceName();
    void AttachToLevelObject(blLevelObject* levelObject);
    bool IsInView();
    void SetClippingDims(f32 width, f32 height);
    void SetClippingOffset(f32 x, f32 y);
    int IsClipping();
    void SetAnchor(bl2DAnchor anchor);
    u32 GetTextBufferSize();
    void OffsetBounds(blVec2 offset);
    void SetAutoScale(int autoScale);
    void SetAutoScaleDims(blVec2 dims);
    bool IsAnimationQueued();
    void OnRenderCycleCompleted(blEvent* event);
    void AutoScale();
    int HasAnim(u32 animation);
    void SetAnimState(EBl2DAnim_State state, u32 animation, int restart);
    void SetAnimStateFromQueue(EBl2DAnim_State state, u32 animation, int restart, u32 frame);
    int IsAnimState(EBl2DAnim_State state, u32 animation);
    int IsAnimating(u32 animation);

    void QueueAnimation(u32 animation, f32 speed, u32 count, EBl2DAnim_State state, u32 unknown);
    void ClearAnimationQueue();
    void TrimAnimationQueue();
    u32 AnimationQueueLength();
    void AddRegisteredParent(blSceneObject* parent);
    void RemoveRegisteredParent(u32 id);
    bool HasRegisteredParent(u32 id);
    void RemoveAllRegisteredParents();
    blSceneObject* GetRegisteredParentAt(u32 index);
    void AddConstraint(u32 id, u32 value);
    void RemoveConstraint(u32 id);
    u32 GetContaints(u32 id);

    static void ConstructSceneCache();
    static void DestroySceneCache();

    void Create(u32 id, blSceneNode* node);
    void Destroy();

    void CleanUp();
    void* GetLevelObject();
    blSceneNode* GetNode();
    void SetVisible(int visible);
    u32 GetRenderStyle();
    u32 GetNumRegisteredParents();
    void EnableClipping();
    void DisableClipping();
    blVec2 GetClippingDims();
    u32 GetColour();
    void SetAlpha(f32 alpha);
    bool IsFlippedX();
    bool IsFlippedY();
    void SetSubRender(int subRender);
    blVec2 GetFinalPosition();
    void SetPersistent(int persistent);
    int IsForcedToMainRenderer();
    const char* GetText();
    void ForceToMainRenderer();
    void AdjustBounds(f32 x, f32 y);
    u32 GetFontMaterial();
    u32 GetFontName();
    u32 GetTextAlign();
    u32 GetSpriteColourExlusion();
    u32 GetIconColour();
    void SetSubFade(f32 fade);
    void SetSubTransform(blMat2x3 transform);
    void SetFinalPosition(blVec2 position);
    u32 GetAnchor();
    int IsPersistent();
    blVec2 GetBoundsAdjustment();
    blVec2 GetBoundsOffset();
    u32 GetUniqueID();
    void SetUniqueID(u32 id);


    static blSceneObject* CreateAsFont(u32 id, const char* text, u32 name, u32 material, u32 minSize,
        blTextAlign align, u32 unknown, const char* unused1, u32 unused2);
    static SFontInfo* CreateFontInfo(const char* text, u32 name, u32 material, u32 minSize, blTextAlign align,
        u32 unknown);
    static void CreateFontBuffer(u32 size);

    // the persistent buffer the font texts are built in (a game global).
    static u32 s_fontBufferId;
    // 2d scenes by the hash of their device resource name.
    static blHashTable<SBl2DSceneCache*, 4>* s_bl2dScenesCache;
    static blHashTable<u32, 4>* s_zamfTimeExcludeList;

    u32 m_uniqueId;           // 0x3fc
    blSceneNode* m_pNode;     // 0x400
    void* m_pLevelObject;     // 0x404
    u32 m_renderStyle;        // 0x414
    int m_forcedToMain;       // 0x41c
    void* m_pInfo;            // 0x424: SFontInfo, sprite info, SBl2DInfo, ... by render style
    u32 m_registeredParentCount; // 0x428
    blGuardedArray<blSceneObject*, 48> m_registeredParents; // 0x42c
    int m_visible;            // 0x4ec
    int m_persistent;         // 0x4f0
    u32 m_colour;             // 0x4f4
    u32 m_spriteColourExclusion; // 0x4f8
    f32 m_alpha;              // 0x4fc
    f32 m_fade;               // 0x500
    f32 m_subFade;            // 0x504
    int m_subRender;          // 0x508
    u32 m_iconColour;         // 0x50c
    u32 m_anchor;             // 0x510
    blMat2x3 m_subTransform;  // 0x514
    blVec2 m_finalPosition;   // 0x52c
    int m_clipping;           // 0x534
    blVec2 m_clippingDims;    // 0x538
    blVec2 m_boundsAdjustment; // 0x548
    blVec2 m_boundsOffset;    // 0x550
    int m_autoScale;          // 0x408
    blVec2 m_autoScaleDims;   // 0x40c
    u32 m_renderDepth;        // 0x418: 0 takes the parent's
    int m_unknown420;         // 0x420: cleared when a render cycle completes
    blVec2 m_clippingOffset;  // 0x540
    blQueue<SAnimationQueueInfo, 16> m_animationQueue; // 0x558
    int m_unknown660;         // 0x660
    u32 m_constraintCount;    // 0x664
    blGuardedArray<SConstaint, 48> m_constraints; // 0x668
    int m_alive;              // 0x7e8: set by Create, cleared by Destroy
};

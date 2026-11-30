// 2d scenes (bl_2dscene.cpp): animated frames of sprites from one or more atlases, loaded from 'BL2D' files.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"

struct blTextureAtlas;
struct blTexture;

// one node's state in a frame. ARM size 0x30.
struct bl2DSceneFrame {
    u32 flags;          // 0x00: bit 0 set when the node is in use
    blMat2x3 transform; // 0x04
    u32 colour;         // 0x1c
    u32 sprite;         // 0x20: index in the atlas after the scene's sprite base
    f32 depth;          // 0x24
    u32 unknown28;      // 0x28
    f32 unknown2C;      // 0x2c
};
static_assert(sizeof(bl2DSceneFrame) == 0x30, "bl2DSceneFrame size");

// a bl2DSceneFrame packed in 128 bits (see Bl2DSceneFrame_FromCompressedFrame). ARM size 0x10.
struct bl2DSceneCompressedFrame {
    u8 bits[16];
};

// the ranges the packed values are spread over. ARM size 0x28.
struct bl2DSceneCompressedFrameBounds {
    blVec2 transform;   // 0x00: min and max of a, b, c, d
    blVec2 translation; // 0x08
    blVec2 colour;      // 0x10
    blVec2 depth;       // 0x18
    blVec2 unknown2C;   // 0x20
};
static_assert(sizeof(bl2DSceneCompressedFrame) == 0x10, "bl2DSceneCompressedFrame size");

// a named run of frames and the nodes (sprites) it moves. ARM size 0x2c.
struct bl2DSceneAnimation {
    u32 id;          // 0x00
    u32 startFrame;  // 0x04
    u32 endFrame;    // 0x08
    u32 spriteMask[8]; // 0x0c: blGuardedArray<u32, 8>, one bit per sprite
};
static_assert(sizeof(bl2DSceneAnimation) == 0x2c, "bl2DSceneAnimation size");

enum {
    kBl2DSceneFlagOwnsAtlases = 4,        // atlases and their textures are in the file
    kBl2DSceneFlagExternalPixels = 0x10,  // Ex loads: sprite pixels in .blsp files or the batch loader
    kBl2DSceneFlagCompressedFrames = 0x20,
    kBl2DSceneFlagTwoSpriteSets = 0x40,   // Ex loads, version 0x15: a set for other devices, then one for device type 7
};

// ARM size 0xb0. the header values come from the file; names are guesses where noted.
class bl2DScene {
public:
    u32 flags;                     // 0x00: file word 0
    u32 unknown4;                  // 0x04: file word 9
    u32 unknown8;                  // 0x08: file word 10
    f32 offsetX;                   // 0x0c: the last animation transform's x + 512
    f32 scale;                     // 0x10: 1
    u32 width;                     // 0x14: file word 1
    u32 height;                    // 0x18: file word 2
    u32 spriteBase;                // 0x1c: the atlas sprite count before an Ex load added this scene's
    blTextureAtlas* pAtlases[4];   // 0x20: blGuardedArray<blTextureAtlas*, 4>
    u32 unknown30;                 // 0x30: file word 3
    u32 nodeCount;            // 0x34: file word 5
    u32 atlasCount;                // 0x38: file word 7
    u32 animationCount;                 // 0x3c: file word 8
    u32 frameCount;                // 0x40: file word 4
    u32 unknown44;                 // 0x44: file word 6
    u32 unknown48;                 // 0x48: file word 11
    blDynamicGuardedArray<u32> nodeStartFrames;  // 0x4c: per animation
    blDynamicGuardedArray<u32> nodeFrameCounts; // 0x54: frame indices per animation
    blDynamicGuardedArray<u32> nodeIndexStarts;  // 0x5c: first index of each animation in nodeFrameIndices
    blDynamicGuardedArray<u32> nodeFrameIndices;     // 0x64
    blDynamicGuardedArray<bl2DSceneCompressedFrame> compressedFrames; // 0x6c
    blDynamicGuardedArray<bl2DSceneFrame> frames;          // 0x74
    blDynamicGuardedArray<bl2DSceneFrame> nodeFrames; // 0x7c: per animation, zeroed
    bl2DSceneAnimation* pAnimations;         // 0x84
    bl2DSceneCompressedFrameBounds bounds; // 0x88: read for compressed frames

    bl2DScene() {}
};
CHECK_SIZE(bl2DScene, 0xb0);

class blMaterial;
struct blSprite;

enum blDepthRangeMarkerType {
    kBlDepthRangeMarkerBelow = 0, // hide from low up to the marker
    kBlDepthRangeMarkerAbove = 1, // hide above the marker up to high
};

// return bit 0 to draw the node, bit 1 to reset the texture filter.
typedef u32 (*Bl2DSceneRenderCallback)(void* userData, const bl2DScene* scene, void* renderer, blMaterial* material,
    const bl2DSceneFrame& node, const blSprite& sprite, f32 fade, f32 alpha);

// draws several scenes in one sprite batch while the material and texture stay the same. ARM size 0x10.
struct bl2DSceneBatchRender {
    blMaterial* pMaterial; // 0x00
    blTexture* pTexture;   // 0x04
    void* pRenderer;       // 0x08
    u32 filter;            // 0x0c
};

f32 BlUncompressFloatRL(u32 value, f32 min, f32 max, u32 bits);
void Bl2DSceneFrame_FromCompressedFrame(bl2DSceneFrame* frame, const bl2DSceneCompressedFrame* packed,
    const bl2DSceneCompressedFrameBounds* bounds);
u32 Bl2DScene_GetAnimationIndexFromId(const bl2DScene* scene, u32 id);
u32 Bl2DScene_GetAnimationFrameCountByIndex(const bl2DScene* scene, u32 index);
f32 Bl2DScene_CalcParallaxPos(const bl2DScene* scene, f32 x, f32 factor);
void Bl2DScene_RecolourSprites(bl2DScene* scene, u32 colour);
void Bl2DScene_ColourModulateSprites(bl2DScene* scene, u32 colour, u32 id, u32 excludeId);
void Bl2DScene_AlphaFade(bl2DScene* scene, u32 id, f32 amount);
void Bl2DScene_ColourFade(bl2DScene* scene, u32 id, f32 amount);
void Bl2DScene_UpdateAnimation(bl2DScene* scene, u32 animation, u32 frame, const blMat2x3* transform);
void Bl2DScene_UpdatePartialAnimation(bl2DScene* scene, u32 animation, u32 frame, const blMat2x3* transform);
void Bl2DScene_SortByDepth(bl2DScene* scene);
void Bl2DScene_Resize(bl2DScene* scene, const blVec2& size);
void Bl2DScene_HideNodeBySpriteId(bl2DScene* scene, u32 sprite);
void Bl2DScene_HideNodeByName(bl2DScene* scene, u32 id);
void Bl2DScene_SetColourByName(bl2DScene* scene, u32 id, u32 colour, int replaceAlpha);
void Bl2DScene_ShowNodeBySpriteId(bl2DScene* scene, u32 sprite);
void Bl2DScene_HideNodesByDepthRange(bl2DScene* scene, u32 low, u32 high);
void Bl2DScene_HideNodesByDepthRangeMarker(bl2DScene* scene, u32 low, u32 high, u32 markerId,
    blDepthRangeMarkerType type);
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material);
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, Bl2DSceneRenderCallback callback,
    void* userData);
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade);
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade,
    Bl2DSceneRenderCallback callback, void* userData);
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade, f32 alpha);
void Bl2DScene_Render(bl2DScene* scene, void* renderer, blMaterial* material, f32 fade, f32 alpha,
    Bl2DSceneRenderCallback callback, void* userData);
bl2DSceneFrame* Bl2DScene_GetNodeFrameByName(bl2DScene* scene, u32 id, blVec2* size, u32 nth);
bl2DSceneFrame* Bl2DScene_GetNodeFrameByName(const bl2DScene* scene, u32 id, blVec2* size);
blRect Bl2DScene_GetBoundsByName(const bl2DScene* scene, u32 id);
blErrorCode Bl2DScene_ReplaceSprite(bl2DScene* scene, u32 id, const blSprite& sprite, const blUIntPoint2& size,
    const u8* pixels, f32 scale, u32 flags);
int Bl2DSceneBatchRender_Begin(bl2DSceneBatchRender* batch, void* renderer);
void Bl2DSceneBatchRender_ResetState(bl2DSceneBatchRender* batch);
void Bl2DSceneBatchRender_Render(bl2DSceneBatchRender* batch, bl2DScene* scene, blMaterial* material, f32 fade);
void Bl2DSceneBatchRender_RenderWithCallback(bl2DSceneBatchRender* batch, bl2DScene* scene, blMaterial* material,
    f32 fade, Bl2DSceneRenderCallback callback, void* userData);
int Bl2DSceneBatchRender_End(bl2DSceneBatchRender* batch);

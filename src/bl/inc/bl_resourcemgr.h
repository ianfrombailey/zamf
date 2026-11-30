// resource manager: pack files (.blpk), scenes, textures.
#pragma once

#include "bl.h"

class bl2DScene;
class blMaterial;
class blTTFont;

void BlResourceMgr_AddPackFile(const char* name, s32 a, s32 b);
void BlResourceMgr_UnloadMaterial(blMaterial* material);
void BlResourceMgr_Unload2DScene(bl2DScene* scene, int a);
void BlResourceMgr_UnloadTTFont(const blTTFont* font);

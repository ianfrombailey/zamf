// the sprite helpers before bl_spriterenderer.cpp (object name not known).
#include "bl_textureatlas.h"

// 00137354: a pixel sprite of the size, centred, over the whole texture.
void BlSprite_CreateTextureRectangle(blSprite* sprite, const blVec2& size)
{
    sprite->type = 0;
    sprite->size = size;
    sprite->uvs[0] = 0.0f;
    sprite->uvs[1] = 1.0f;
    sprite->uvs[2] = 1.0f;
    sprite->uvs[3] = 1.0f;
    sprite->uvs[4] = 0.0f;
    sprite->uvs[5] = 0.0f;
    sprite->uvs[6] = 1.0f;
    sprite->uvs[7] = 0.0f;
    blVec2 half = size * 0.5f;
    sprite->verts[0] = -half.x;
    sprite->verts[1] = -half.y;
    sprite->verts[2] = half.x;
    sprite->verts[3] = -half.y;
    sprite->verts[4] = -half.x;
    sprite->verts[5] = half.y;
    sprite->verts[6] = half.x;
    sprite->verts[7] = half.y;
}

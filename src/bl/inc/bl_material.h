// shader materials (bl_material.cpp): a gl program built from a .blmt file, with its vertex attributes.
#pragma once

#include "bl.h"
#include "bl_guardedarray.h"

struct blTexture;

// the gl type of a vertex attribute, in the order of the name table ("byte" .. "float").
enum blMaterialAttributeType {
    kBlMaterialAttributeTypeByte,
    kBlMaterialAttributeTypeUnsignedByte,
    kBlMaterialAttributeTypeShort,
    kBlMaterialAttributeTypeUnsignedShort,
    kBlMaterialAttributeTypeInt,
    kBlMaterialAttributeTypeUnsignedInt,
    kBlMaterialAttributeTypeFloat,
};

enum blTextureFilter {
    kBlTextureFilterNearest = 0,
    kBlTextureFilterLinear = 1,
};

// file layout (the array is copied from the file). ARM size 0x14.
struct blMaterialAttribute {
    blMaterialAttributeType type; // 0x00
    u32 count;                    // 0x04
    u32 normalized;               // 0x08: the low byte goes to glVertexAttribPointer
    u32 name;                     // 0x0c: string table offset in the file, then the name's hash
    u32 offset;                   // 0x10: in the vertex
};
static_assert(sizeof(blMaterialAttribute) == 0x14, "blMaterialAttribute size");

// a texture unit's texture and filters, set at run time. ARM size 0x10.
struct blMaterialTextureMap {
    u32 unknown0;              // 0x00
    const blTexture* pTexture; // 0x04
    u32 minFilter;             // 0x08: blTextureFilter
    u32 magFilter;             // 0x0c
};

// ARM size 0x38.
class blMaterial {
public:
    u32 attributeCount;                                    // 0x00
    u32 textureMapCount;                                   // 0x04
    u32 blendSrc;                                          // 0x08: blBlendFactor
    u32 blendDst;                                          // 0x0c
    u32 unknown10;                                         // 0x10
    u32 program;                                           // 0x14
    u32 vertexShader;                                      // 0x18
    u32 fragmentShader;                                    // 0x1c
    u32 vertexSize;                                        // 0x20: bytes per vertex over all attributes
    blDynamicGuardedArray<blMaterialAttribute> attributes; // 0x24
    blDynamicGuardedArray<blMaterialTextureMap> textureMaps; // 0x2c
    int recipHalfScreenDimsLocation;                       // 0x34: u_recipHalfScreenDims

    blMaterial() {}
};
CHECK_SIZE(blMaterial, 0x38);

u32 BlMaterial_GetAttributeSize(blMaterialAttributeType type);
void BlMaterial_SetTexture(blMaterial* material, u32 slot, const blTexture* texture, blTextureFilter minFilter,
    blTextureFilter magFilter);
void BlMaterial_Begin(const blMaterial* material, int setBlend);
void BlMaterial_Begin(const blMaterial* material);
void BlMaterial_End(const blMaterial* material);
int BlMaterial_GetUniformLocation(const blMaterial* material, const char* name);
u32 BlMaterial_GetAttributeLocation(const blMaterial* material, const char* name);
u32 BlMaterial_GetAttributeStartBlock(const blMaterial* material, u32 index);
void BlMaterial_SetAttributeData(const blMaterial* material, const u8* data, u32 stride);
void BlMaterial_SetUniformFloat(const blMaterial* material, u32 location, f32 value);
void BlMaterial_SetUniformVec2(const blMaterial* material, u32 location, const blVec2* value);
void BlMaterial_SetUniformMat2x3(const blMaterial* material, u32 location, const blMat2x3* value);
u32 BlMaterial_FindAttributeTypeByName(const char* name);

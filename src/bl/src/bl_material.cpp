#include "bl_material.h"

#include "GLES2/gl2.h"
#include "bl_graphics.h"
#include "bl_resourcemgr.h"

#include <cstring>

// 003fe80c
static const char* s_attributeTypeNames[7] = {
    "byte", "unsigned-byte", "short", "unsigned-short", "int", "unsigned-int", "float",
};

// 0011d98c: binds the texture maps with their filters, sets u_recipHalfScreenDims, and the blend factors when
// setBlend is set. filters above 1 read past the original's two entry table; here they give GL_LINEAR.
void BlMaterial_Begin(const blMaterial* material, int setBlend)
{
    u32 filters[2] = {GL_NEAREST, GL_LINEAR};
    glUseProgram(material->program);
    for (u32 i = 0; i < material->textureMapCount; i++) {
        const blMaterialTextureMap& map = material->textureMaps[i];
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, map.pTexture->glName);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
            static_cast<f32>(map.minFilter < 2 ? filters[map.minFilter] : GL_LINEAR));
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
            static_cast<f32>(map.magFilter < 2 ? filters[map.magFilter] : GL_LINEAR));
    }
    if (material->recipHalfScreenDimsLocation != -1) {
        blVec2 recip;
        recip.x = 2.0f / static_cast<f32>(BlGraphics_GetScreenWidth());
        recip.y = 2.0f / static_cast<f32>(BlGraphics_GetScreenHeight());
        BlMaterial_SetUniformVec2(material, material->recipHalfScreenDimsLocation, &recip);
    }
    if (setBlend != 0)
        BlGraphics_SetBlendFactors(static_cast<blBlendFactor>(material->blendSrc),
            static_cast<blBlendFactor>(material->blendDst));
}

// 0011dac4
void BlMaterial_Begin(const blMaterial* material)
{
    BlMaterial_Begin(material, 1);
}

// 0011dad8
void BlMaterial_End(const blMaterial* material)
{
    for (u32 i = 0; i < material->attributeCount; i++)
        glDisableVertexAttribArray(i);
}

// 0011db08
int BlMaterial_GetUniformLocation(const blMaterial* material, const char* name)
{
    return glGetUniformLocation(material->program, name);
}

// 0011db28: the attribute's index (its bound location).
u32 BlMaterial_GetAttributeLocation(const blMaterial* material, const char* name)
{
    u32 hash = BlHash(name);
    for (u32 i = 0; i < material->attributeCount; i++) {
        if (material->attributes[i].name == hash)
            return i;
    }
    return 0xffffffff;
}

// 0011db8c
u32 BlMaterial_GetAttributeStartBlock(const blMaterial* material, u32 index)
{
    return material->attributes[index].offset;
}

// 0011dbb0
void BlMaterial_SetAttributeData(const blMaterial* material, const u8* data, u32 stride)
{
    GLenum types[8] = {GL_BYTE, GL_UNSIGNED_BYTE, GL_SHORT, GL_UNSIGNED_SHORT, GL_INT, GL_UNSIGNED_INT, GL_FLOAT};
    for (u32 i = 0; i < material->attributeCount; i++) {
        const blMaterialAttribute& attribute = material->attributes[i];
        glVertexAttribPointer(i, attribute.count, types[attribute.type], attribute.normalized & 0xff, stride,
            data + attribute.offset);
        glEnableVertexAttribArray(i);
    }
}

// 0011dc40
void BlMaterial_SetUniformFloat(const blMaterial* material, u32 location, f32 value)
{
    glUniform1f(location, value);
}

// 0011dc5c
void BlMaterial_SetUniformVec2(const blMaterial* material, u32 location, const blVec2* value)
{
    glUniform2fv(location, 1, &value->x);
}

// 0011dc78
void BlMaterial_SetUniformVec3(const blMaterial* material, u32 location, const blVec3* value)
{
    glUniform3fv(location, 1, &value->x);
}

// 0011dc94
void BlMaterial_SetUniformVec4(const blMaterial* material, u32 location, const blVec4* value)
{
    glUniform4fv(location, 1, &value->x);
}

// 0011dcb0
void BlMaterial_SetUniformMat2x2(const blMaterial* material, u32 location, const blMat2x2* value)
{
    glUniformMatrix2fv(location, 1, 0, value->m);
}

// 0011dccc: as a 3x3 with a 0 0 1 bottom row.
void BlMaterial_SetUniformMat2x3(const blMaterial* material, u32 location, const blMat2x3* value)
{
    f32 m[9];
    m[0] = value->a;
    m[1] = value->b;
    m[2] = 0.0f;
    m[3] = value->c;
    m[4] = value->d;
    m[5] = 0.0f;
    m[6] = value->tx;
    m[7] = value->ty;
    m[8] = 1.0f;
    glUniformMatrix3fv(location, 1, 0, m);
}

// 0011dd5c
void BlMaterial_SetUniformMat3x3(const blMaterial* material, u32 location, const blMat3x3* value)
{
    glUniformMatrix3fv(location, 1, 0, value->m);
}

// 0011dd78: as a 4x4 with a 0 0 0 1 bottom row.
void BlMaterial_SetUniformMat3x4(const blMaterial* material, u32 location, const blMat3x4* value)
{
    f32 m[16];
    memset(m, 0, sizeof(m));
    m[15] = 1.0f;
    for (u32 column = 0; column < 4; column++) {
        for (u32 row = 0; row < 3; row++)
            m[column * 4 + row] = value->m[column * 3 + row];
    }
    glUniformMatrix4fv(location, 1, 0, m);
}

// 0011de10
void BlMaterial_SetTexture(blMaterial* material, u32 slot, const blTexture* texture, blTextureFilter minFilter,
    blTextureFilter magFilter)
{
    material->textureMaps[slot].minFilter = minFilter;
    material->textureMaps[slot].magFilter = magFilter;
    material->textureMaps[slot].pTexture = texture;
}

// 0011de64: bytes per attribute type.
u32 BlMaterial_GetAttributeSize(blMaterialAttributeType type)
{
    u32 sizes[7] = {1, 1, 2, 2, 4, 4, 4};
    return sizes[type];
}

// 0011de90: 8 when the name is not a type.
u32 BlMaterial_FindAttributeTypeByName(const char* name)
{
    const char* names[7];
    for (u32 i = 0; i < 7; i++)
        names[i] = s_attributeTypeNames[i];
    for (u32 i = 0; i < 7; i++) {
        if (BlStrCmp(name, names[i]) == 0)
            return i;
    }
    return 8;
}

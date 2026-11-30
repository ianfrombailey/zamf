#include "bl_graphics.h"

#include "GLES2/gl2.h"

// 00403d2c: the screen in scaled pixels
static u32 s_screenWidth;
// 00403d30
static u32 s_screenHeight;
// 00403d34
static f32 s_screenScale;
// 00403d38
static blRect s_screenRect;
// 00403d48
static blBlendFactor s_srcBlendFactor;
// 00403d4c
static blBlendFactor s_dstBlendFactor;

// 0038aacc
static const GLenum s_glBlendFactors[] = {
    GL_ZERO,
    GL_ONE,
    GL_SRC_COLOR,
    GL_ONE_MINUS_SRC_COLOR,
    GL_DST_COLOR,
    GL_ONE_MINUS_DST_COLOR,
    GL_SRC_ALPHA,
    GL_ONE_MINUS_SRC_ALPHA,
    GL_DST_ALPHA,
    GL_ONE_MINUS_DST_ALPHA,
};

// 00114ca4
blErrorCode BlApp_CreateGraphics(u32 width, u32 height, f32 scale)
{
    s_screenWidth = static_cast<u32>(static_cast<f32>(width) * scale);
    s_screenHeight = static_cast<u32>(static_cast<f32>(height) * scale);
    s_screenRect.min.x = 0.0f;
    s_screenRect.min.y = 0.0f;
    s_screenScale = scale;
    s_screenRect.max.x = static_cast<f32>(s_screenWidth);
    s_screenRect.max.y = static_cast<f32>(s_screenHeight);
    s_srcBlendFactor = kBlBlendFactorOne;
    s_dstBlendFactor = kBlBlendFactorZero;
    return kBlErrorSuccess;
}

// 00114d78
void BlGraphics_GetBlendModeFactors(blBlendMode mode, blBlendFactor* src, blBlendFactor* dst)
{
    const blBlendFactor factors[10] = {
        kBlBlendFactorOne,
        kBlBlendFactorDstColour,
        kBlBlendFactorSrcAlpha,
        kBlBlendFactorSrcAlpha,
        kBlBlendFactorSrcAlpha,
        kBlBlendFactorZero,
        kBlBlendFactorZero,
        kBlBlendFactorOne,
        kBlBlendFactorOne,
        kBlBlendFactorOneMinusSrcAlpha,
    };
    *src = factors[mode];
    *dst = factors[mode + 5];
}

// 00114dc4: one, zero turns blending off.
void BlGraphics_SetBlendFactors(blBlendFactor src, blBlendFactor dst)
{
    if (s_srcBlendFactor == src && s_dstBlendFactor == dst)
        return;
    s_srcBlendFactor = src;
    s_dstBlendFactor = dst;
    if (src == kBlBlendFactorNone || dst == kBlBlendFactorNone)
        return;
    if (src == kBlBlendFactorOne && dst == kBlBlendFactorZero) {
        glDisable(GL_BLEND);
    } else {
        glEnable(GL_BLEND);
        glBlendFunc(s_glBlendFactors[src], s_glBlendFactors[dst]);
    }
}

// 00114e64
blBlendFactor BlGraphics_GetSrcBlendFactor()
{
    return s_srcBlendFactor;
}

// 00114e74
blBlendFactor BlGraphics_GetDstBlendFactor()
{
    return s_dstBlendFactor;
}

// 00114e84
u32 BlGraphics_GetScreenWidth()
{
    return s_screenWidth;
}

// 00114e94
u32 BlGraphics_GetScreenHeight()
{
    return s_screenHeight;
}

// 00114ea4
const blRect& BlGraphics_GetScreenRect()
{
    return s_screenRect;
}

// 00114eb4
f32 BlGraphics_GetScreenScaleFactor()
{
    return s_screenScale;
}

// 00114ec4: rescales the screen size; the blend factors are reset without telling gl.
void BlGraphics_SetScreenScaleFactor(f32 scale)
{
    f32 oldScale = s_screenScale;
    f32 width = static_cast<f32>(s_screenWidth) / oldScale;
    f32 height = static_cast<f32>(s_screenHeight) / oldScale;
    s_screenScale = scale;
    s_screenWidth = static_cast<u32>(scale * width);
    s_screenHeight = static_cast<u32>(s_screenScale * height);
    s_screenRect.min.x = 0.0f;
    s_screenRect.min.y = 0.0f;
    s_screenRect.max.x = static_cast<f32>(s_screenWidth);
    s_screenRect.max.y = static_cast<f32>(s_screenHeight);
    s_srcBlendFactor = kBlBlendFactorOne;
    s_dstBlendFactor = kBlBlendFactorZero;
}

// 00114fdc: center and size in scaled pixels.
void BlGraphics_EnableScissorTest(const blVec2& center, const blVec2& size)
{
    u32 y = static_cast<u32>((center.y - size.y * 0.5f) / s_screenScale);
    u32 height = static_cast<u32>(size.y / s_screenScale);
    u32 x = static_cast<u32>((center.x - size.x * 0.5f) / s_screenScale);
    u32 width = static_cast<u32>(size.x / s_screenScale);
    glEnable(GL_SCISSOR_TEST);
    glScissor(x, y, width, height);
}

// 001150c0
void BlGraphics_EnableScissorTest(const blRect& rect)
{
    blVec2 center = BlRect_GetCenter(rect);
    blVec2 size = BlRectDims(rect);
    BlGraphics_EnableScissorTest(center, size);
}

// 001150f0
void BlGraphics_DisableScissorTest()
{
    glDisable(GL_SCISSOR_TEST);
}

// 00115100: colour is 0xaabbggrr.
void BlGraphics_ClearScreen(u32 colour)
{
    glClearColor(static_cast<f32>(BlColour_GetR(colour)) / 255.0f, static_cast<f32>(BlColour_GetG(colour)) / 255.0f,
        static_cast<f32>(BlColour_GetB(colour)) / 255.0f, static_cast<f32>(BlColour_GetA(colour)) / 255.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

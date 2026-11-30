#include "bl_text_manager.h"

#include "bl_colour.h"
#include "bl_commandbuffer.h"
#include "bl_func.h"
#include "bl_ttfont.h"

#include <cstdlib>

enum ETextStateType {
    kTextStateLineStart = 0,  // x, y of the line
    kTextStateTopColour = 1,
    kTextStateBottomColour = 2,
    kTextStateShadowColour = 3,
    kTextStateIconColour = 4,
    kTextStateBaseMatrix = 5,  // the anchored position
    kTextStateTransform = 6,
    kTextStateAnchor = 7,
    kTextStateLineWidth = 9,
    kTextStateWriteBack = 10,  // a blVec2* to receive the position
    kTextStateAdvance = 11,
    kTextStateScale = 12,
    kTextStateIcon = 13,
};

// a change that takes effect at a character. ARM size 0x20 (the write back pointer makes it larger on 64 bit).
struct STextState {
    u32 at;   // 0x00: the character index, kept sorted
    u32 type; // 0x04
    union {
        u32 words[6];
        f32 floats[6];
        blMat2x3 matrix;
        blVec2* pWriteBack;
    };        // 0x08
};

// ARM size 0x58.
struct STextManager {
    u32 charCapacity;           // 0x00
    u32* pChars;                // 0x04
    const blTTFont* pFont;      // 0x08
    u32 unknownC;               // 0x0c
    void* pFontRenderer;        // 0x10
    u32 charCount;              // 0x14
    STextState* pBaseState;     // 0x18
    STextState* pAnchorState;   // 0x1c
    STextState* pTransformState; // 0x20
    STextState* pScaleState;    // 0x24
    f32 maxLineWidth;           // 0x28: 0 for no wrapping
    f32 width;                  // 0x2c
    f32 height;                 // 0x30
    f32 wordWidth;              // 0x34: the word being read
    u32 breakChar;              // 0x38: where the last word ended
    f32 lineWidth;              // 0x3c
    STextState* pStates;        // 0x40
    u32 stateCount;             // 0x44
    u32 stateCapacity;          // 0x48
    blVec2 cursor;              // 0x4c
    u32 unknown54;              // 0x54
};

// 00405d94: the manager the immediate writers share.
static void* s_pImmediateManager;

// 0013de2c
void BlTextManager_Destroy(void* managerIn)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    if (manager == nullptr)
        return;
    if (manager->pChars != nullptr)
        free(manager->pChars);
    if (manager->pStates != nullptr)
        free(manager->pStates);
    free(manager);
}

// 0013de78
void* BlTextManager_Create2(u32 charCapacity, u32 stateCapacity, void* fontRenderer, const blTTFont* font,
    const char* file, u32 line)
{
    STextManager* manager = static_cast<STextManager*>(malloc(sizeof(STextManager)));
    if (manager == nullptr)
        return nullptr;
    manager->stateCapacity = stateCapacity;
    manager->pFontRenderer = fontRenderer;
    manager->pFont = font;
    manager->maxLineWidth = 0.0f;
    manager->charCapacity = charCapacity;
    manager->pChars = static_cast<u32*>(malloc(charCapacity * 4));
    if (manager->pChars == nullptr) {
        free(manager);
        return nullptr;
    }
    manager->pStates = static_cast<STextState*>(malloc(stateCapacity * sizeof(STextState)));
    if (manager->pStates == nullptr) {
        if (manager->pChars != nullptr)
            free(manager->pChars);
        free(manager);
        return nullptr;
    }
    BlTextManager_Reset(manager);
    return manager;
}

// 0013df34
static void L_BlTextManager_AddChar(STextManager* manager, u32 c)
{
    manager->pChars[manager->charCount] = c;
    manager->charCount++;
}

// 0013df58: inserts a state in character order (after the ones already at that character). returns the slot it
// was written to, which the sort may have moved it out of, as in the original.
static STextState* L_BlTextManager_AddState(STextManager* manager, const STextState& value, u32 type, u32 at)
{
    STextState* written = &manager->pStates[manager->stateCount];
    *written = value;
    written->at = at;
    written->type = type;
    STextState state = *written;
    int i = manager->stateCount;
    while (i > 0 && manager->pStates[i - 1].at > at) {
        manager->pStates[i] = manager->pStates[i - 1];
        i--;
    }
    manager->pStates[i] = state;
    manager->stateCount++;
    return written;
}

static STextState* L_BlTextManager_AddState(STextManager* manager, const u32* data, u32 type, u32 at)
{
    STextState value;
    for (u32 i = 0; i < 6; i++)
        value.words[i] = data[i];
    return L_BlTextManager_AddState(manager, value, type, at);
}

static STextState* L_BlTextManager_AddState(STextManager* manager, u32 a, u32 b, u32 type, u32 at)
{
    u32 data[6] = {a, b, 0, 0, 0, 0};
    return L_BlTextManager_AddState(manager, data, type, at);
}

static u32 L_FloatBits(f32 value)
{
    u32 bits;
    memcpy(&bits, &value, 4);
    return bits;
}

// the next 8 characters as a colour; characters after a terminator are left as they were, as in the original.
static bool L_ReadHexColour(const char* text, u32& colour)
{
    char hex[128];
    u32 i = 0;
    for (; i < 8; i++) {
        if (text[i] != '\0')
            hex[i] = text[i];
    }
    hex[i] = '\0';
    if (i != 8)
        return false;
    colour = BlColour_FromHexString(hex);
    return true;
}

static bool L_IsDigit(char c)
{
    return c == '0' || c == '1' || c == '2' || c == '3' || c == '4' || c == '5' || c == '6' || c == '7' || c == '8' ||
        c == '9';
}

// 0013e054: reads one character (utf-8) or a "#^#" tag: RII<icon id or name> adds an icon, STC/SBC/SAC/SSC
// <8 hex digits> set the top, bottom, both or shadow colour. returns the next character, null at the end.
static const char* L_ConsumeCharacter(STextManager* manager, const char* text, u32* c, u32* length)
{
    u32 bytes = BlFontRenderer_GetUTF8EncodedCharLength(static_cast<u8>(*text));
    if (bytes == 0)
        return text + 1;
    if (*text == '\0')
        return nullptr;
    if (BlStrnCmp(text, "#^#", BlStrLen("#^#")) == 0) {
        const char* at = text + BlStrLen("#^#");
        if (BlStrnCmp(at, "RII", BlStrLen("RII")) == 0) {
            at += BlStrLen("RII");
            char name[128];
            u32 data[6];
            BlMemZero(data, sizeof(data));
            const char* end = BlStrGetFirstCharOccurrence(const_cast<char*>(at), ' ');
            bool digits = true;
            if (end == nullptr) {
                const char* p = at;
                for (; *p != '\0'; p++) {
                    if (digits && !L_IsDigit(*p))
                        digits = false;
                }
                end = p;
            } else {
                for (const char* p = at; p != end && digits; p++) {
                    if (digits && !L_IsDigit(*p))
                        digits = false;
                }
            }
            BlStrCpy(name, at, static_cast<u32>(end - at) + 1);
            if (digits)
                data[0] = static_cast<u32>(strtoul(name, nullptr, 0));
            else
                data[0] = BlHash(name);
            manager->breakChar = manager->charCount;
            L_BlTextManager_AddState(manager, data, kTextStateIcon, manager->charCount);
            const blFontIconType* icon = BlFontRenderer_GetFontIconByName(manager->pFontRenderer, data[0]);
            manager->lineWidth = manager->lineWidth + static_cast<f32>(icon->width) * icon->scale.x;
            at += end - at;
        } else if (BlStrnCmp(at, "STC", BlStrLen("STC")) == 0) {
            at += BlStrLen("STC");
            u32 colour;
            if (L_ReadHexColour(at, colour)) {
                L_BlTextManager_AddState(manager, colour, 0, kTextStateTopColour, manager->charCount);
                at += 8;
            }
        } else if (BlStrnCmp(at, "SBC", BlStrLen("SBC")) == 0) {
            at += BlStrLen("SBC");
            u32 colour;
            if (L_ReadHexColour(at, colour)) {
                L_BlTextManager_AddState(manager, colour, 0, kTextStateBottomColour, manager->charCount);
                at += 8;
            }
        } else if (BlStrnCmp(at, "SAC", BlStrLen("SAC")) == 0) {
            at += BlStrLen("SAC");
            u32 colour;
            if (L_ReadHexColour(at, colour)) {
                L_BlTextManager_AddState(manager, colour, 0, kTextStateBottomColour, manager->charCount);
                L_BlTextManager_AddState(manager, colour, 0, kTextStateTopColour, manager->charCount);
                at += 8;
            }
        } else if (BlStrnCmp(at, "SSC", BlStrLen("SSC")) == 0) {
            at += BlStrLen("SSC");
            u32 colour;
            if (L_ReadHexColour(at, colour)) {
                L_BlTextManager_AddState(manager, colour, 0, kTextStateShadowColour, manager->charCount);
                at += 8;
            }
        }
        if (at == nullptr) {
            *c = 0;
            return nullptr;
        }
        return L_ConsumeCharacter(manager, at, c, length);
    }
    if (bytes == 1) {
        *c = static_cast<u8>(*text);
        *length = 1;
        return text + 1;
    }
    u32 id = static_cast<u8>(*text) & (0x7f >> bytes);
    *length = bytes;
    const char* p = text;
    while (true) {
        p++;
        bytes--;
        if (bytes == 0)
            break;
        id = (static_cast<u8>(*p) & 0x3f) | id << 6;
    }
    *c = id;
    return p;
}

// 0013e798
void BlTextManager_AddTransformMatrix(void* managerIn, const blMat2x3& matrix)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    u32 data[6];
    memcpy(data, &matrix, sizeof(data));
    L_BlTextManager_AddState(manager, data, kTextStateTransform, manager->charCount);
}

// 0013e7ec
void BlTextManager_SetShadowColor(void* managerIn, u32 colour)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    L_BlTextManager_AddState(manager, colour, 0, kTextStateShadowColour, manager->charCount);
}

// 0013e83c
void BlTextManager_SetIconColor(void* managerIn, u32 colour)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    L_BlTextManager_AddState(manager, colour, 0, kTextStateIconColour, manager->charCount);
}

// 0013e88c
void BlTextManager_SetColor(void* manager, u32 colour)
{
    BlTextManager_SetBottomColor(manager, colour);
    BlTextManager_SetTopColor(manager, colour);
}

// 0013e8b0: moves the cursor and the line, then starts a new piece of text there.
void BlTextManager_AdjustCursor(void* managerIn, const blVec2& delta, blTextAlign align)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    manager->cursor.x = manager->cursor.x + delta.x;
    manager->lineWidth = manager->lineWidth + delta.x;
    BlTextManager_AddText(manager, "", align);
}

// 0013e918
void BlTextManager_SetBottomColor(void* managerIn, u32 colour)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    L_BlTextManager_AddState(manager, colour, 0, kTextStateBottomColour, manager->charCount);
}

// 0013e968
void BlTextManager_SetTopColor(void* managerIn, u32 colour)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    L_BlTextManager_AddState(manager, colour, 0, kTextStateTopColour, manager->charCount);
}

// 0013e9b8
void BlTextManager_SetScale(void* managerIn, const blVec2& scale)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    L_BlTextManager_AddState(manager, L_FloatBits(scale.x), L_FloatBits(scale.y), kTextStateScale, manager->charCount);
}

// 0013ea0c: a null renderer or font keeps the current one.
void BlTextManager_Reset(void* managerIn, void* fontRenderer, const blTTFont* font)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    if (fontRenderer != nullptr)
        manager->pFontRenderer = fontRenderer;
    if (font != nullptr)
        manager->pFont = font;
    manager->cursor.x = 0.0f;
    manager->cursor.y = 0.0f;
    manager->wordWidth = 0.0f;
    manager->lineWidth = 0.0f;
    manager->width = 0.0f;
    manager->height = 0.0f;
    manager->stateCount = 0;
    manager->charCount = 0;
    manager->breakChar = 0;
    manager->pScaleState =
        L_BlTextManager_AddState(manager, L_FloatBits(1.0f), L_FloatBits(1.0f), kTextStateScale, manager->charCount);
    u32 identity[6] = {L_FloatBits(1.0f), 0, 0, L_FloatBits(1.0f), 0, 0};
    manager->pBaseState = L_BlTextManager_AddState(manager, identity, kTextStateBaseMatrix, manager->charCount);
    u32 anchor[6] = {0, 0, 0, L_FloatBits(1.0f), 0, 0};
    manager->pAnchorState = L_BlTextManager_AddState(manager, anchor, kTextStateAnchor, manager->charCount);
    manager->pTransformState = L_BlTextManager_AddState(manager, identity, kTextStateTransform, manager->charCount);
}

// 0013eba4
void BlTextManager_Reset(void* manager)
{
    BlTextManager_Reset(manager, nullptr, nullptr);
}

// 0013ebbc
void BlTextManager_PushToRenderer(void* manager, f32 fade)
{
    BlTextManager_PushToRenderer(manager, nullptr, nullptr, nullptr, fade);
}

// 0013ebdc
void BlTextManager_PushToRenderer(void* manager, const blRect* clip, f32 fade)
{
    BlTextManager_PushToRenderer(manager, nullptr, clip, nullptr, fade);
}

// 0013ec00
void BlTextManager_PushToRenderer(void* manager, const blRect* clip, const blBorder* border, f32 fade)
{
    BlTextManager_PushToRenderer(manager, nullptr, clip, border, fade);
}

// 0013ec24
void BlTextManager_PushToRenderer(void* manager, void* spriteRenderer, f32 fade)
{
    BlTextManager_PushToRenderer(manager, spriteRenderer, nullptr, nullptr, fade);
}

// 0013ec48
void BlTextManager_PushToRenderer(void* manager, void* spriteRenderer, const blRect* clip, f32 fade)
{
    BlTextManager_PushToRenderer(manager, spriteRenderer, clip, nullptr, fade);
}

// 0013ec78: walks the characters and states together, writing each run of characters between state changes. the
// loop also keeps going while the font renderer is in icon mode.
void BlTextManager_PushToRenderer(void* managerIn, void* spriteRenderer, const blRect* clip, const blBorder* border,
    f32 fade)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    blMat2x3 line = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    u32 colourTop = BlColour_Fade(0xffffffff, fade);
    u32 colourBottom = 0;
    u32 shadowColour = 0;
    u32 iconColour = 0;
    blMat2x3 base = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    u32 stateIndex = 0;
    u32 run = 0;
    u32 runStart = 0;
    blVec2 scale = {1.0f, 1.0f};
    u32 charIndex = 0;
    while (stateIndex < manager->stateCount || charIndex < manager->charCount ||
        BlFontRenderer_IsIconMode(manager->pFontRenderer) != 0) {
        STextState* state = stateIndex < manager->stateCount ? &manager->pStates[stateIndex] : nullptr;
        if ((state != nullptr && state->at == charIndex) || charIndex >= manager->charCount) {
            if (run != 0) {
                blMat2x3 matrix = base * line;
                const u32* text = manager->pChars + runStart;
                f32 end;
                if (clip != nullptr && border != nullptr)
                    end = BlFontRenderer_WriteClippedLineWithFadedEdges(manager->pFontRenderer, spriteRenderer, text,
                        matrix, scale, colourTop, colourBottom, shadowColour, iconColour, *clip, *border, run);
                else if (clip == nullptr)
                    end = BlFontRenderer_WriteLine(manager->pFontRenderer, spriteRenderer, text, matrix, scale,
                        colourTop, colourBottom, shadowColour, iconColour, run);
                else
                    end = BlFontRenderer_WriteClippedLine(manager->pFontRenderer, spriteRenderer, text, matrix, scale,
                        colourTop, colourBottom, shadowColour, iconColour, *clip, run);
                line.tx = line.tx + end;
                runStart += run;
            }
            run = 0;
        }
        if (state == nullptr || state->at != charIndex) {
            run++;
            charIndex++;
            continue;
        }
        if (state->type == kTextStateWriteBack) {
            blVec2* position = state->pWriteBack;
            position->x = 0.0f;
            position->y = 0.0f;
            position->y = static_cast<f32>(manager->pFont->unknown18) * 0.5f * scale.y;
            *position = line * *position;
            *position = base * *position;
        }
        switch (state->type) {
        case kTextStateLineStart:
            line.tx = state->floats[0];
            line.ty = state->floats[1];
            break;
        case kTextStateTopColour:
            colourTop = BlColour_Fade(state->words[0], fade);
            break;
        case kTextStateBottomColour:
            colourBottom = BlColour_Fade(state->words[0], fade);
            break;
        case kTextStateShadowColour:
            shadowColour = BlColour_Fade(state->words[0], fade);
            break;
        case kTextStateIconColour:
            iconColour = BlColour_Fade(state->words[0], fade);
            break;
        case kTextStateBaseMatrix:
            base = state->matrix;
            base.ty = base.ty - static_cast<f32>(manager->pFont->unknown18) * scale.y;
            break;
        case kTextStateTransform:
            base = state->matrix * base;
            break;
        case kTextStateAdvance:
            line.tx = line.tx + state->floats[0];
            break;
        case kTextStateScale:
            scale.x = state->floats[0];
            scale.y = state->floats[1];
            break;
        case kTextStateIcon:
            BlFontRenderer_SwitchMode(manager->pFontRenderer, state->words[0], 1);
            break;
        default:
            break;
        }
        stateIndex++;
    }
}

// 0013f0ac
void BlTextManager_SetMaxLineWidth(void* manager, f32 width)
{
    static_cast<STextManager*>(manager)->maxLineWidth = width;
}

// 0013f0c0: the base position, no transform, and the anchor, then a new layout.
static void L_BlTextManager_Layout(STextManager* manager);
void BlTextManager_SetAnchor(void* managerIn, bl2DAnchor anchor, const blVec2& position)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    manager->pBaseState->matrix.tx = position.x;
    manager->pBaseState->matrix.ty = position.y;
    blMat2x3 identity = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    manager->pTransformState->matrix = identity;
    manager->pAnchorState->words[0] = anchor;
    L_BlTextManager_Layout(manager);
}

// 0013f10c
void BlTextManager_AddPositionWriteBack(void* managerIn, blVec2* position)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    STextState value;
    BlMemZero(&value, sizeof(value));
    value.pWriteBack = position;
    L_BlTextManager_AddState(manager, value, kTextStateWriteBack, manager->charCount);
}

// 0013f15c
static void L_DebugPrintStates(STextManager* manager)
{
}

// 0013f164: unit scale, half on device type 7.
u32 BlTextManager_AddText(void* manager, const char* text, blTextAlign align)
{
    blVec2 scale = {1.0f, 1.0f};
    if (BlGetDeviceType() == 7) {
        scale.x = 0.5f;
        scale.y = 0.5f;
    }
    return BlTextManager_AddText(manager, text, align, scale);
}

// ends the current line: records its width and the align offset, then starts the next one lower down.
static STextState* L_BlTextManager_BreakLine(STextManager* manager, STextState* lineStart, blTextAlign align,
    const blVec2& scale, u32 at)
{
    if (align == kBlTextAlignRight)
        lineStart->floats[0] = -manager->lineWidth;
    else if (align == kBlTextAlignCenter)
        lineStart->floats[0] = manager->lineWidth * -0.5f;
    L_BlTextManager_AddState(manager, L_FloatBits(manager->lineWidth), 0, kTextStateLineWidth, at);
    manager->cursor.x = 0.0f;
    manager->cursor.y = manager->cursor.y - static_cast<f32>(manager->pFont->unknown18) * scale.y;
    return L_BlTextManager_AddState(manager, L_FloatBits(manager->cursor.x), L_FloatBits(manager->cursor.y),
        kTextStateLineStart, at);
}

// 0013f1b4: lays out text from the cursor, wrapping whole words at the max line width (a 3 byte utf-8 character
// can break anywhere). returns the number of wraps plus one; '\n' breaks are not counted, as in the original.
u32 BlTextManager_AddText(void* managerIn, const char* text, blTextAlign align, const blVec2& scale)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    manager->pScaleState->floats[0] = scale.x;
    manager->pScaleState->floats[1] = scale.y;
    STextState* lineStart = L_BlTextManager_AddState(manager, L_FloatBits(manager->cursor.x),
        L_FloatBits(manager->cursor.y), kTextStateLineStart, manager->charCount);
    u32 lines = 1;
    u32 c = 0;
    u32 length = 1;
    const char* at = text;
    while (*at != '\0') {
        at = L_ConsumeCharacter(manager, at, &c, &length);
        if (at == nullptr)
            break;
        if (c == '\n') {
            manager->lineWidth = manager->lineWidth + manager->wordWidth;
            lineStart = L_BlTextManager_BreakLine(manager, lineStart, align, scale, manager->charCount);
            manager->breakChar = manager->charCount;
            manager->lineWidth = 0.0f;
            manager->wordWidth = 0.0f;
        } else if (c == ' ' || *at == '\0' || length == 3) {
            f32 extra = 0.0f;
            const blGlyph* glyph = BlFontUtil_FindGlyphByID(manager->pFont, c);
            if (length == 3)
                extra = static_cast<f32>(glyph->advance) * scale.x;
            if (manager->maxLineWidth > 0.0f && manager->wordWidth < manager->maxLineWidth &&
                manager->lineWidth + manager->wordWidth + extra > manager->maxLineWidth) {
                lineStart = L_BlTextManager_BreakLine(manager, lineStart, align, scale, manager->breakChar);
                manager->lineWidth = 0.0f;
                lines++;
            }
            L_BlTextManager_AddChar(manager, c);
            manager->lineWidth = manager->lineWidth + static_cast<f32>(glyph->advance) * scale.x;
            manager->cursor.x = manager->cursor.x + static_cast<f32>(glyph->advance) * scale.x;
            manager->breakChar = manager->charCount;
            manager->lineWidth = manager->lineWidth + manager->wordWidth;
            manager->wordWidth = 0.0f;
        } else {
            const blGlyph* glyph = BlFontUtil_FindGlyphByID(manager->pFont, c);
            L_BlTextManager_AddChar(manager, c);
            manager->wordWidth = manager->wordWidth + static_cast<f32>(glyph->advance) * scale.x;
            manager->cursor.x = manager->cursor.x + static_cast<f32>(glyph->advance) * scale.x;
        }
    }
    if (lineStart != nullptr) {
        if (align == kBlTextAlignRight)
            lineStart->floats[0] = -manager->lineWidth;
        else if (align == kBlTextAlignCenter)
            lineStart->floats[0] = manager->lineWidth * -0.5f;
    }
    return lines;
}

// 0013f6ac
void BlTextManager_RegisterIcon(void* manager, u32 id, const blTextureAtlas* atlas)
{
}

// 0013f6b8
void BlTextManager_Finish(void* managerIn)
{
    STextManager* manager = static_cast<STextManager*>(managerIn);
    if (manager->lineWidth > 0.0f)
        L_BlTextManager_AddState(manager, L_FloatBits(manager->lineWidth), 0, kTextStateLineWidth, manager->breakChar);
    L_BlTextManager_Layout(manager);
    L_DebugPrintStates(manager);
}

// 0013f738
f32 BlTextManager_GetTextHeight(void* manager)
{
    return static_cast<STextManager*>(manager)->height;
}

// 0013f74c
f32 BlTextManager_GetTextWidth(void* manager)
{
    return static_cast<STextManager*>(manager)->width;
}

// moves an anchored base matrix so the block's anchor point sits at the base position.
static void L_ApplyAnchor(STextState* target, u32 anchor, f32 width, f32 height)
{
    switch (anchor) {
    case 1:
        target->floats[4] = target->floats[4] + width * -0.5f;
        break;
    case 2:
        target->floats[4] = target->floats[4] - width;
        break;
    case 3:
        target->floats[5] = height * 0.5f;
        break;
    case 4:
        target->floats[5] = height * 0.5f;
        target->floats[4] = target->floats[4] + width * -0.5f;
        break;
    case 5:
        target->floats[5] = height * 0.5f;
        target->floats[4] = target->floats[4] - width;
        break;
    case 6:
        target->floats[5] = height;
        break;
    case 7:
        target->floats[5] = height;
        target->floats[4] = target->floats[4] + width * -0.5f;
        break;
    case 8:
        target->floats[5] = height;
        target->floats[4] = target->floats[4] - width;
        break;
    default:
        break;
    }
}

// 0013f760: measures each anchored block and moves the base matrix after its anchor state. inside the loop the
// width is max x - min x; for the last block it is the widest line, as in the original.
static void L_BlTextManager_Layout(STextManager* manager)
{
    STextState* target = nullptr;
    u32 anchor = 0;
    f32 minY = 1000000.0f;
    f32 maxY = 0.0f;
    f32 width = 0.0f;
    f32 minX = 9999999.0f;
    f32 maxX = 0.0f;
    f32 lineX = 0.0f;
    blVec2 scale = {1.0f, 1.0f};
    for (u32 i = 0; i < manager->stateCount; i++) {
        STextState* state = &manager->pStates[i];
        switch (state->type) {
        case kTextStateLineStart:
            maxY = BlMax(maxY, state->floats[1] + static_cast<f32>(manager->pFont->unknown18) * scale.y);
            minY = BlMin(minY, state->floats[1]);
            minX = BlMin(minX, state->floats[0]);
            lineX = state->floats[0];
            break;
        case kTextStateAnchor:
            if (target != nullptr) {
                target->floats[4] = -minX;
                L_ApplyAnchor(target, anchor, maxX - minX, maxY - minY);
            }
            minY = 1000000.0f;
            maxY = 0.0f;
            width = 0.0f;
            minX = 1000000.0f;
            maxX = 0.0f;
            anchor = state->words[0];
            target = &manager->pStates[i + 1];
            break;
        case kTextStateLineWidth:
            if (state->floats[0] > width) {
                width = state->floats[0];
                maxX = lineX + width;
            }
            break;
        case kTextStateAdvance:
            lineX = lineX + state->floats[0];
            maxY = BlMax(maxY, state->floats[1] + static_cast<f32>(manager->pFont->unknown18) * scale.y);
            minY = BlMin(minY, state->floats[1]);
            minX = BlMin(minX, state->floats[0]);
            break;
        case kTextStateScale:
            scale.x = state->floats[0];
            scale.y = state->floats[1];
            break;
        default:
            break;
        }
    }
    if (target != nullptr) {
        target->floats[4] = -minX;
        L_ApplyAnchor(target, anchor, width, maxY - minY);
    }
    manager->width = width;
    manager->height = maxY - minY;
}

// 0013fcfc
void BlTextManager_WriteImmediate(void* fontRenderer, const blTTFont* font, const char* text, const blVec2& position,
    bl2DAnchor anchor, f32 maxLineWidth, blTextAlign align, u32 colourTop, u32 colourBottom, u32 shadowColour,
    const blRect* clip, const blMat2x3& transform, const blVec2& scale)
{
    BlTextManager_WriteImmediate(fontRenderer, nullptr, font, text, position, anchor, maxLineWidth, align, colourTop,
        colourBottom, shadowColour, 0xffffffff, clip, transform, scale);
}

// 0013fd48: lays out and writes text in one call with a shared manager.
void BlTextManager_WriteImmediate(void* fontRenderer, void* spriteRenderer, const blTTFont* font, const char* text,
    const blVec2& position, bl2DAnchor anchor, f32 maxLineWidth, blTextAlign align, u32 colourTop, u32 colourBottom,
    u32 shadowColour, u32 iconColour, const blRect* clip, const blMat2x3& transform, const blVec2& scale)
{
    if (s_pImmediateManager == nullptr)
        s_pImmediateManager = BlTextManager_Create2(0x800, 0x200, fontRenderer, font, __FILE__, __LINE__);
    if (text == nullptr)
        return;
    BlTextManager_Reset(s_pImmediateManager, fontRenderer, font);
    BlTextManager_SetTopColor(s_pImmediateManager, colourTop);
    BlTextManager_SetBottomColor(s_pImmediateManager, colourBottom);
    BlTextManager_AddTransformMatrix(s_pImmediateManager, transform);
    BlTextManager_SetShadowColor(s_pImmediateManager, shadowColour);
    BlTextManager_SetIconColor(s_pImmediateManager, iconColour);
    BlTextManager_SetMaxLineWidth(s_pImmediateManager, maxLineWidth);
    BlTextManager_AddText(s_pImmediateManager, text, align, scale);
    BlTextManager_Finish(s_pImmediateManager);
    BlTextManager_SetAnchor(s_pImmediateManager, anchor, position);
    if (clip == nullptr)
        BlTextManager_PushToRenderer(s_pImmediateManager, spriteRenderer, 0.0f);
    else
        BlTextManager_PushToRenderer(s_pImmediateManager, spriteRenderer, clip, 0.0f);
}

// 0013fea8: lays the text out with the shared manager and counts its lines.
u32 BlTextManager_GetNumLines(void* fontRenderer, void* spriteRenderer, const blTTFont* font, const char* text,
    const blVec2& position, bl2DAnchor anchor, f32 maxLineWidth, blTextAlign align, const blRect* clip,
    const blMat2x3& transform, const blVec2& scale)
{
    if (s_pImmediateManager == nullptr)
        s_pImmediateManager = BlTextManager_Create2(0x800, 0x200, fontRenderer, font, __FILE__, __LINE__);
    if (text == nullptr)
        return 0;
    BlTextManager_Reset(s_pImmediateManager, fontRenderer, font);
    BlTextManager_AddTransformMatrix(s_pImmediateManager, transform);
    BlTextManager_SetMaxLineWidth(s_pImmediateManager, maxLineWidth);
    u32 lines = BlTextManager_AddText(s_pImmediateManager, text, align, scale);
    BlTextManager_Finish(s_pImmediateManager);
    return lines;
}

// 0013ff74
void BlTextManager_FreeImmediate()
{
    if (s_pImmediateManager != nullptr) {
        BlTextManager_Destroy(s_pImmediateManager);
        s_pImmediateManager = nullptr;
    }
}

// 0013ffa8
f32 BlTextManager_GetLastImmediateTextHeight()
{
    f32 height = 0.0f;
    if (s_pImmediateManager != nullptr)
        height = BlTextManager_GetTextHeight(s_pImmediateManager);
    return height;
}

// 0013ffe0
f32 BlTextManager_GetLastImmediateTextWidth()
{
    f32 width = 0.0f;
    if (s_pImmediateManager != nullptr)
        width = BlTextManager_GetTextWidth(s_pImmediateManager);
    return width;
}

// 00140018: reads characters until c (the result is not kept).
void BlTextManager_FindFirstOccurance(void* manager, char* text, char c)
{
    u32 found = 0;
    u32 length = 0;
    const char* at = text;
    do {
        if (*at == '\0')
            return;
        at = L_ConsumeCharacter(static_cast<STextManager*>(manager), at, &found, &length);
    } while (static_cast<u8>(c) != found);
}

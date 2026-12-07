// the game's gles 2.0 calls go straight to vitaGL. it reads uploaded rows packed, where the game's are padded to 4 bytes
// (gl's default unpack alignment), so padded ones are packed here first.
#include "PortVita.h"

#include <vitaGL.h>

#include <psp2/kernel/processmgr.h>

#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" void __real_glPixelStorei(GLenum name, GLint value);
extern "C" void __real_glTexSubImage2D(GLenum target, GLint level, GLint x, GLint y, GLsizei width, GLsizei height,
    GLenum format, GLenum type, const void* pixels);

static size_t L_PixelSize(GLenum format, GLenum type)
{
    if (type != GL_UNSIGNED_BYTE)
        return 2;
    return format == GL_ALPHA ? 1 : format == GL_RGB ? 3 : 4;
}

extern "C" void __wrap_glPixelStorei(GLenum name, GLint value)
{
    if (name != GL_UNPACK_ALIGNMENT)
        __real_glPixelStorei(name, value);
}

extern "C" void __wrap_glTexSubImage2D(GLenum target, GLint level, GLint x, GLint y, GLsizei width, GLsizei height,
    GLenum format, GLenum type, const void* pixels)
{
    // gl draws nothing for an empty update; vitaGL calls it an error
    if (width <= 0 || height <= 0)
        return;
    size_t row = static_cast<size_t>(width) * L_PixelSize(format, type);
    size_t padded = (row + 3) & ~static_cast<size_t>(3);
    if (row == padded || height == 1) {
        __real_glTexSubImage2D(target, level, x, y, width, height, format, type, pixels);
        return;
    }
    static std::vector<unsigned char> s_packed;
    s_packed.resize(row * static_cast<size_t>(height));
    for (size_t i = 0; i < static_cast<size_t>(height); i++)
        memcpy(&s_packed[i * row], static_cast<const unsigned char*>(pixels) + i * padded, row);
    __real_glTexSubImage2D(target, level, x, y, width, height, format, type, s_packed.data());
}

extern "C" void __real_glCompileShader(GLuint shader);
extern "C" void __wrap_glCompileShader(GLuint shader)
{
    unsigned long long start = sceKernelGetProcessTimeWide();
    __real_glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    port::vita::Log("shader %u: %s in %.0f ms", static_cast<unsigned>(shader), ok != 0 ? "ready" : "FAILED",
        (sceKernelGetProcessTimeWide() - start) / 1000.0);
}

// dev aid: ZAMF_GLLOG=<frame> logs that frame's draws.
static unsigned s_frame;
static unsigned s_draws;

extern "C" void __real_glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices);
extern "C" void __wrap_glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices)
{
    static const char* s_env = getenv("ZAMF_GLLOG");
    s_draws++;
    __real_glDrawElements(mode, count, type, indices);
    if (s_env != nullptr && strtoul(s_env, nullptr, 10) == s_frame) {
        GLint program = 0, texture = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
        port::vita::Log("gl: draw %d, program %d, texture %d", static_cast<int>(count), static_cast<int>(program),
            static_cast<int>(texture));
    }
}

namespace port::vita {

void CountFrame()
{
    s_frame++;
}

unsigned TakeDraws()
{
    unsigned draws = s_draws;
    s_draws = 0;
    return draws;
}

}

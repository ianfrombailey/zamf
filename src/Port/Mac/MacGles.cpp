// the game's gles 2.0 calls run on the mac's legacy opengl 2.1 context, which has every call the game makes. only the
// shader text differs: glsl es 1.00 sources become glsl 1.20.
#include <OpenGL/gl.h>

#include <dlfcn.h>
#include <cctype>
#include <string>

namespace {

using ShaderSourceFunction = void (*)(GLuint, GLsizei, const GLchar* const*, const GLint*);

ShaderSourceFunction L_RealShaderSource()
{
    static ShaderSourceFunction s_function = [] {
        void* library = dlopen("/System/Library/Frameworks/OpenGL.framework/OpenGL", RTLD_LAZY | RTLD_LOCAL);
        return reinterpret_cast<ShaderSourceFunction>(library != nullptr ? dlsym(library, "glShaderSource") : nullptr);
    }();
    return s_function;
}

// drops "#version 100" and "precision <qualifier> <type>;" statements; the qualifiers become empty macros.
std::string L_Translate(const std::string& source)
{
    std::string out = "#version 120\n#define lowp\n#define mediump\n#define highp\n";
    size_t i = 0;
    while (i < source.size()) {
        size_t end = source.find('\n', i);
        if (end == std::string::npos)
            end = source.size();
        std::string line = source.substr(i, end - i);
        size_t first = line.find_first_not_of(" \t\r");
        if (first != std::string::npos && line.compare(first, 8, "#version") == 0) {
            out += "\n";
        } else {
            size_t at = 0;
            while ((at = line.find("precision", at)) != std::string::npos) {
                bool wordStart = at == 0 || !(isalnum(static_cast<unsigned char>(line[at - 1])) || line[at - 1] == '_');
                size_t semicolon = line.find(';', at);
                if (!wordStart || semicolon == std::string::npos) {
                    at += 9;
                    continue;
                }
                line.erase(at, semicolon - at + 1);
            }
            out += line + "\n";
        }
        i = end + 1;
    }
    return out;
}

}

extern "C" void glShaderSource(GLuint shader, GLsizei count, const GLchar* const* strings, const GLint* lengths)
{
    std::string source;
    for (GLsizei i = 0; i < count; i++) {
        if (lengths != nullptr && lengths[i] >= 0)
            source.append(strings[i], static_cast<size_t>(lengths[i]));
        else
            source.append(strings[i]);
    }
    std::string translated = L_Translate(source);
    const GLchar* text = translated.c_str();
    L_RealShaderSource()(shader, 1, &text, nullptr);
}

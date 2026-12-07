// the pointer's arrow: white triangles over a dark outline, with the game's gl state put back after.
#include "PortVita.h"

#include <vitaGL.h>

#include <vector>

namespace port::vita {

namespace {

const char* const kVertexText =
    "attribute vec2 a_vertex;\n"
    "attribute vec4 a_colour;\n"
    "varying vec4 v_colour;\n"
    "void main()\n"
    "{\n"
    "    v_colour = a_colour;\n"
    "    gl_Position = vec4(a_vertex.x, a_vertex.y, 0.0, 1.0);\n"
    "}\n";
const char* const kFragmentText =
    "varying vec4 v_colour;\n"
    "void main()\n"
    "{\n"
    "    gl_FragColor = v_colour;\n"
    "}\n";

struct Vertex {
    float x, y;
    float colour[4];
};

// the arrow's triangles in pixels from its tip
const float kArrow[][2] = {{0, 0}, {0, 26}, {6, 20}, {0, 0}, {6, 20}, {10, 18.7f}, {0, 0}, {10, 18.7f}, {18, 18.2f},
    {6, 20}, {10.5f, 30}, {14.3f, 28.2f}, {6, 20}, {14.3f, 28.2f}, {10, 18.7f}};

GLuint s_program;
std::vector<Vertex> s_vertices;

GLuint L_Shader(GLenum type, const char* text)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    return shader;
}

void L_AddArrow(float x, float y, float red, float green, float blue)
{
    for (const float* point : kArrow) {
        s_vertices.push_back({(x + point[0]) * 2.0f / kScreenWidth - 1.0f, 1.0f - (y + point[1]) * 2.0f / kScreenHeight,
            {red, green, blue, 1.0f}});
    }
}

}

void DrawPointer()
{
    if (s_program == 0) {
        s_program = glCreateProgram();
        glAttachShader(s_program, L_Shader(GL_VERTEX_SHADER, kVertexText));
        glAttachShader(s_program, L_Shader(GL_FRAGMENT_SHADER, kFragmentText));
        glBindAttribLocation(s_program, 0, "a_vertex");
        glBindAttribLocation(s_program, 1, "a_colour");
        glLinkProgram(s_program);
    }
    float x, y;
    if (!PointerAt(x, y))
        return;
    s_vertices.clear();
    for (int dy = -2; dy <= 2; dy += 2) {
        for (int dx = -2; dx <= 2; dx += 2)
            L_AddArrow(x + dx, y + dy, 0.09f, 0.08f, 0.19f);
    }
    L_AddArrow(x, y, 1.0f, 1.0f, 1.0f);

    GLboolean blend = glIsEnabled(GL_BLEND);
    GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glUseProgram(s_program);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &s_vertices[0].x);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), s_vertices[0].colour);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(s_vertices.size()));
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    if (blend)
        glEnable(GL_BLEND);
    if (scissor)
        glEnable(GL_SCISSOR_TEST);
}

}

// host side of the gles2 calls. each one aborts until the port's graphics backend implements it.
#include "GLES2/gl2.h"

#include "Decomp.h"

void glGetIntegerv(GLenum pname, GLint* params)
{
    NotPorted(0, "glGetIntegerv");
}

void glEnable(GLenum cap)
{
    NotPorted(0, "glEnable");
}

void glDisable(GLenum cap)
{
    NotPorted(0, "glDisable");
}

void glBlendFunc(GLenum sfactor, GLenum dfactor)
{
    NotPorted(0, "glBlendFunc");
}

void glScissor(GLint x, GLint y, GLsizei width, GLsizei height)
{
    NotPorted(0, "glScissor");
}

void glClearColor(GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha)
{
    NotPorted(0, "glClearColor");
}

void glClear(GLbitfield mask)
{
    NotPorted(0, "glClear");
}

void glGenTextures(GLsizei n, GLuint* textures)
{
    NotPorted(0, "glGenTextures");
}

void glDeleteTextures(GLsizei n, const GLuint* textures)
{
    NotPorted(0, "glDeleteTextures");
}

void glBindTexture(GLenum target, GLuint texture)
{
    NotPorted(0, "glBindTexture");
}

void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border,
    GLenum format, GLenum type, const void* pixels)
{
    NotPorted(0, "glTexImage2D");
}

void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height,
    GLenum format, GLenum type, const void* pixels)
{
    NotPorted(0, "glTexSubImage2D");
}

void glTexParameterf(GLenum target, GLenum pname, GLfloat param)
{
    NotPorted(0, "glTexParameterf");
}

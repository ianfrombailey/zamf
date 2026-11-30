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

GLuint glCreateProgram(void)
{
    NotPorted(0, "glCreateProgram");
    return 0;
}

GLuint glCreateShader(GLenum type)
{
    NotPorted(0, "glCreateShader");
    return 0;
}

void glShaderSource(GLuint shader, GLsizei count, const char* const* string, const GLint* length)
{
    NotPorted(0, "glShaderSource");
}

void glCompileShader(GLuint shader)
{
    NotPorted(0, "glCompileShader");
}

void glGetShaderiv(GLuint shader, GLenum pname, GLint* params)
{
    NotPorted(0, "glGetShaderiv");
}

void glGetShaderInfoLog(GLuint shader, GLsizei bufSize, GLsizei* length, char* infoLog)
{
    NotPorted(0, "glGetShaderInfoLog");
}

void glDeleteShader(GLuint shader)
{
    NotPorted(0, "glDeleteShader");
}

void glDeleteProgram(GLuint program)
{
    NotPorted(0, "glDeleteProgram");
}

void glAttachShader(GLuint program, GLuint shader)
{
    NotPorted(0, "glAttachShader");
}

void glBindAttribLocation(GLuint program, GLuint index, const char* name)
{
    NotPorted(0, "glBindAttribLocation");
}

void glLinkProgram(GLuint program)
{
    NotPorted(0, "glLinkProgram");
}

void glGetProgramiv(GLuint program, GLenum pname, GLint* params)
{
    NotPorted(0, "glGetProgramiv");
}

void glGetProgramInfoLog(GLuint program, GLsizei bufSize, GLsizei* length, char* infoLog)
{
    NotPorted(0, "glGetProgramInfoLog");
}

GLint glGetUniformLocation(GLuint program, const char* name)
{
    NotPorted(0, "glGetUniformLocation");
    return 0;
}

void glPixelStorei(GLenum pname, GLint param)
{
    NotPorted(0, "glPixelStorei");
}

void glUseProgram(GLuint program)
{
    NotPorted(0, "glUseProgram");
}

void glActiveTexture(GLenum texture)
{
    NotPorted(0, "glActiveTexture");
}

void glDisableVertexAttribArray(GLuint index)
{
    NotPorted(0, "glDisableVertexAttribArray");
}

void glEnableVertexAttribArray(GLuint index)
{
    NotPorted(0, "glEnableVertexAttribArray");
}

void glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)
{
    NotPorted(0, "glVertexAttribPointer");
}

void glUniform1f(GLint location, GLfloat v0)
{
    NotPorted(0, "glUniform1f");
}

void glUniform2fv(GLint location, GLsizei count, const GLfloat* value)
{
    NotPorted(0, "glUniform2fv");
}

void glUniform3fv(GLint location, GLsizei count, const GLfloat* value)
{
    NotPorted(0, "glUniform3fv");
}

void glUniform4fv(GLint location, GLsizei count, const GLfloat* value)
{
    NotPorted(0, "glUniform4fv");
}

void glUniformMatrix2fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)
{
    NotPorted(0, "glUniformMatrix2fv");
}

void glUniformMatrix3fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)
{
    NotPorted(0, "glUniformMatrix3fv");
}

void glUniformMatrix4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)
{
    NotPorted(0, "glUniformMatrix4fv");
}

void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices)
{
    NotPorted(0, "glDrawElements");
}

void glBindRenderbuffer(GLenum target, GLuint renderbuffer)
{
    NotPorted(0, "glBindRenderbuffer");
}

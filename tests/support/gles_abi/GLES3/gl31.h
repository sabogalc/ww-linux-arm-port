// SPDX-License-Identifier: GPL-3.0-only
// Test-only GLES C ABI subset for the menu smoke test on machines lacking headers.
// No implementation. Never on a game-target include path; the test uses real Mesa.
#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned int GLenum; typedef unsigned int GLuint; typedef int GLint;
typedef int GLsizei; typedef unsigned char GLboolean; typedef float GLfloat;
typedef ptrdiff_t GLsizeiptr; typedef char GLchar;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_CURRENT_PROGRAM 0x8B8D
#define GL_VERTEX_ARRAY_BINDING 0x85B5
#define GL_ARRAY_BUFFER_BINDING 0x8894
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#define GL_VIEWPORT 0x0BA2
#define GL_COLOR_WRITEMASK 0x0C23
#define GL_BLEND 0x0BE2
#define GL_DEPTH_TEST 0x0B71
#define GL_CULL_FACE 0x0B44
#define GL_STENCIL_TEST 0x0B90
#define GL_SCISSOR_TEST 0x0C11
#define GL_RASTERIZER_DISCARD 0x8C89
#define GL_SAMPLE_ALPHA_TO_COVERAGE 0x809E
#define GL_SAMPLE_COVERAGE 0x80A0
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_ARRAY_BUFFER 0x8892
#define GL_STREAM_DRAW 0x88E0
#define GL_FLOAT 0x1406
#define GL_TRIANGLES 0x0004
GLuint glCreateShader(GLenum type);
void glShaderSource(GLuint shader,GLsizei count,const GLchar* const* strings,const GLint* length);
void glCompileShader(GLuint shader);
void glGetShaderiv(GLuint shader,GLenum pname,GLint* params);
void glDeleteShader(GLuint shader);
GLuint glCreateProgram(void);
void glAttachShader(GLuint program,GLuint shader);
void glLinkProgram(GLuint program);
void glGetProgramiv(GLuint program,GLenum pname,GLint* params);
void glGenVertexArrays(GLsizei n,GLuint* arrays);
void glGenBuffers(GLsizei n,GLuint* buffers);
void glDeleteProgram(GLuint program);
void glGetIntegerv(GLenum pname,GLint* data);
void glGetBooleanv(GLenum pname,GLboolean* data);
GLboolean glIsEnabled(GLenum cap);
void glUseProgram(GLuint program);
void glBindVertexArray(GLuint array);
void glBindBuffer(GLenum target,GLuint buffer);
void glBindFramebuffer(GLenum target,GLuint framebuffer);
void glViewport(GLint x,GLint y,GLsizei width,GLsizei height);
void glColorMask(GLboolean r,GLboolean g,GLboolean b,GLboolean a);
void glEnable(GLenum cap);
void glDisable(GLenum cap);
void glBufferData(GLenum target,GLsizeiptr size,const void* data,GLenum usage);
void glEnableVertexAttribArray(GLuint index);
void glVertexAttribPointer(GLuint index,GLint size,GLenum type,GLboolean normalized,GLsizei stride,const void* pointer);
void glDrawArrays(GLenum mode,GLint first,GLsizei count);
#ifdef __cplusplus
}
#endif

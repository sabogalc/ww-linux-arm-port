// SPDX-License-Identifier: GPL-3.0-only
// Original small geometric glyph renderer. No fonts, textures or external UI dependency.
#include "ww_menu.hpp"
#include <GLES3/gl31.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <vector>
namespace ww::menu {
namespace {
struct Vertex { float x,y,r,g,b; };
std::vector<Vertex> vertices;
GLuint program=0, vao=0, vbo=0;
std::array<unsigned char,7> glyph(char c) {
#define G(ch,a,b,d,e,f,g,h) case ch:return {a,b,d,e,f,g,h}
    switch(c) {
    G('A',14,17,17,31,17,17,17);G('B',30,17,17,30,17,17,30);G('C',14,17,16,16,16,17,14);
    G('D',30,17,17,17,17,17,30);G('E',31,16,16,30,16,16,31);G('F',31,16,16,30,16,16,16);
    G('G',14,17,16,23,17,17,14);G('H',17,17,17,31,17,17,17);G('I',14,4,4,4,4,4,14);
    G('J',7,2,2,2,18,18,12);G('K',17,18,20,24,20,18,17);G('L',16,16,16,16,16,16,31);
    G('M',17,27,21,21,17,17,17);G('N',17,25,21,19,17,17,17);G('O',14,17,17,17,17,17,14);
    G('P',30,17,17,30,16,16,16);G('Q',14,17,17,17,21,18,13);G('R',30,17,17,30,20,18,17);
    G('S',15,16,16,14,1,1,30);G('T',31,4,4,4,4,4,4);G('U',17,17,17,17,17,17,14);
    G('V',17,17,17,17,17,10,4);G('W',17,17,17,21,21,21,10);G('X',17,17,10,4,10,17,17);
    G('Y',17,17,10,4,4,4,4);G('Z',31,1,2,4,8,16,31);
    G('0',14,17,19,21,25,17,14);G('1',4,12,4,4,4,4,14);G('2',14,17,1,2,4,8,31);
    G('3',30,1,1,14,1,1,30);G('4',2,6,10,18,31,2,2);G('5',31,16,16,30,1,1,30);
    G('6',14,16,16,30,17,17,14);G('7',31,1,2,4,8,8,8);G('8',14,17,17,14,17,17,14);
    G('9',14,17,17,15,1,1,14);G(':',0,4,4,0,4,4,0);G('-',0,0,0,31,0,0,0);
    G('?',14,17,1,2,4,0,4);G('%',25,25,2,4,8,19,19);G('/',1,1,2,4,8,16,16);
    G('.',0,0,0,0,0,12,12);default:return {};
    }
#undef G
}
void rectangle(float x,float y,float w,float h,float r,float g,float b) {
    const Vertex a{x,y,r,g,b},c{x+w,y,r,g,b},d{x+w,y+h,r,g,b},e{x,y+h,r,g,b};
    vertices.insert(vertices.end(),{a,c,d,a,d,e});
}
void text(float x,float y,const std::string& s,float scale=2) {
    for(char c:s) {
        auto bits=glyph(c);
        for(int row=0;row<7;++row)for(int col=0;col<5;++col)
            if(bits[row]&(1<<(4-col)))rectangle(x+col*scale,y+row*scale,scale,scale,0.94f,0.96f,1.0f);
        x+=6*scale;
    }
}
GLuint shader(GLenum type,const char* src) {
    const GLuint s=glCreateShader(type);if(!s)throw std::runtime_error("shader allocation failed");
    glShaderSource(s,1,&src,nullptr);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){glDeleteShader(s);throw std::runtime_error("shader compilation failed");}return s;
}
void init() {
    if(program)return;
    GLuint vs=0,fs=0,p=0;
    try {
        vs=shader(GL_VERTEX_SHADER,"#version 300 es\nlayout(location=0) in vec2 p;layout(location=1) in vec3 c;out vec3 color;void main(){gl_Position=vec4(p.x/320.0-1.0,1.0-p.y/240.0,0,1);color=c;}");
        fs=shader(GL_FRAGMENT_SHADER,"#version 300 es\nprecision mediump float;in vec3 color;out vec4 pixel;void main(){pixel=vec4(color,1);}");
        p=glCreateProgram();if(!p)throw std::runtime_error("program allocation failed");
        glAttachShader(p,vs);glAttachShader(p,fs);glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);
        if(!ok)throw std::runtime_error("program linking failed");
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
        if(!vao || !vbo)throw std::runtime_error("buffer allocation failed");
        glDeleteShader(vs);glDeleteShader(fs);program=p;
    } catch(...) {if(vs)glDeleteShader(vs);if(fs)glDeleteShader(fs);if(p)glDeleteProgram(p);throw;}
}
// Restore every state changed here. The game's read FBO, textures, samplers, UBOs,
// element buffers and vertex format (its VAO) are never modified.
struct State {
    GLint program,vao,buffer,fbo,viewport[4];GLboolean mask[4];
    static constexpr GLenum caps[]={GL_BLEND,GL_DEPTH_TEST,GL_CULL_FACE,GL_STENCIL_TEST,GL_SCISSOR_TEST,GL_RASTERIZER_DISCARD,GL_SAMPLE_ALPHA_TO_COVERAGE,GL_SAMPLE_COVERAGE};
    bool on[8]{};
    State() {
        glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);
        glGetIntegerv(GL_VIEWPORT,viewport);glGetBooleanv(GL_COLOR_WRITEMASK,mask);
        for(unsigned i=0;i<8;++i)on[i]=glIsEnabled(caps[i]);
    }
    ~State(){
        glUseProgram(program);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        glColorMask(mask[0],mask[1],mask[2],mask[3]);
        for(unsigned i=0;i<8;++i)if(on[i])glEnable(caps[i]);else glDisable(caps[i]);
    }
};
}
void draw(int width,int height) noexcept {
    if(!enabled())return;
    try {
        const auto v=view();if(!v.visible || width<1 || height<1)return;
        const State state;init();vertices.clear();
        rectangle(12,40,616,400,0.035f,0.055f,0.085f);
        rectangle(12,40,616,4,0.2f,0.65f,0.8f);text(28,60,v.title);
        for(std::size_t i=0;i<v.rows.size();++i) {
            const float y=104+float(i)*34;
            if(i==v.selected)rectangle(24,y-8,592,30,0.12f,0.26f,0.34f);
            text(34,y,v.rows[i]);
        }
        text(28,332,"GAME CONTINUES - PAUSE WITH START FIRST",1.5f);
        text(28,356,"DPAD: SELECT / CHANGE   A: OK   B: BACK",1.5f);
        text(28,380,"RESTART AND QUIT DO NOT SAVE PROGRESS",1.5f);
        if(!v.status.empty())text(28,410,v.status,1.5f);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glViewport(0,0,width,height);
        for(auto c:State::caps)glDisable(c);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glUseProgram(program);glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STREAM_DRAW);
        glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
        glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<const void*>(2*sizeof(float)));
        glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(vertices.size()));
    } catch(const std::exception& e) {
        std::fprintf(stderr,"WW menu: rendering unavailable (%s); disabling menu input capture\n",e.what());
        // Fail open: never leave the game controlled by an invisible menu.
        setenv("WW_MENU","0",1);
        try {initialize(settings().labels,settings().render_divisor,"");} catch(...) {}
    }
}
}

#pragma once
#define GLFW_INCLUDE_GLEXT
#include <GLFW/glfw3.h>
#include <cstdio>
#include <cstdlib>
#include "math.h"
#include "stb_easy_font.h"

// Blinn-Phong, computed per pixel in eye space
const char* VS = R"(#version 120
varying vec3 n, p; varying vec2 uv; varying vec4 col;
void main(){
  p = vec3(gl_ModelViewMatrix * gl_Vertex);
  n = gl_NormalMatrix * gl_Normal;
  uv = gl_MultiTexCoord0.xy; col = gl_Color;
  gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
})";
const char* FS = R"(#version 120
varying vec3 n, p; varying vec2 uv; varying vec4 col;
uniform sampler2D tex; uniform float spec, shine; uniform int lit;
void main(){
  vec3 base = col.rgb * texture2D(tex, uv).rgb;
  if (lit == 0) { gl_FragColor = vec4(base, 1.0); return; }
  vec3 N = normalize(n), L = normalize(gl_LightSource[0].position.xyz);
  vec3 H = normalize(L + normalize(-p));
  float d = max(dot(N, L), 0.0);
  float s = d > 0.0 ? pow(max(dot(N, H), 0.0), shine) * spec : 0.0;
  vec3 c = base * (0.35 + 0.75 * d) + vec3(s);
  float fog = clamp((length(p) - 30.0) / 50.0, 0.0, 0.8);
  gl_FragColor = vec4(mix(c, gl_Fog.color.rgb, fog), 1.0);
})";

// Shader functions are loaded through GLFW, so no GLAD is needed
struct Shader {
    PFNGLCREATESHADERPROC create; PFNGLSHADERSOURCEPROC source; PFNGLCOMPILESHADERPROC compile;
    PFNGLGETSHADERIVPROC status; PFNGLCREATEPROGRAMPROC program; PFNGLATTACHSHADERPROC attach;
    PFNGLLINKPROGRAMPROC link; PFNGLUSEPROGRAMPROC use; PFNGLGETUNIFORMLOCATIONPROC loc;
    PFNGLUNIFORM1FPROC set1f; PFNGLUNIFORM1IPROC set1i;
    GLuint id = 0;
    template<class T> void load(T& f, const char* name) { f = (T)glfwGetProcAddress(name); }
    GLuint stage(GLenum type, const char* src) {
        GLuint s = create(type); source(s, 1, &src, nullptr); compile(s);
        GLint ok = 0; status(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { std::puts("Shader compile failed"); std::exit(1); }
        return s;
    }
    void init() {
        load(create, "glCreateShader"); load(source, "glShaderSource");
        load(compile, "glCompileShader"); load(status, "glGetShaderiv");
        load(program, "glCreateProgram"); load(attach, "glAttachShader");
        load(link, "glLinkProgram"); load(use, "glUseProgram");
        load(loc, "glGetUniformLocation"); load(set1f, "glUniform1f"); load(set1i, "glUniform1i");
        id = program();
        attach(id, stage(GL_VERTEX_SHADER, VS)); attach(id, stage(GL_FRAGMENT_SHADER, FS));
        link(id);
    }
    void material(float spec, float shine) {
        set1f(loc(id, "spec"), spec); set1f(loc(id, "shine"), shine);
    }
};

// Textures generated in code: 0 = plain white, 1 = metal panel, 2 = speckled
inline void makeTextures(GLuint t[3]) {
    glGenTextures(3, t);
    static unsigned char px[64*64*3];
    for (int k = 0; k < 3; k++) {
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
            int v = 255;
            if (k == 1) v = (x < 3 || y < 3) ? 120 : 220 + ((x/32 + y/32) % 2) * 35;
            if (k == 2) v = 190 + std::rand() % 66;
            for (int c = 0; c < 3; c++) px[(y*64+x)*3+c] = (unsigned char)v;
        }
        glBindTexture(GL_TEXTURE_2D, t[k]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
    }
}

inline void drawBox(Vec3 c, Vec3 h) {
    // each face: normal, then two edge directions
    static const float F[6][9] = {
        {1,0,0, 0,0,-1, 0,1,0}, {-1,0,0, 0,0,1, 0,1,0}, {0,1,0, 1,0,0, 0,0,-1},
        {0,-1,0, 1,0,0, 0,0,1}, {0,0,1, 1,0,0, 0,1,0}, {0,0,-1, -1,0,0, 0,1,0}};
    static const int S[4][2] = {{-1,-1},{1,-1},{1,1},{-1,1}};
    glBegin(GL_QUADS);
    for (auto& f : F) {
        glNormal3fv(f);
        float lu = std::fabs(f[3]*h.x + f[4]*h.y + f[5]*h.z);
        float lv = std::fabs(f[6]*h.x + f[7]*h.y + f[8]*h.z);
        for (auto& s : S) {
            glTexCoord2f((s[0]+1)*lu*0.5f, (s[1]+1)*lv*0.5f);
            glVertex3f(c.x + (f[0]+s[0]*f[3]+s[1]*f[6])*h.x,
                       c.y + (f[1]+s[0]*f[4]+s[1]*f[7])*h.y,
                       c.z + (f[2]+s[0]*f[5]+s[1]*f[8])*h.z);
        }
    }
    glEnd();
}
inline void drawSphere(Vec3 c, float r) {
    for (int i = 0; i < 10; i++) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 16; j++) for (int k = 0; k < 2; k++) {
            float a = PI*(i+k)/10 - PI/2, b = 2*PI*j/16;
            Vec3 n{std::cos(a)*std::cos(b), std::sin(a), std::cos(a)*std::sin(b)};
            glNormal3f(n.x, n.y, n.z);
            glVertex3f(c.x+n.x*r, c.y+n.y*r, c.z+n.z*r);
        }
        glEnd();
    }
}
inline void drawPyramid(Vec3 c, float r) {
    const float q[5][2] = {{-r,-r},{-r,r},{r,r},{r,-r},{-r,-r}};
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 4; i++) {
        float mx = (q[i][0]+q[i+1][0])/2, mz = (q[i][1]+q[i+1][1])/2;
        glNormal3f(mx/r, 0.5f, mz/r);
        glVertex3f(c.x+q[i][0], c.y-r, c.z+q[i][1]);
        glVertex3f(c.x+q[i+1][0], c.y-r, c.z+q[i+1][1]);
        glVertex3f(c.x, c.y+r, c.z);
    }
    glEnd();
}
// Package shapes: 0 = cube (red), 1 = ball (blue), 2 = pyramid (yellow)
const char* SHAPE[3] = {"CUBE", "BALL", "PYRAMID"};
inline void drawShape(int s, Vec3 c, float r) {
    if (s == 0)      { glColor3f(.95f,.3f,.25f); drawBox(c, {r,r,r}); }
    else if (s == 1) { glColor3f(.25f,.55f,1);   drawSphere(c, r*1.15f); }
    else             { glColor3f(1,.85f,.2f);    drawPyramid(c, r*1.2f); }
}
// 2D text (call inside an orthographic projection)
inline void text(float x, float y, float scale, const char* s) {
    static char buf[60000];
    int quads = stb_easy_font_print(0, 0, (char*)s, nullptr, buf, sizeof buf);
    glPushMatrix(); glTranslatef(x, y, 0); glScalef(scale, scale, 1);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, buf);
    glDrawArrays(GL_QUADS, 0, quads*4);
    glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
}

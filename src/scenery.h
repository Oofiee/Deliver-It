#pragma once
#include "gfx.h"
// Background decoration only (no collision). Positions come from the index, so they stay put.
inline void scaled(Vec3 c, Vec3 s, bool pyramid) {
    glPushMatrix(); glTranslatef(c.x, c.y, c.z); glScalef(s.x, s.y, s.z);
    if (pyramid) drawPyramid({0,0,0}, 1); else drawBox({0,0,0}, {1,1,1});
    glPopMatrix();
}
inline void drawScenery(int level, float t, Shader& sh, bool lit) {
    if (level == 0) {                       // space station: hull pillars and a planet
        for (int i = 0; i < 14; i++) {
            float x = (i%2 ? 17.f : -17.f), z = (i/2)*10.f - 8;
            glColor3f(.3f,.34f,.45f); drawBox({x,0,z}, {1.2f,9,1.2f});
            glColor3f(.2f,.8f,.9f);   drawBox({x,4,z}, {1.3f,.2f,1.3f});
        }
        glColor3f(.5f,.3f,.7f); drawSphere({45*std::cos(t*.15f + 2), 8, 18 + 45*std::sin(t*.15f + 2)}, 11);
    } else {                                // ice: snow field and peaks, fire: lava and volcanoes
        bool ice = level == 1;
        if (ice) glColor3f(.85f,.9f,1); else glColor3f(1,.3f + .08f*std::sin(t*2),0);
        drawBox({0,-12,30}, {70,.5f,80});
        for (int i = 0; i < 16; i++) {
            float x = (i%2 ? 1.f : -1.f) * (20 + (i*7)%9), z = (i/2)*11.f - 10, h = 8 + (i*5)%7;
            if (ice) glColor3f(.7f,.82f,.95f); else glColor3f(.22f,.12f,.1f);
            scaled({x, -12+h, z}, {h*.7f, h, h*.7f}, true);
        }
    }
    // stars, snowflakes or rising embers
    sh.set1i(sh.loc(sh.id, "lit"), 0);
    glPointSize(3); glBegin(GL_POINTS);
    if (level == 2) glColor3f(1,.7f,.2f); else glColor3f(1,1,1);
    for (int i = 0; i < 300; i++) {
        float x = (i*37)%81 - 40.f, z = (i*53)%97 - 20.f, y = (i*29)%31 - 8.f;
        if (level == 1) y = 22 - std::fmod(y + 8 + t*2, 31.f);
        if (level == 2) y = std::fmod(y + 8 + t*2.5f, 31.f) - 10;
        if (level == 0) {   // each star pulses at its own offset
            float glow = 0.55f + 0.45f * std::sin(t * 3 + i * 1.7f);
            glColor3f(glow, glow, glow);
        }
        glVertex3f(x, y, z);
    }
    glEnd();
    sh.set1i(sh.loc(sh.id, "lit"), lit);
}
// Logic gate symbol on a board, facing the approaching player (u = screen right, v = up)
inline void drawGateSign(int logic, float x, float y, float z, Shader& sh, bool lit) {
    bool isAnd = logic == 1 || logic == 3, bubble = logic >= 2;
    glColor3f(.08f,.08f,.12f); drawBox({x,y,z}, {1.1f,.7f,.1f});
    sh.set1i(sh.loc(sh.id, "lit"), 0);
    glColor3f(1,1,1); glLineWidth(4);
    auto v = [&](float u, float h) { glVertex3f(x-u, y+h, z-.15f); };
    glBegin(GL_LINE_STRIP);               // back of the gate
    for (int i = -8; i <= 8; i++) { float a = i*PI/16; v(-.5f + (isAnd ? 0 : .22f*std::cos(a)), .5f*std::sin(a)); }
    glEnd();
    for (int side : {-1, 1}) {            // top and bottom outline
        glBegin(GL_LINE_STRIP);
        if (isAnd) { v(-.5f, side*.5f); for (int i = 8; i >= 0; i--) { float a = i*PI/16; v(.5f*std::cos(a), side*.5f*std::sin(a)); } }
        else for (int i = 0; i <= 8; i++) { float a = i*PI/16; v(-.5f + std::sin(a), side*.5f*std::cos(a)); }
        glEnd();
    }
    glBegin(GL_LINES);                    // two inputs and one output
    for (int side : {-1, 1}) { v(-.9f, side*.25f); v(isAnd ? -.5f : -.32f, side*.25f); }
    v(bubble ? .74f : .5f, 0); v(.95f, 0);
    glEnd();
    if (bubble) {                         // NOT bubble for NOR / NAND
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 16; i++) v(.62f + .12f*std::cos(i*PI/8), .12f*std::sin(i*PI/8));
        glEnd();
    }
    sh.set1i(sh.loc(sh.id, "lit"), lit);
}

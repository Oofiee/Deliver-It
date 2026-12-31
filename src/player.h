#pragma once
#include "input.h"
#include "level.h"
const float BURN_RATE = 40.0f;   // HP lost per second
struct Player {
    Vec3 pos{0,0,-2}, vel;       // pos = feet
    std::vector<int> stack;      // indices of carried packages
    int ground = -1;             // platform index we stand on, -1 = airborne
    float facing = 0;
    float hp = 100, safe = 0;   // safe = no-damage time after a hit
    Box box() const { return {{pos.x, pos.y+0.8f, pos.z}, {0.4f, 0.8f, 0.4f}}; }

    // Push the player out of a solid along the axis just moved
    void resolve(const Box& s, int axis, int index, float prevY) {
        Box b = box();
        if (!b.hits(s)) return;
        float top = s.c.y + s.h.y, bottom = s.c.y - s.h.y;
        // standing exactly on a surface must not count as hitting its side
        if (axis != 1 && pos.y >= top - 0.01f) return;
        float sideX = s.c.x + (pos.x < s.c.x ? -1 : 1) * (s.h.x + b.h.x + 0.001f);
        float sideZ = s.c.z + (pos.z < s.c.z ? -1 : 1) * (s.h.z + b.h.z + 0.001f);
        if (axis == 0) pos.x = sideX;
        else if (axis == 2) pos.z = sideZ;
        else if (vel.y <= 0 && prevY >= top - 0.05f) { pos.y = top; vel.y = 0; ground = index; }
        else if (vel.y > 0 && prevY + 1.6f <= bottom + 0.05f) { pos.y = bottom - 1.6f; vel.y = 0; }
        else if (std::fabs(sideX - pos.x) < std::fabs(sideZ - pos.z)) pos.x = sideX;  // side contact
        else pos.z = sideZ;
    }
    void update(float dt, const Input& in, float yaw, Level& L, bool jumpPressed) {
        if (ground >= 0) pos.x += L.plats[ground].dx;   // ride moving platform
        // camera-relative WASD
        Vec3 f{std::sin(yaw), 0, std::cos(yaw)}, r{-f.z, 0, f.x};
        Vec3 wish = f * (float(in.held[FWD] - in.held[BACK]) - in.moveY) + r * (float(in.held[RIGHT] - in.held[LEFT]) + in.moveX);
        float len = std::hypot(wish.x, wish.z);
        if (len > 0) {
            wish = wish * (6.0f * std::fmin(len, 1.0f) / len);
            facing = std::atan2(wish.x, wish.z);
        }
        bool ice = ground >= 0 && L.plats[ground].kind == SLIPPERY;
        float grip = std::fmin(1.0f, dt * (ice ? 1.5f : 15.0f));
        vel.x += (wish.x - vel.x) * grip;
        vel.z += (wish.z - vel.z) * grip;
        // signature mechanic: every stacked package makes the jump lower
        if (jumpPressed && ground >= 0) vel.y = 10.0f - 0.35f * stack.size();
        vel.y -= 25.0f * dt;                             // gravity
        ground = -1;
        float move[3] = {vel.x*dt, vel.y*dt, vel.z*dt};
        float* coord[3] = {&pos.x, &pos.y, &pos.z};
        float prevY = pos.y;
        for (int axis : {0, 2, 1}) {
            *coord[axis] += move[axis];
            for (int i = 0; i < (int)L.plats.size(); i++)
                if (L.plats[i].gone <= 0) resolve(L.plats[i].box(), axis, i, prevY);
            for (auto& g : L.gates)
                if (!g.open) {
                    if (axis != 1) resolve(g.box(), axis, -1, prevY);
                }
        }
    }
};

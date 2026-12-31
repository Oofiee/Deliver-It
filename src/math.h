#pragma once
#include <cmath>
const float PI = 3.14159265f;
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vec3 operator-(Vec3 o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vec3 operator*(float s) const { return {x*s, y*s, z*s}; }
};
// Axis-aligned bounding box: centre c, half size h
struct Box {
    Vec3 c, h;
    bool hits(const Box& o) const {
        return std::fabs(c.x-o.c.x) < h.x+o.h.x && std::fabs(c.y-o.c.y) < h.y+o.h.y
            && std::fabs(c.z-o.c.z) < h.z+o.h.z;
    }
};
inline float flatDist(Vec3 a, Vec3 b) { return std::hypot(a.x-b.x, a.z-b.z); }

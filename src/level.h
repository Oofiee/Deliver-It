#pragma once
#include <vector>
#include "math.h"
enum Kind { NORMAL, MOVING, BRITTLE, SLIPPERY, ALTERNATING, CHECKPOINT };
enum Logic { OR, AND, NOR, NAND };
const char* LOGIC[4] = {"OR", "AND", "NOR", "NAND"};

struct Platform {
    float x, top, z, w, d; Kind kind;
    float cx = 0, dx = 0, stood = 0, gone = 0;   // runtime state
    bool hot = false;
    Box box() const { return {{cx, top-0.25f, z}, {w/2, 0.25f, d/2}}; }
    void update(float dt, float t) {
        float old = cx;
        cx = x + (kind == MOVING ? std::sin(t*1.1f)*3 : 0);
        dx = cx - old;
        hot = kind == ALTERNATING && std::fmod(t + z*0.25f, 5.0f) > 2.0f;
        if (gone > 0) { gone -= dt; if (gone <= 0) stood = 0; }
        else if (stood > 0) { stood += dt; if (stood > 0.7f) gone = 3; }
    }
};
struct Gate {
    float x, floor, z, w; Logic logic; int a, b; bool open;
    // Inputs A and B are true when that shape is being carried
    bool evaluate(bool A, bool B) const {
        switch (logic) {
            case OR:  return A || B;
            case AND: return A && B;
            case NOR: return !(A || B);
            default:  return !(A && B);
        }
    }
    Box box() const { return {{x, floor+2, z}, {w/2, 2, 0.2f}}; }
};
struct Package { int shape; Vec3 home, pos; int state; };   // 0 ground, 1 carried, 2 delivered
struct House { Vec3 pos; int shape, need, got; };
struct Rock { float x = 0, z = 0, floor = 0, timer = 99, y = -99; };

struct Level {
    const char* name; float timeLimit;
    std::vector<Platform> plats; std::vector<Gate> gates;
    std::vector<Package> packs; std::vector<House> houses; std::vector<Rock> rocks;
    void addPack(int s, float x, float z) { packs.push_back({s, {x,0,z}, {x,0,z}, 0}); }
};

// {x, top height, z, width, depth, kind}
inline Level makeLevel(int n) {
    Level L;
    if (n == 0) {
        L.name = "Level 1: Training HQ"; L.timeLimit = 120;
        L.plats = {{0,0,0,8,8,NORMAL}, {0,0,10,6,8,NORMAL}, {0,1,19,6,6,NORMAL},
                   {0,1,27,6,6,CHECKPOINT}, {0,1,37,14,8,NORMAL}};
        L.gates = {{0,0,10,6,OR,0,1}, {0,1,28,6,AND,0,1}};
        L.addPack(0,-2,2); L.addPack(1,2,2);
        L.houses = {{{-4,1,39},0,1,0}, {{4,1,39},1,1,0}};
    } else if (n == 1) {
        L.name = "Level 2: Ice"; L.timeLimit = 180;
        L.plats = {{0,0,0,10,8,NORMAL}, {0,0,10,6,8,SLIPPERY}, {0,.5f,17.5f,3,3,BRITTLE},
                   {2,1,22.5f,3,3,BRITTLE}, {0,1,29,8,6,CHECKPOINT}, {0,2,37,4,6,SLIPPERY},
                   {-2,2,44,3,3,BRITTLE}, {0,2,52,16,8,NORMAL}};
        L.gates = {{0,0,10,6,OR,0,2}, {2,1,30,4,AND,0,1}, {-2,1,30,4,NOR,0,1}};
        L.addPack(0,-3,2); L.addPack(1,0,2); L.addPack(2,3,2);
        L.houses = {{{-5,2,54},0,1,0}, {{0,2,54},1,1,0}, {{5,2,54},2,1,0}};
    } else {
        L.name = "Level 3: Fire"; L.timeLimit = 330;
        L.plats = {{0,0,0,12,8,NORMAL}, {0,.5f,8,4,4,ALTERNATING}, {0,1,14,4,4,ALTERNATING},
                   {0,1,21.5f,12,7,CHECKPOINT}, {0,1,29.5f,4,4,MOVING}, {0,1,37.5f,12,8,NORMAL},
                   {0,1.5f,46,4,4,ALTERNATING}, {0,2,54.5f,16,8,NORMAL}};
        // two lanes per wall: left (+x) and right (-x), split the packages wisely
        L.gates = {{3,1,22,6,OR,0,1},  {-3,1,22,6,NOR,0,1},
                   {3,1,38,6,AND,0,2}, {-3,1,38,6,NAND,0,2}};
        L.addPack(0,-4,2); L.addPack(0,-2,2); L.addPack(1,0,2); L.addPack(1,2,2); L.addPack(2,4,2);
        L.houses = {{{-5,2,56.5f},0,2,0}, {{0,2,56.5f},1,2,0}, {{5,2,56.5f},2,1,0}};
        L.rocks.resize(6);
    }
    for (auto& p : L.plats) p.cx = p.x;
    return L;
}

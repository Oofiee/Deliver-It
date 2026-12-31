#pragma once
#include <GLFW/glfw3.h>
enum Action { FWD, BACK, LEFT, RIGHT, JUMP, GRAB, DROP, PAUSE, CONFIRM, MENU,
              OVERLAY, CAP, HITBOX, LIGHT, RESTART, MUTE, ACTION_COUNT };
// Input mapping table: one key per action. Change keys here only.
const int KEYMAP[ACTION_COUNT] = {
    GLFW_KEY_W, GLFW_KEY_S, GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_SPACE, GLFW_KEY_E,
    GLFW_KEY_Q, GLFW_KEY_ESCAPE, GLFW_KEY_ENTER, GLFW_KEY_M,
    GLFW_KEY_F1, GLFW_KEY_F2, GLFW_KEY_F3, GLFW_KEY_L, GLFW_KEY_R, GLFW_KEY_N };
struct Input {
    bool held[ACTION_COUNT] = {}, pressed[ACTION_COUNT] = {};
    // held = key is down now; pressed = went down this frame only
    void poll(GLFWwindow* w) {
        for (int i = 0; i < ACTION_COUNT; i++) {
            bool down = glfwGetKey(w, KEYMAP[i]) == GLFW_PRESS;
            pressed[i] = down && !held[i];
            held[i] = down;
        }
    }
};

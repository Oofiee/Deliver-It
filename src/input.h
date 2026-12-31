#pragma once
#include <GLFW/glfw3.h>
enum Action
{
    FWD,
    BACK,
    LEFT,
    RIGHT,
    JUMP,
    GRAB,
    DROP,
    PAUSE,
    CONFIRM,
    MENU,
    OVERLAY,
    CAP,
    HITBOX,
    LIGHT,
    RESTART,
    MUTE,
    ACTION_COUNT
};
// Input mapping table: one key per action. Change keys here only.
const int KEYMAP[ACTION_COUNT] = {
    GLFW_KEY_W, GLFW_KEY_S, GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_SPACE, GLFW_KEY_E,
    GLFW_KEY_Q, GLFW_KEY_ESCAPE, GLFW_KEY_ENTER, GLFW_KEY_M,
    GLFW_KEY_F1, GLFW_KEY_F2, GLFW_KEY_F3, GLFW_KEY_L, GLFW_KEY_R, GLFW_KEY_N};

const int PADMAP[ACTION_COUNT] = {
    -1, -1, -1, -1,
    GLFW_GAMEPAD_BUTTON_A,
    GLFW_GAMEPAD_BUTTON_X,
    GLFW_GAMEPAD_BUTTON_B,

    GLFW_GAMEPAD_BUTTON_START,
    GLFW_GAMEPAD_BUTTON_A,
    GLFW_GAMEPAD_BUTTON_BACK,
    -1, -1, -1, -1,
    GLFW_GAMEPAD_BUTTON_Y,
    -1};

struct Input
{
    bool held[ACTION_COUNT] = {}, pressed[ACTION_COUNT] = {};
    float moveX = 0, moveY = 0, lookX = 0, lookY = 0;

    void poll(GLFWwindow *w)
    {
        GLFWgamepadstate pad;
        bool has = false;
        for (int j = GLFW_JOYSTICK_1; j <= GLFW_JOYSTICK_LAST && !has; j++)
            has = glfwGetGamepadState(j, &pad);
        auto axis = [&](int a) { // dead zone stops stick drift
            float v = has ? pad.axes[a] : 0.0f;
            return (v > 0.2f || v < -0.2f) ? v : 0.0f;
        };
        moveX = axis(GLFW_GAMEPAD_AXIS_LEFT_X);
        moveY = axis(GLFW_GAMEPAD_AXIS_LEFT_Y);
        lookX = axis(GLFW_GAMEPAD_AXIS_RIGHT_X);
        lookY = axis(GLFW_GAMEPAD_AXIS_RIGHT_Y);
        for (int i = 0; i < ACTION_COUNT; i++)
        {
            bool down = glfwGetKey(w, KEYMAP[i]) == GLFW_PRESS || (has && PADMAP[i] >= 0 && pad.buttons[PADMAP[i]]);
            pressed[i] = down && !held[i];
            held[i] = down;
        }
    }
};

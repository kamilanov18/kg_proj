#pragma once
#include "InputBase.h"
#include "EventList.h"
#include <GLFW/glfw3.h>

class MouseAndKeyboardInput : public InputBase {
public:
    MouseAndKeyboardInput(GLFWwindow* window, EventList& events);
    void Update() override;

private:
    void HandleMouseMovement();
    void HandleKeyboardInput(float deltaTime);
    void HandleButtons();

    GLFWwindow* window;

    double lastCursorX = 0.0;
    double lastCursorY = 0.0;
    double lastTime = 0.0;

    float throttle = 0.0f;  // 0..1

    float lastThrottle = 0.0f;
    bool leftMouseWasDown = false, rightMouseWasDown = false, targetKeyWasDown = false;

    static constexpr float kMouseSensitivity = 0.02f;  // pixels -> -1..1
    static constexpr float kThrottleSpeed = 0.5f;      // full range 2 seconds
};

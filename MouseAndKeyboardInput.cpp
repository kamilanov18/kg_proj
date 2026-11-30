#include "MouseAndKeyboardInput.h"
#include <algorithm>

MouseAndKeyboardInput::MouseAndKeyboardInput(GLFWwindow* window, EventList& events)
    : InputBase(events), window(window)
{
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

    glfwSetInputMode(window, GLFW_STICKY_KEYS, GLFW_TRUE);
    glfwSetInputMode(window, GLFW_STICKY_MOUSE_BUTTONS, GLFW_TRUE);

    glfwGetCursorPos(window, &lastCursorX, &lastCursorY);
    lastTime = glfwGetTime();
}

void MouseAndKeyboardInput::Update()
{
    const double now = glfwGetTime();
    const float deltaTime = static_cast<float>(now - lastTime);
    lastTime = now;

    HandleKeyboardInput(deltaTime);
    HandleButtons();
}

void MouseAndKeyboardInput::HandleMouseMovement()
{
    double x, y;
    glfwGetCursorPos(window, &x, &y);

    const float dx = static_cast<float>(x - lastCursorX);
    const float dy = static_cast<float>(y - lastCursorY);
    lastCursorX = x;
    lastCursorY = y;

    axes.yaw = std::clamp(dx * kMouseSensitivity, -1.0f, 1.0f);
    axes.pitch = std::clamp(-dy * kMouseSensitivity, -1.0f, 1.0f);
}

void MouseAndKeyboardInput::HandleKeyboardInput(float deltaTime)
{
    auto down = [this](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    auto axis = [&](int negativeKey, int positiveKey)
        {
            return (down(positiveKey) ? 1.0f : 0.0f) - (down(negativeKey) ? 1.0f : 0.0f);
        };

    axes.pitch = axis(GLFW_KEY_S, GLFW_KEY_W);   
    axes.roll = axis(GLFW_KEY_A, GLFW_KEY_D);   
    axes.yaw = axis(GLFW_KEY_Q, GLFW_KEY_E);   

    if (down(GLFW_KEY_LEFT_SHIFT) || down(GLFW_KEY_RIGHT_SHIFT))
        throttle += kThrottleSpeed * deltaTime;
    if (down(GLFW_KEY_LEFT_CONTROL) || down(GLFW_KEY_RIGHT_CONTROL))
        throttle -= kThrottleSpeed * deltaTime;
    throttle = std::clamp(throttle, 0.0f, 1.0f);
    SendIfChanged(events.GetThrottleChangedEvent(), throttle, lastThrottle);
}

void MouseAndKeyboardInput::HandleButtons()
{
    axes.fire = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

    axes.fireSecondary = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

    if (PressedThisFrame(glfwGetKey(window, GLFW_KEY_TAB), targetKeyWasDown))
        events.GetTargetChangedEvent().Invoke();
}

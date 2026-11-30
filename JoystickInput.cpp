#include "JoystickInput.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

JoystickInput::JoystickInput(EventList& events)
    : InputBase(events)
{
    EnsureConnected();
}

void JoystickInput::Update()
{
    if (!EnsureConnected())
        return;

    int axisCount = 0, buttonCount = 0;
    const float* rawAxes = glfwGetJoystickAxes(jid, &axisCount);
    const unsigned char* buttons = glfwGetJoystickButtons(jid, &buttonCount);

    if (!rawAxes || !buttons) {
        OnDisconnected();
        return;
    }

    HandleAxes(rawAxes, axisCount);
    HandleButtons(buttons, buttonCount);
}

bool JoystickInput::EnsureConnected()
{
    if (jid != -1) {
        if (glfwJoystickPresent(jid))
            return true;
        OnDisconnected();
    }

    int fallback = -1;
    for (int i = GLFW_JOYSTICK_1; i <= GLFW_JOYSTICK_LAST; ++i) {
        if (!glfwJoystickPresent(i))
            continue;
        if (std::strcmp(glfwGetJoystickGUID(i), kPreferredGuid) == 0) {
            fallback = i;
            break;
        }
        if (fallback == -1)
            fallback = i;
    }

    if (fallback == -1)
        return false;

    jid = fallback;
    std::printf("Joystick connected: jid=%d \"%s\" [%s]\n", jid, glfwGetJoystickName(jid), glfwGetJoystickGUID(jid));
    return true;
}

void JoystickInput::OnDisconnected()
{
    std::printf("Joystick disconnected\n");
    jid = -1;

    axes = {};  // release the stick; ActionManager sends the change
    fireWasDown = secondaryWasDown = targetWasDown = false;
}

void JoystickInput::HandleAxes(const float* rawAxes, int count)
{
    if (count <= kAxisThrottle)
        return;  // not the device we expect

    const float roll = ApplyDeadzone(rawAxes[kAxisX], kDeadzone);
    float pitch = ApplyDeadzone(rawAxes[kAxisY], kDeadzone);
    if (kInvertPitch) pitch = -pitch;

    // -1..1 wheel -> 0..1 throttle,
    float wheel = rawAxes[kAxisThrottle];
    if (kInvertThrottle) wheel = -wheel;
    const float throttle = std::clamp((wheel + 1.0f) * 0.5f, 0.0f, 1.0f);

    axes.roll = roll;
    axes.pitch = pitch;
    SendIfChanged(events.GetThrottleChangedEvent(), throttle, lastThrottle, kAxisEpsilon);
}

void JoystickInput::HandleButtons(const unsigned char* buttons, int count)
{
    auto isDown = [&](int index) { return index < count && buttons[index] == GLFW_PRESS; };

    axes.fire = isDown(kButtonTrigger);

    axes.fireSecondary = isDown(kButtonSecondary);
    if (PressedThisFrame(isDown(kButtonTarget), targetWasDown))
        events.GetTargetChangedEvent().Invoke();

    float yaw = 0.0f;
    if (isDown(kButtonYawLeft))  yaw -= 1.0f;
    if (isDown(kButtonYawRight)) yaw += 1.0f;
    axes.yaw = yaw;
}

float JoystickInput::ApplyDeadzone(float value, float deadzone)
{
    const float magnitude = std::abs(value);
    if (magnitude < deadzone)
        return 0.0f;
    return std::copysign((magnitude - deadzone) / (1.0f - deadzone), value);
}

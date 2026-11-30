#pragma once
#include <GLFW/glfw3.h>
#include <cmath>
#include "EventList.h"

class InputBase {
public:
    struct AxisState {
        float pitch = 0.0f;
        float yaw = 0.0f;
        float roll = 0.0f;
        bool fire = false;
        bool fireSecondary = false;
    };

    virtual ~InputBase() = default;
    virtual void Update() = 0;
    const AxisState& GetAxes() const { return axes; }
protected:
    explicit InputBase(EventList& events) : events(events) {}

    static bool PressedThisFrame(bool isDown, bool& wasDown)
    {
        const bool pressed = isDown && !wasDown;
        wasDown = isDown;
        return pressed;
    }

    static void SendIfChanged(Event<void(float)>& event, float value, float& lastSent, float epsilon = 0.0f)
    {
        const bool backToZero = (value == 0.0f && lastSent != 0.0f);
        if (!backToZero && std::abs(value - lastSent) <= epsilon)
            return;
        lastSent = value;
        event.Invoke(value);
    }

    EventList& events;
    AxisState axes;
};

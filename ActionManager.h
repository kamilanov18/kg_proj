#pragma once
#include "InputBase.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
#include "EventList.h"

class ActionManager {
public:
    ActionManager(std::vector<std::unique_ptr<InputBase>> inputs, EventList& events)
        : inputs(std::move(inputs)), events(events) {
    }

    void Update()
    {
        InputBase::AxisState total;
        for (auto& in : inputs) {
            in->Update();
            const auto& a = in->GetAxes();
            total.pitch += a.pitch;
            total.yaw += a.yaw;
            total.roll += a.roll;
            total.fire = total.fire || a.fire;     
            total.fireSecondary = total.fireSecondary || a.fireSecondary;
        }

        SendIfChanged(events.GetPitchChangedEvent(), std::clamp(total.pitch, -1.0f, 1.0f), lastPitch);
        SendIfChanged(events.GetYawChangedEvent(), std::clamp(total.yaw, -1.0f, 1.0f), lastYaw);
        SendIfChanged(events.GetRollChangedEvent(), std::clamp(total.roll, -1.0f, 1.0f), lastRoll);

        if (total.fire != lastFire) {               
            lastFire = total.fire;
            events.GetMainWeaponHeldEvent().Invoke(total.fire);
        }

        if (total.fireSecondary != lastFireSecondary) {
            lastFireSecondary = total.fireSecondary;
            events.GetSecondaryWeaponHeldEvent().Invoke(total.fireSecondary);
        }

    }

private:
    static void SendIfChanged(Event<void(float)>& event, float value, float& lastSent)
    {
        constexpr float kEpsilon = 0.001f;
        const bool backToZero = (value == 0.0f && lastSent != 0.0f);
        if (!backToZero && std::abs(value - lastSent) <= kEpsilon)
            return;
        lastSent = value;
        event.Invoke(value);
    }

    std::vector<std::unique_ptr<InputBase>> inputs;
    EventList& events;
    float lastPitch = 0.0f, lastYaw = 0.0f, lastRoll = 0.0f;
    bool lastFire = false;
    bool lastFireSecondary = false;
};

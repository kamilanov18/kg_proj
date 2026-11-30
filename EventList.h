#pragma once
#include "Event.hpp"

class EventList {
public:
	Event<void(float)>& GetYawChangedEvent() { return yawChangedEvent; }
	Event<void(float)>& GetPitchChangedEvent() { return pitchChangedEvent; }
	Event<void(float)>& GetRollChangedEvent() { return rollChangedEvent; }
	Event<void(float)>& GetThrottleChangedEvent() { return throttleChangedEvent; }
	Event<void()>& GetMainWeaponFiredEvent() { return mainWeaponFiredEvent; }
	Event<void(bool)>& GetSecondaryWeaponHeldEvent() { return secondaryWeaponHeldEvent; }
	Event<void()>& GetTargetChangedEvent() { return targetChangedEvent; }
	Event<void(bool)>& GetMainWeaponHeldEvent() { return mainWeaponHeldEvent; }
private:
	Event<void(float)> yawChangedEvent;
	Event<void(float)> pitchChangedEvent;
	Event<void(float)> rollChangedEvent;
	Event<void(float)> throttleChangedEvent;
	Event<void()> mainWeaponFiredEvent;
	Event<void(bool)> secondaryWeaponHeldEvent;
	Event<void()> targetChangedEvent;
	Event<void(bool)> mainWeaponHeldEvent;
};
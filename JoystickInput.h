#pragma once
#include "InputBase.h"

class JoystickInput : public InputBase {
public:
	explicit JoystickInput(EventList& events);
	void Update() override;
private:
    bool EnsureConnected();      
    void OnDisconnected();
    void HandleAxes(const float* rawAxes, int count);
    void HandleButtons(const unsigned char* buttons, int count);

    static float ApplyDeadzone(float value, float deadzone);

    int jid = -1;

    float lastThrottle = -1.0f;
    bool fireWasDown = false, secondaryWasDown = false, targetWasDown = false;

    static constexpr const char* kPreferredGuid = "030000006d04000014c2000000000000";

    static constexpr int kAxisX = 0;  
    static constexpr int kAxisY = 1;  
    static constexpr int kAxisThrottle = 2;  

    static constexpr int kButtonTrigger = 0;  
    static constexpr int kButtonSecondary = 2;  
    static constexpr int kButtonTarget = 1;  
    static constexpr int kButtonYawLeft = 7;  
    static constexpr int kButtonYawRight = 8;  

    static constexpr bool kInvertPitch = false;  
    static constexpr bool kInvertThrottle = true;   

    static constexpr float kDeadzone = 0.10f;
    static constexpr float kAxisEpsilon = 0.005f; 

};
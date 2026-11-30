#pragma once
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// Shared orientation helpers (Y-up, -Z forward, right-handed).
// + pitch = nose up, + yaw = nose left, + roll = bank left.
namespace flight {
    inline const glm::vec3 kUp(0.0f, 1.0f, 0.0f);
    inline const glm::vec3 kRight(1.0f, 0.0f, 0.0f);
    inline const glm::vec3 kForward(0.0f, 0.0f, -1.0f);
    inline const glm::vec3 kBack(0.0f, 0.0f, 1.0f);

    // (pitch, yaw, roll) in radians, applied yaw -> pitch -> roll.
    inline glm::quat QuatFromEuler(const glm::vec3& rot)
    {
        return glm::angleAxis(rot.y, kUp)
             * glm::angleAxis(rot.x, kRight)
             * glm::angleAxis(rot.z, kBack);
    }

    // Inverse of QuatFromEuler. pitch in [-pi/2, pi/2], yaw and roll in [-pi, pi].
    // Only use for reading/display: it is imprecise near +-90 deg pitch (gimbal lock).
    inline glm::vec3 EulerFromQuat(const glm::quat& q)
    {
        glm::mat3 m = glm::mat3_cast(q); // m[col][row]
        float pitch = std::asin(std::clamp(-m[2][1], -1.0f, 1.0f));
        float yaw   = std::atan2(m[2][0], m[2][2]);
        float roll  = std::atan2(m[0][1], m[1][1]);
        return glm::vec3(pitch, yaw, roll);
    }
}

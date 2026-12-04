#pragma once
#include <algorithm>
#include <cmath>

namespace Combat {
struct AimVector { float x, y, z; };
struct AimCorrection { float x = 0, y = 0; };
inline float Dot(AimVector a, AimVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
// Corrections are mouse counts, like the existing right-stick camera mapping.
// Rate damping depends on elapsed time; never consume a long pause as one step.
inline AimCorrection TrackTarget(AimVector right, AimVector up, AimVector forward,
    AimVector eye, AimVector target, float seconds, float degreesPerCount,
    float reticleUpOverDepth = 0) {
    AimVector delta{target.x-eye.x, target.y-eye.y, target.z-eye.z};
    const float horizontal = Dot(delta, right), vertical = Dot(delta, up);
    const float depth = Dot(delta, forward), distanceSq = Dot(delta, delta);
    if (!std::isfinite(horizontal) || !std::isfinite(vertical) || !std::isfinite(depth) ||
        !std::isfinite(distanceSq) || !std::isfinite(seconds) ||
        !std::isfinite(degreesPerCount) || !std::isfinite(reticleUpOverDepth) ||
        distanceSq < .01f || seconds <= 0 ||
        degreesPerCount <= .001f) return {};
    constexpr float degrees = 57.295779513f;
    float yaw = std::atan2(horizontal, depth)*degrees;
    // Native on-foot crosshair ray is forward + .14*up (004924B8..00492550),
    // not the camera centre. Correct its angular bias, not the enemy height.
    float pitch = (std::atan2(vertical, std::hypot(horizontal, depth)) -
        std::atan(reticleUpOverDepth))*degrees;
    if (std::abs(yaw) < .25f) yaw = 0;
    if (std::abs(pitch) < .25f) pitch = 0;
    const float gain = (1-std::exp(-8*(std::min)(seconds, .05f))) / degreesPerCount;
    // Measured native response: positive X and Y counts rotate the forward
    // vector toward negative camera-right and camera-up respectively.
    return {std::clamp(-yaw*gain, -12.f, 12.f), std::clamp(-pitch*gain, -12.f, 12.f)};
}
}

#pragma once
#include "Combat.h"
#include "InputMapping.h"
#include "AimMath.h"
#include <cstdio>

// Camera tracking never writes actor aim flags or commands.
namespace Combat {
// Signs measured in pc-camera-calibration captures.
inline int lockedId = -1;
inline bool lockWasDown = false;
inline bool aimFaulted = false;
inline uintptr_t cameraOwner = 0;
inline uintptr_t cameraActor = 0;
inline DWORD cameraSample = 0;
inline bool logTarget = false;
inline bool ValidTarget(uintptr_t actor) {
    if (!actor || !Field<BYTE>(actor, 4) || Field<DWORD>(actor, 0x48) ||
        Field<float>(actor, 0x9C) <= 0 || !Field<uintptr_t>(actor, 0x29C)) return false;
    using IsKind = bool(__thiscall*)(void*, unsigned);
    return reinterpret_cast<IsKind>(Field<uintptr_t>(Field<uintptr_t>(actor, 0), 0x10))(
        reinterpret_cast<void*>(actor), 7);
}

inline void ReleaseCameraLock() {
    lockedId = -1; lockWasDown = false; cameraSample = 0; cameraOwner = 0; cameraActor = 0;
    logTarget = false;
}
inline void ApplyCamera(float* state, RetroInput::Torrente3::Context context) {
    using namespace RetroInput::Torrente3;
    if (aimFaulted || (context != Context::OnFoot && context != Context::OnFootFork) ||
        !(buttons & XINPUT_GAMEPAD_RIGHT_SHOULDER)) { ReleaseCameraLock(); return; }
    const auto owner = reinterpret_cast<uintptr_t>(state)-0x50;
    const auto actor = Field<uintptr_t>(owner, 0x238);
    if (!actor || Field<uintptr_t>(actor, 0x298) ||
        Field<BYTE>(owner, 0xC19) || Field<DWORD>(actor, 0x48) ||
        !(Field<float>(actor, 0x9C) > 0)) { ReleaseCameraLock(); return; }
    const auto weapon = Field<uintptr_t>(actor, 0x128);
    using IsKind = bool(__thiscall*)(void*, unsigned);
    const auto weaponType = weapon ? Field<DWORD>(weapon, 0x148) : 0;
    // Live held-suitcase capture: type11h, vtable00610748. Like forks, it
    // does not pass the gun-kind check but should use the same camera assist.
    // No weapon: native picker uses its default range; RB tracks for fighting.
    if (weapon && weaponType != ForkWeaponType && weaponType != SuitcaseWeaponType &&
        !reinterpret_cast<IsKind>(Field<uintptr_t>(Field<uintptr_t>(weapon, 0), 0x10))(
            reinterpret_cast<void*>(weapon), 0x1E)) { ReleaseCameraLock(); return; }
    const auto cameraEntity = Field<uintptr_t>(owner, 0x23C);
    if (!cameraEntity) { ReleaseCameraLock(); return; }
    using ActiveState = uintptr_t(__thiscall*)(void*);
    const auto chase = reinterpret_cast<ActiveState>(0x0045DA40)(reinterpret_cast<void*>(cameraEntity));
    // Only the native ShooterChaseCam mouse-look consumer, not cutscene cameras.
    if (!chase || Field<DWORD>(chase, 0xC) != 0xDF ||
        Field<uintptr_t>(chase, 0x6C) != owner || Field<uintptr_t>(chase, 0xE0)) {
        ReleaseCameraLock(); return;
    }
    if (cameraOwner != owner || cameraActor != actor) {
        ReleaseCameraLock(); cameraOwner = owner; cameraActor = actor;
    }
    const DWORD now = GetTickCount();
    const float seconds = cameraSample ? (now-cameraSample)*.001f : 1.f/60;
    cameraSample = now;
    if (!lockWasDown) {
        const auto controller = Field<uintptr_t>(owner, 0x25C);
        if (!controller || Field<uintptr_t>(controller, 0x4C) != owner ||
            Field<uintptr_t>(Field<uintptr_t>(controller, 0), 0x14) != 0x00491170) {
            ReleaseCameraLock(); return;
        }
        using Pick = uintptr_t(__thiscall*)(void*);
        const auto candidate = reinterpret_cast<Pick>(0x00491020)(reinterpret_cast<void*>(controller));
        lockedId = ValidTarget(candidate) && candidate != actor ? Field<int>(candidate, 0x18) : -1;
        if (logger) logger(lockedId >= 0 ? "Combat: RB camera tracking target acquired.\n" :
            "Combat: RB camera tracking found no eligible target.\n");
        lockWasDown = true;
        logTarget = lockedId >= 0;
    }
    using Resolve = uintptr_t(__thiscall*)(void*, int);
    const auto target = lockedId >= 0 ? reinterpret_cast<Resolve>(0x00414730)(
        *reinterpret_cast<void**>(0x0065AB30), lockedId) : 0;
    if (!ValidTarget(target) || target == actor || Field<int>(target, 0x18) != lockedId ||
        lockedId == Field<int>(actor, 0x18)) { lockedId = -1; return; }
    // 0049B22A uses actor+188 as its aiming frame. Read it directly rather
    // than the virtual getter's alternate controlled-camera-position branch.
    const auto aimFrame = Field<uintptr_t>(target, 0x188);
    if (!aimFrame) { lockedId = -1; return; }
    using FrameMatrix = uintptr_t(__cdecl*)(void*);
    const auto aimMatrix = reinterpret_cast<FrameMatrix>(0x005B5EC0)(reinterpret_cast<void*>(aimFrame));
    if (!aimMatrix) { lockedId = -1; return; }
    const auto point = Field<AimVector>(aimMatrix, 0x30);
    using WorldMatrix = uintptr_t(__thiscall*)(void*);
    const auto matrix = reinterpret_cast<WorldMatrix>(0x00431370)(reinterpret_cast<void*>(cameraEntity));
    if (!matrix) return;
    const auto eye = Field<AimVector>(matrix, 0x30);
    const auto forward = Field<AimVector>(matrix, 0x20);
    // This is a forward-view assist. Losing a target behind the view must not
    // cause a full camera orbit or automatically acquire another target.
    if (!(Dot({point.x-eye.x, point.y-eye.y, point.z-eye.z}, forward) > 0)) {
        lockedId = -1;
        if (logger) logger("Combat: tracking released; target behind camera.\n");
        return;
    }
    const auto flags = Field<DWORD>(cameraEntity, 0x9C);
    // Exact sensitivity factors and inversion branches from 004F8100.
    float scale = (*reinterpret_cast<const float*>(0x00638CC4)*15.f + .5f)*.081f;
    if (!(flags & 4)) scale *= .5f;
    auto correction = TrackTarget(Field<AimVector>(matrix, 0), Field<AimVector>(matrix, 0x10),
        forward, eye, point, seconds, scale,
        weapon ? *reinterpret_cast<const float*>(0x0060B610) : 0.f); // No crosshair while unarmed.
    if (flags & 1) correction.x = -correction.x;
    if ((flags & 2) || *reinterpret_cast<const BYTE*>(0x00761EA8)) correction.y = -correction.y;
    // Native flags bit2 disables pitch input entirely.
    if (flags & 4) correction.y = 0;
    if (logTarget && logger) {
        char message[220]{};
        std::snprintf(message, sizeof(message),
            "Combat: tracking NPC id=%d player=%d point=(%.1f,%.1f,%.1f) counts=(%.2f,%.2f).\n",
            lockedId, Field<int>(actor, 0x18), point.x, point.y, point.z, correction.x, correction.y);
        logger(message); logTarget = false;
    }
    state[static_cast<unsigned>(Action::CameraX)/sizeof(float)] = correction.x;
    state[static_cast<unsigned>(Action::CameraY)/sizeof(float)] = correction.y;
}
}

#pragma once
#include <Windows.h>
#include <Xinput.h>
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace RetroInput::Torrente3 {
enum class Context { Menu, OnFoot, Vehicle, Map, OnFootFork };
// A controller Y/Triangle press consumed by a menu remains a UI action
// until a real release is observed. Filter only Y in gameplay; other inputs
// and native keyboard/mouse samples are untouched.
class MenuCancelGate {
public:
    XINPUT_GAMEPAD Filter(XINPUT_GAMEPAD pad, Context context) {
        const bool held = (pad.wButtons & XINPUT_GAMEPAD_Y) != 0;
        if (!held) awaitingRelease_ = false;
        else if (context == Context::Menu || context == Context::Map)
            awaitingRelease_ = true;
        else if (awaitingRelease_)
            pad.wButtons &= static_cast<WORD>(~XINPUT_GAMEPAD_Y);
        return pad;
    }
private:
    bool awaitingRelease_ = false;
};
inline constexpr unsigned ForkWeaponType = 0x10;
inline constexpr unsigned SuitcaseWeaponType = 0x11;

// Byte offsets in the action block produced by English Torrente3.exe 004A4F80.
// The engine keeps previous-frame values at the same offsets + 0xF0.
enum class Action : unsigned {
    MoveX = 0x04, MoveY = 0x08,
    MoveRight = 0x0C, MoveLeft = 0x10, MoveForward = 0x14, MoveBack = 0x18,
    CameraX = 0x1C, CameraY = 0x20,
    Punch = 0x24, Kick = 0x28, Shoot = 0x2C, Crouch = 0x30,
    Pause = 0x34, VehicleTarget = 0x3C, LookBehind = 0x44,
    DrivingCamera = 0x4C, NextWeapon = 0x50, PreviousWeapon = 0x54,
    Use = 0x60, Accelerate = 0x64, Brake = 0x68, Handbrake = 0x6C,
    SteerLeft = 0x70, SteerRight = 0x74, Radio = 0x78,
    Confirm = 0x7C, Cancel = 0x80, MenuDelete = 0x84, Map = 0x88, Inventory = 0x8C,
    MouseLeft = 0x98, MouseRight = 0x9C,
    MenuUp = 0xA0, MenuDown = 0xA4, MenuLeft = 0xA8, MenuRight = 0xAC
};
inline constexpr std::size_t ActionFloatCount = 0x1E4 / sizeof(float);

inline float Axis(SHORT value, SHORT deadzone)
{
    const float magnitude = std::abs(static_cast<float>(value));
    if (magnitude <= deadzone) return 0;
    const float limit = value < 0 ? 32768.0f : 32767.0f;
    return std::copysignf((magnitude - deadzone) / (limit - deadzone), value);
}

// The caller supplies a verified context. Keeping the context decision outside
// mapping prevents an accelerator press also firing the on-foot weapon.
inline void Apply(float* state, const XINPUT_GAMEPAD& pad, Context context,
    float cameraCounts = 12.0f)
{
    if (!state) return;
    auto down = [&](WORD button) { return (pad.wButtons & button) != 0; };
    auto set = [&](Action action, float value) {
        state[static_cast<unsigned>(action) / sizeof(float)] = value;
    };
    const float lx = Axis(pad.sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    const float ly = Axis(pad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    const float rx = Axis(pad.sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
    const float ry = Axis(pad.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);

    // Replace only mapped current-frame controls. The engine already copied
    // their previous values; overwriting history would break pressed/released.
    constexpr Action controlled[] = {
        Action::MoveX, Action::MoveY, Action::MoveRight, Action::MoveLeft,
        Action::MoveForward, Action::MoveBack, Action::CameraX, Action::CameraY,
        Action::Punch, Action::Kick, Action::Shoot, Action::Crouch, Action::Pause,
        Action::VehicleTarget, Action::LookBehind, Action::DrivingCamera,
        Action::NextWeapon, Action::PreviousWeapon, Action::Use,
        Action::Accelerate, Action::Brake, Action::Handbrake,
        Action::SteerLeft, Action::SteerRight, Action::Radio,
        Action::Confirm, Action::Cancel, Action::MenuDelete, Action::Map, Action::Inventory,
        Action::MouseLeft, Action::MouseRight,
        Action::MenuUp, Action::MenuDown, Action::MenuLeft, Action::MenuRight
    };
    for (const auto action : controlled) set(action, 0);

    set(Action::Pause, down(XINPUT_GAMEPAD_START));
    // Native P binding: 004A4C4F -> 004A5E66, action +8Ch.
    set(Action::Inventory, down(XINPUT_GAMEPAD_BACK));
    if (context == Context::Map) {
        // Sticks update the native map view directly; they must never click UI.
        set(Action::Confirm, down(XINPUT_GAMEPAD_A));
        set(Action::MouseLeft, down(XINPUT_GAMEPAD_A));
        set(Action::Cancel, down(XINPUT_GAMEPAD_Y));
        return;
    }
    if (context == Context::Menu) {
        const float pointerX = lx != 0 ? lx :
            (down(XINPUT_GAMEPAD_DPAD_RIGHT) ? 1.0f : 0.0f) - (down(XINPUT_GAMEPAD_DPAD_LEFT) ? 1.0f : 0.0f);
        const float pointerY = ly != 0 ? ly :
            (down(XINPUT_GAMEPAD_DPAD_UP) ? 1.0f : 0.0f) - (down(XINPUT_GAMEPAD_DPAD_DOWN) ? 1.0f : 0.0f);
        set(Action::CameraX, pointerX * cameraCounts);
        set(Action::CameraY, -pointerY * cameraCounts);
        set(Action::MouseLeft, down(XINPUT_GAMEPAD_A));
        set(Action::Confirm, down(XINPUT_GAMEPAD_A));
        set(Action::Cancel, down(XINPUT_GAMEPAD_Y));
        set(Action::MenuDelete, down(XINPUT_GAMEPAD_X));
        set(Action::MenuUp, down(XINPUT_GAMEPAD_DPAD_UP) || ly > 0.5f);
        set(Action::MenuDown, down(XINPUT_GAMEPAD_DPAD_DOWN) || ly < -0.5f);
        set(Action::MenuLeft, down(XINPUT_GAMEPAD_DPAD_LEFT) || lx < -0.5f);
        set(Action::MenuRight, down(XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 0.5f);
        return;
    }

    set(Action::Use, down(XINPUT_GAMEPAD_Y));
    set(Action::Map, pad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
    set(Action::LookBehind, pad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);

    if (context == Context::Vehicle) {
        // Driving also consumes the shared horizontal movement channel.
        set(Action::MoveX, lx);
        set(Action::MoveLeft, (std::max)(-lx, 0.0f));
        set(Action::MoveRight, (std::max)(lx, 0.0f));
        set(Action::Accelerate, (std::max)(down(XINPUT_GAMEPAD_A) ? 1.0f : 0.0f, (std::max)(ry, 0.0f)));
        set(Action::Brake, (std::max)(down(XINPUT_GAMEPAD_X) ? 1.0f : 0.0f, (std::max)(-ry, 0.0f)));
        set(Action::SteerLeft, (std::max)(-lx, 0.0f));
        set(Action::SteerRight, (std::max)(lx, 0.0f));
        set(Action::Handbrake, down(XINPUT_GAMEPAD_B));
        set(Action::Shoot, down(XINPUT_GAMEPAD_LEFT_SHOULDER));
        set(Action::VehicleTarget, down(XINPUT_GAMEPAD_RIGHT_SHOULDER));
        set(Action::DrivingCamera, down(XINPUT_GAMEPAD_RIGHT_THUMB));
        set(Action::Radio, down(XINPUT_GAMEPAD_DPAD_LEFT) || down(XINPUT_GAMEPAD_DPAD_RIGHT));
        set(Action::CameraX, rx * cameraCounts);
        return;
    }

    set(Action::MoveX, lx);
    set(Action::MoveY, -ly); // Engine's W direction is negative.
    set(Action::MoveRight, (std::max)(lx, 0.0f));
    set(Action::MoveLeft, (std::max)(-lx, 0.0f));
    set(Action::MoveForward, (std::max)(ly, 0.0f));
    set(Action::MoveBack, (std::max)(-ly, 0.0f));
    set(Action::CameraX, rx * cameraCounts);
    set(Action::CameraY, -ry * cameraCounts);
    // The PC's punch channel also releases a held fork. In that context use
    // the PS2 shoot button, and suppress kick so it cannot compete with throwing.
    const bool forkHeld = context == Context::OnFootFork;
    set(Action::Punch, down(forkHeld ? XINPUT_GAMEPAD_A : XINPUT_GAMEPAD_B));
    set(Action::Kick, !forkHeld && down(XINPUT_GAMEPAD_A));
    set(Action::Shoot, down(XINPUT_GAMEPAD_A));
    set(Action::Crouch, down(XINPUT_GAMEPAD_LEFT_SHOULDER));
    set(Action::NextWeapon, down(XINPUT_GAMEPAD_DPAD_UP));
    set(Action::PreviousWeapon, down(XINPUT_GAMEPAD_DPAD_DOWN));
    // Square/X uses the late blocking hook; RB uses the camera tracking adapter.
}
inline void FreezeListPointer(float* state) {
    if (!state) return;
    for (auto action : {Action::CameraX, Action::CameraY, Action::MouseLeft, Action::MouseRight})
        state[static_cast<unsigned>(action) / sizeof(float)] = 0;
}
inline void ApplyUiOverlay(float* state, const XINPUT_GAMEPAD& pad, Context context) {
    if (!state) return;
    const auto set = [&](Action action, float value) {
        state[static_cast<unsigned>(action) / sizeof(float)] = value;
    };
    const auto down = [&](WORD button) { return (pad.wButtons & button) != 0; };
    const bool navigate = context != Context::Map;
    const float lx = Axis(pad.sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    const float ly = Axis(pad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    set(Action::Confirm, down(XINPUT_GAMEPAD_A));
    set(Action::Cancel, down(XINPUT_GAMEPAD_Y));
    set(Action::MenuUp, navigate && (down(XINPUT_GAMEPAD_DPAD_UP) || ly > 0.5f));
    set(Action::MenuDown, navigate && (down(XINPUT_GAMEPAD_DPAD_DOWN) || ly < -0.5f));
    set(Action::MenuLeft, navigate && (down(XINPUT_GAMEPAD_DPAD_LEFT) || lx < -0.5f));
    set(Action::MenuRight, navigate && (down(XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 0.5f));
}
} // namespace RetroInput::Torrente3

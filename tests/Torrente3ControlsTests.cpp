#include "../RetroInput/Games/Torrente3/InputMapping.h"
#include <array>
#include <cassert>

using namespace RetroInput::Torrente3;
int main()
{
    std::array<float, ActionFloatCount + 2> buffer{};
    float* state = buffer.data() + 1;
    auto value = [&](Action action) { return state[static_cast<unsigned>(action) / 4]; };
    XINPUT_GAMEPAD pad{};
    buffer.fill(17);
    pad.wButtons = XINPUT_GAMEPAD_A;
    Apply(state, pad, Context::Menu);
    assert(value(Action::Confirm) == 1 && value(Action::Shoot) == 0 && value(Action::Accelerate) == 0);
    assert(value(Action::MouseLeft) == 1);
    assert(buffer.front() == 17 && buffer.back() == 17);
    // Both ends of previous-frame history, including map/inventory history,
    // survive the controller sample unchanged.
    pad.wButtons = XINPUT_GAMEPAD_X;
    Apply(state, pad, Context::Menu);
    assert(value(Action::MenuDelete) == 1 && value(Action::Confirm) == 0 && value(Action::MouseLeft) == 0);
    Apply(state, XINPUT_GAMEPAD{}, Context::Menu);
    assert(value(Action::MenuDelete) == 0);
    for (auto context : {Context::OnFoot, Context::OnFootFork, Context::Vehicle, Context::Map}) {
        Apply(state, pad, context);
        ApplyUiOverlay(state, pad, context);
        assert(value(Action::MenuDelete) == 0);
    }
    for (unsigned offset = 0xF4; offset <= 0x1E0; offset += 4)
        assert(state[offset / 4] == 17);
    pad.wButtons = XINPUT_GAMEPAD_A;
    Apply(state, pad, Context::Vehicle);
    assert(value(Action::Accelerate) == 1 && value(Action::Shoot) == 0 && value(Action::Kick) == 0);
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::Kick) == 1 && value(Action::Shoot) == 1 && value(Action::Accelerate) == 0);
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_LEFT_SHOULDER;
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::Crouch) == 1 && value(Action::Shoot) == 0);
    Apply(state, pad, Context::Vehicle);
    assert(value(Action::Shoot) == 1 && value(Action::Crouch) == 0);
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_RIGHT_SHOULDER;
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::VehicleTarget) == 0 && value(Action::Brake) == 0);
    Apply(state, pad, Context::Vehicle);
    assert(value(Action::VehicleTarget) == 1 && value(Action::Brake) == 1);
    pad = {}; pad.sThumbLX = -32768; pad.sThumbLY = 32767;
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::MoveX) == -1 && value(Action::MoveY) == -1);
    assert(value(Action::MoveLeft) == 1 && value(Action::MoveForward) == 1);
    Apply(state, pad, Context::Vehicle);
    assert(value(Action::SteerLeft) == 1 && value(Action::MoveForward) == 0);
    assert(value(Action::MoveX) == -1 && value(Action::MoveLeft) == 1);
    pad = {}; pad.sThumbLX = 32767;
    Apply(state, pad, Context::Vehicle);
    assert(value(Action::MoveX) == 1 && value(Action::SteerRight) == 1 && value(Action::MoveRight) == 1);
    pad = {}; pad.sThumbRY = -32768;
    Apply(state, pad, Context::Vehicle);
    assert(value(Action::Brake) == 1 && value(Action::Accelerate) == 0 && value(Action::CameraY) == 0);
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_B;
    Apply(state, pad, Context::Menu);
    assert(value(Action::Cancel) == 0 && value(Action::Use) == 0);
    assert(value(Action::Punch) == 0 && value(Action::Handbrake) == 0 && value(Action::Pause) == 0);
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::Punch) == 1 && value(Action::Cancel) == 0 && value(Action::Pause) == 0);
    Apply(state, pad, Context::Vehicle);
    assert(value(Action::Handbrake) == 1 && value(Action::Cancel) == 0 && value(Action::Pause) == 0);
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_Y;
    Apply(state, pad, Context::Menu);
    assert(value(Action::Cancel) == 1);
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::Use) == 1 && value(Action::Cancel) == 0);
    pad = {}; pad.sThumbLX = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::MoveX) == 0);
    pad = {}; pad.sThumbRX = 32767;
    Apply(state, pad, Context::Map);
    assert(value(Action::MouseLeft) == 0 && value(Action::MouseRight) == 0);
    assert(value(Action::CameraX) == 0 && value(Action::MoveX) == 0 && value(Action::Shoot) == 0);
    pad.sThumbLY = 32767;
    Apply(state, pad, Context::Map);
    assert(value(Action::MouseLeft) == 0 && value(Action::MouseRight) == 0);
    assert(value(Action::CameraY) == 0 && value(Action::CameraX) == 0);
    ApplyUiOverlay(state, pad, Context::Map);
    assert(value(Action::MenuUp) == 0 && value(Action::MenuDown) == 0);
    assert(value(Action::Confirm) == 0 && value(Action::Cancel) == 0);
    // Right-stick input in other menus neither moves the cursor nor clicks.
    pad = {}; pad.sThumbRX = 32767; pad.sThumbRY = -32768;
    Apply(state, pad, Context::Menu);
    ApplyUiOverlay(state, pad, Context::Menu);
    assert(value(Action::CameraX) == 0 && value(Action::CameraY) == 0);
    assert(value(Action::MouseLeft) == 0 && value(Action::MouseRight) == 0);
    // Back/View supplies the native P action, also while a UI is already open.
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_BACK;
    for (auto context : {Context::OnFoot, Context::OnFootFork, Context::Vehicle, Context::Menu, Context::Map}) {
        Apply(state, pad, context);
        ApplyUiOverlay(state, pad, context);
        assert(value(Action::Inventory) == 1 && value(Action::Pause) == 0 && value(Action::Cancel) == 0);
        Apply(state, XINPUT_GAMEPAD{}, context);
        assert(value(Action::Inventory) == 0);
    }
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_Y;
    Apply(state, pad, Context::Map);
    assert(value(Action::Cancel) == 1 && value(Action::Use) == 0);
    Apply(nullptr, pad, Context::Menu);
    // A throws the held fork through the PC's punch channel. B must not throw.
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_A;
    Apply(state, pad, Context::OnFootFork);
    assert(value(Action::Punch) == 1 && value(Action::Shoot) == 1 && value(Action::Kick) == 0);
    assert(value(Action::Accelerate) == 0 && value(Action::Handbrake) == 0);
    pad.wButtons = XINPUT_GAMEPAD_B;
    Apply(state, pad, Context::OnFootFork);
    assert(value(Action::Punch) == 0 && value(Action::Shoot) == 0 && value(Action::Kick) == 0);
    // Returning to unarmed play restores B punch and A kick/shoot immediately.
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::Punch) == 1 && value(Action::Kick) == 0);
    pad.wButtons = XINPUT_GAMEPAD_A;
    Apply(state, pad, Context::OnFoot);
    assert(value(Action::Punch) == 0 && value(Action::Kick) == 1 && value(Action::Shoot) == 1);
    Apply(state, pad, Context::OnFootFork);
    pad = {};
    Apply(state, pad, Context::OnFootFork);
    assert(value(Action::Punch) == 0 && value(Action::Shoot) == 0);
    pad = {}; pad.sThumbLX=32767; pad.sThumbLY=32767;
    pad.wButtons=XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_Y;
    Apply(state,pad,Context::Menu);
    ApplyUiOverlay(state,pad,Context::Menu);
    assert(value(Action::CameraX) != 0 && value(Action::CameraY) != 0);
    FreezeListPointer(state);
    assert(value(Action::CameraX) == 0 && value(Action::CameraY) == 0);
    assert(value(Action::MouseLeft) == 0 && value(Action::MouseRight) == 0);
    assert(value(Action::Confirm) == 1 && value(Action::Cancel) == 1 && value(Action::MenuDelete) == 1);
    assert(value(Action::MenuUp) == 1 && value(Action::MenuRight) == 1);
    for (unsigned offset = 0xF4; offset <= 0x1E0; offset += 4)
        assert(state[offset / 4] == 17);
    assert(buffer.front() == 17 && buffer.back() == 17);

    // Cancel/menu -> gameplay: release Y before it can activate Use or exit
    // a vehicle. Menu cancellation and every other button remain unchanged.
    MenuCancelGate gate;
    pad = {}; pad.wButtons = XINPUT_GAMEPAD_Y;
    auto sample = [&](Context context) {
        const auto filtered = gate.Filter(pad, context);
        Apply(state, filtered, context);
        ApplyUiOverlay(state, filtered, context);
        return filtered;
    };
    sample(Context::OnFoot);
    assert(value(Action::Use) == 1); // ordinary fresh gameplay press
    pad = {}; sample(Context::OnFoot);
    pad.wButtons = XINPUT_GAMEPAD_Y;
    sample(Context::Menu);
    assert(value(Action::Cancel) == 1 && value(Action::Use) == 0);
    sample(Context::Menu);
    assert(value(Action::Cancel) == 1);
    pad.wButtons |= XINPUT_GAMEPAD_A;
    pad.sThumbLX = 32767;
    for (auto context : {Context::OnFoot, Context::OnFootFork, Context::Vehicle}) {
        const auto filtered = sample(context);
        assert(value(Action::Use) == 0 && value(Action::Cancel) == 0);
        assert((filtered.wButtons & XINPUT_GAMEPAD_A) && filtered.sThumbLX == 32767);
    }
    pad = {}; sample(Context::OnFoot);
    assert(value(Action::Use) == 0);
    pad.wButtons = XINPUT_GAMEPAD_Y; sample(Context::OnFoot);
    assert(value(Action::Use) == 1 && value(Action::Cancel) == 1);
    pad = {}; sample(Context::OnFoot);
    pad.wButtons = XINPUT_GAMEPAD_Y; sample(Context::Map);
    assert(value(Action::Cancel) == 1 && value(Action::Use) == 0);
    sample(Context::OnFoot);
    assert(value(Action::Use) == 0 && value(Action::Cancel) == 0);
    pad = {}; sample(Context::OnFoot);
    pad.wButtons = XINPUT_GAMEPAD_Y; sample(Context::Vehicle);
    assert(value(Action::Use) == 1); // fresh Y still exits vehicle
    // Releasing Y while still in a menu clears the gate.
    sample(Context::Menu); pad = {}; sample(Context::Menu);
    pad.wButtons = XINPUT_GAMEPAD_Y; sample(Context::OnFoot);
    assert(value(Action::Use) == 1);
    for (unsigned offset = 0xF4; offset <= 0x1E0; offset += 4)
        assert(state[offset / 4] == 17);
    assert(buffer.front() == 17 && buffer.back() == 17);
}

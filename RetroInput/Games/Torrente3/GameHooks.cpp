#include "pch.h"
#include "InputMapping.h"
#include "Combat.h"
#include "CameraLock.h"
#include "WorldFix.h"
#include "VideoSkip.h"
#include "Prompts.h"
#include "MenuMap.h"
#include "ControllerSelector.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#pragma comment(lib, "Xinput9_1_0.lib")

namespace {
constexpr uintptr_t HookAddress = 0x004A5FF5;
constexpr BYTE Expected[] = {0xF3,0x0F,0x11,0x96,0x9C,0x00,0x00,0x00};
constexpr uintptr_t CombatCall = 0x004A2F4B;
constexpr BYTE CombatExpected[] = {0xE8,0xB0,0xBD,0xFF,0xFF};
RetroController::ControllerSelector selector;
bool installed = false;
wchar_t logPath[MAX_PATH] = {};
bool cursorWarped = false;
void* activeMapWidget = nullptr;
bool activeListMenu = false;
RetroInput::Torrente3::MenuCancelGate menuCancelGate;

void MoveMap(const XINPUT_GAMEPAD& pad, HWND window)
{
    using namespace RetroInput::Torrente3;
    static DWORD previous = 0;
    const DWORD now = GetTickCount();
    const float dt = previous ? (now - previous) / 1000.0f : 0;
    previous = now;
    if (!activeMapWidget) return;
    RECT bounds{};
    if (!GetClientRect(window, &bounds)) return;
    __try {
        MapView view{MenuField<float>(activeMapWidget, 0x44),
            MenuField<float>(activeMapWidget, 0x48), MenuField<float>(activeMapWidget, 0x4C)};
        // Native map clamps/scales at 004AEE98..004AF042.
        const MapLimits limits{*reinterpret_cast<const float*>(0x0060CF78), 1,
            *reinterpret_cast<const float*>(0x0060CF80), *reinterpret_cast<const float*>(0x0060CF7C),
            *reinterpret_cast<const float*>(0x0060CF88), *reinterpret_cast<const float*>(0x0060CF84),
            *reinterpret_cast<const float*>(0x0060CF90), *reinterpret_cast<const float*>(0x0060CF8C)};
        if (UpdateMapView(view, limits, pad, dt, bounds.right, bounds.bottom)) {
            MenuField<float>(activeMapWidget, 0x44) = view.zoom;
            MenuField<float>(activeMapWidget, 0x48) = view.x;
            MenuField<float>(activeMapWidget, 0x4C) = view.y;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { activeMapWidget = nullptr; }
}

void MoveMenuCursor(HWND window, const XINPUT_GAMEPAD& pad)
{
    using namespace RetroInput::Torrente3;
    static DWORD previous = 0;
    const DWORD now = GetTickCount();
    const DWORD elapsed = previous ? (std::min)(now - previous, 50UL) : 0;
    previous = now;
    float x = Axis(pad.sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    float y = -Axis(pad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    if (!x) x = ((pad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1.0f : 0.0f) -
        ((pad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) ? 1.0f : 0.0f);
    if (!y) y = ((pad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) ? 1.0f : 0.0f) -
        ((pad.wButtons & XINPUT_GAMEPAD_DPAD_UP) ? 1.0f : 0.0f);
    static float remainderX = 0, remainderY = 0;
    remainderX = x ? remainderX + x * elapsed * 0.9f : 0;
    remainderY = y ? remainderY + y * elapsed * 0.9f : 0;
    const int dx = static_cast<int>(remainderX), dy = static_cast<int>(remainderY);
    remainderX -= dx; remainderY -= dy;
    if (!dx && !dy) return;
    POINT point{}, origin{};
    RECT bounds{};
    if (!GetCursorPos(&point) || !GetClientRect(window, &bounds) ||
        !ClientToScreen(window, &origin) || bounds.right <= 0 || bounds.bottom <= 0) return;
    const LONG newX = (std::clamp)(point.x + dx, origin.x, origin.x + bounds.right - 1);
    const LONG newY = (std::clamp)(point.y + dy, origin.y, origin.y + bounds.bottom - 1);
    if (newX != point.x || newY != point.y)
        cursorWarped = SetCursorPos(newX, newY) != FALSE;
}

void Log(const char* text)
{
    OutputDebugStringA(text);
    if (!logPath[0]) return;
    const HANDLE file = CreateFileW(logPath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(file, text, static_cast<DWORD>(std::strlen(text)), &written, nullptr);
    CloseHandle(file);
}

bool CompatibleHost()
{
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if (base != 0x00400000) return false;
    const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE &&
        nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386 &&
        nt->FileHeader.TimeDateStamp == 0x43EB2BFD &&
        nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC &&
        nt->OptionalHeader.SizeOfImage == 0x00390000 &&
        nt->OptionalHeader.AddressOfEntryPoint == 0x001E1982 &&
        std::memcmp(reinterpret_cast<const void*>(HookAddress), Expected, sizeof(Expected)) == 0 &&
        std::memcmp(reinterpret_cast<const void*>(CombatCall), CombatExpected, sizeof(CombatExpected)) == 0;
}

bool PhysicalInput()
{
    // Do not interpret our previous cursor movement as physical mouse takeover.
    const bool ownMotion = cursorWarped;
    cursorWarped = false;
    const auto keyboard = reinterpret_cast<const BYTE*>(0x00765360);
    for (unsigned i = 0; i < 256; ++i)
        if (keyboard[i] & 0x80) return true;
    const auto mouse = reinterpret_cast<const LONG*>(0x00765260);
    const auto buttons = reinterpret_cast<const BYTE*>(0x0076526C);
    if ((!ownMotion && (mouse[0] || mouse[1])) || mouse[2]) return true;
    for (unsigned i = 0; i < 4; ++i)
        if (buttons[i] & 0x80) return true;
    return false;
}

bool IsGameForeground(HWND window)
{
    DWORD process = 0;
    if (window) GetWindowThreadProcessId(window, &process);
    return process == GetCurrentProcessId();
}

WORD PollVideoButtons()
{
    if (!IsGameForeground(GetForegroundWindow())) return 0;
    return selector.Poll(PhysicalInput()).gamepad.wButtons;
}

// 0047B8E7 places the action block at player-controller +50.
// 0047BA67 registers that block with the callback; +238 is its controlled
// entity (0047B970). Vehicle construction at 004BF72F sets type +40 to 17h.
// +23C is a camera object, NOT the controlled entity.
bool ReadContext(float* state, RetroInput::Torrente3::Context& context)
{
    activeMapWidget = nullptr;
    activeListMenu = false;
    __try {
        const auto game = *reinterpret_cast<const uintptr_t*>(0x00761AE8);
        if (!game) return false;
        const auto owner = *reinterpret_cast<const uintptr_t*>(game + 0x220);
        if (!owner || reinterpret_cast<uintptr_t>(state) != owner + 0x50) return false;
        auto menuManager = *reinterpret_cast<void* const*>(owner + 0x240);
        activeListMenu = RetroInput::Torrente3::IsSaveLoadMenu(menuManager) ||
            RetroInput::Torrente3::IsProfileMenu(menuManager) ||
            RetroInput::Torrente3::IsTasksMenu(menuManager);
        // This flag covers several UI screens. Inspect the visible map widget.
        if (*reinterpret_cast<const BYTE*>(owner + 0xC19)) {
            activeMapWidget = RetroInput::Torrente3::FindMapWidget(
                *reinterpret_cast<void* const*>(owner + 0x240));
            context = activeMapWidget ? RetroInput::Torrente3::Context::Map :
                RetroInput::Torrente3::Context::Menu;
            return true;
        }
        const auto actor = *reinterpret_cast<const uintptr_t*>(owner + 0x238);
        if (!actor) context = RetroInput::Torrente3::Context::Menu;
        else {
            const auto vehicle = *reinterpret_cast<const uintptr_t*>(actor + 0x298);
            context = vehicle && *reinterpret_cast<const DWORD*>(vehicle + 0x40) == 0x17 ?
            RetroInput::Torrente3::Context::Vehicle : RetroInput::Torrente3::Context::OnFoot;
            if (context == RetroInput::Torrente3::Context::OnFoot) {
                // 00477E4C reads the character's weapon at +128h. The fork's
                // constructor (00477CB5) passes type 10h to 004D0640, which
                // stores the weapon type at +148h (004D069D).
                const auto weapon = *reinterpret_cast<const uintptr_t*>(actor + 0x128);
                if (weapon && *reinterpret_cast<const DWORD*>(weapon + 0x148) ==
                    RetroInput::Torrente3::ForkWeaponType)
                    context = RetroInput::Torrente3::Context::OnFootFork;
            }
        }
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}

void InjectTorrenteCamera(float* state, RetroInput::Torrente3::Context context)
{
    __try { Combat::ApplyCamera(state, context); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Combat::ReleaseCameraLock();
        Combat::aimFaulted = true;
        Log("Camera tracking disabled: guarded engine access failed.\n");
    }
}

void __stdcall InjectTorrenteInput(float* state)
{
    Combat::buttons = 0;
    Combat::keyboardBlock = false;
    RetroInput::Torrente3::Context context{};
    if (!ReadContext(state, context)) {
        Combat::ReleaseCameraLock();
        RetroInput::Torrente3::Prompts::SetInput(0, false); return;
    }
    static int previousContext = -1;
    if (previousContext != static_cast<int>(context)) {
        previousContext = static_cast<int>(context);
        Log(context == RetroInput::Torrente3::Context::Map ? "Context: map\n" :
            context == RetroInput::Torrente3::Context::Vehicle ? "Context: vehicle\n" :
            context == RetroInput::Torrente3::Context::OnFootFork ? "Context: on foot holding fork\n" :
            context == RetroInput::Torrente3::Context::OnFoot ? "Context: on foot\n" : "Context: menu\n");
    }
    HWND foreground = GetForegroundWindow();
    const bool focused = IsGameForeground(foreground);
    const bool takeover = !focused || PhysicalInput();
    auto selected = selector.Poll(takeover);
    if (selected.type) {
        VideoSkip::FilterGameplayStart(selected.gamepad);
        // Keep the release gate across temporary focus/device-selection loss.
        // Only a real selected-controller sample with Y released clears it.
        selected.gamepad = menuCancelGate.Filter(selected.gamepad, context);
    }
    RetroInput::Torrente3::Prompts::SetInput(selected.type, context == RetroInput::Torrente3::Context::Vehicle,
        selected.gamepad.wButtons);
    static int previousController = -1;
    if (previousController != selected.type) {
        previousController = selected.type;
        char message[80] = {};
        std::snprintf(message, sizeof(message), "Controller type: %d (0 = keyboard/mouse)\n", selected.type);
        Log(message);
    }
    if (!selected.type) {
        Combat::ReleaseCameraLock();
        if (focused &&
            (context == RetroInput::Torrente3::Context::OnFoot ||
             context == RetroInput::Torrente3::Context::OnFootFork)) {
            // Native DirectInput keyboard buffer; DIK_B=30h. Do not overwrite
            // keyboard/mouse action slots just to feed the restored block.
            Combat::keyboardBlock = (*reinterpret_cast<const BYTE*>(0x00765360+0x30) & 0x80) != 0;
            Combat::sampledAt = GetTickCount();
        }
        return;
    }
    if (context == RetroInput::Torrente3::Context::OnFoot ||
        context == RetroInput::Torrente3::Context::OnFootFork) {
        Combat::buttons = selected.gamepad.wButtons;
        Combat::sampledAt = GetTickCount();
    }
    RetroInput::Torrente3::Apply(state, selected.gamepad, context);
    InjectTorrenteCamera(state, context);
    if (context == RetroInput::Torrente3::Context::Menu && !activeListMenu)
        MoveMenuCursor(foreground, selected.gamepad);
    else if (context == RetroInput::Torrente3::Context::Map)
        MoveMap(selected.gamepad, foreground);
    // Menu actions occupy separate engine slots and are consumed by UI even
    // while a controlled entity still exists (pause, map and inventory).
    // Do not infer pause from the presence/absence of a gameplay entity.
    RetroInput::Torrente3::ApplyUiOverlay(state, selected.gamepad, context);
    if (activeListMenu && context == RetroInput::Torrente3::Context::Menu)
        RetroInput::Torrente3::FreezeListPointer(state);

}

extern "C" { DWORD g_TorrenteReturnAddress = 0x004A5FFD; }
extern "C" { DWORD g_TorrenteCombatOriginal = 0x0049ED00; }
void __stdcall InjectTorrenteCombat(uintptr_t actor)
{
    __try { Combat::Update(actor); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        Combat::buttons = 0;
        Combat::keyboardBlock = false;
        Combat::faulted = true;
        Log("Combat restoration disabled: guarded engine access failed.\n");
    }
}
__declspec(naked) void TorrenteCombatHook()
{
    __asm {
        pushfd
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        fninit
        push ecx
        call InjectTorrenteCombat
        fxrstor [esp]
        mov esp, ebp
        popad
        popfd
        // Original CALL already placed its return address on the stack.
        jmp dword ptr [g_TorrenteCombatOriginal]
    }
}
__declspec(naked) void TorrenteInputHook()
{
    __asm {
        // Replay the complete displaced instruction before preserving state.
        movss dword ptr [esi + 9Ch], xmm2
        pushfd
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        fninit
        push esi
        call InjectTorrenteInput
        fxrstor [esp]
        mov esp, ebp
        popad
        popfd
        jmp dword ptr [g_TorrenteReturnAddress]
    }
}

extern "C" __declspec(dllexport) BOOL StartControllerHook()
{
    if (installed) return TRUE;
    if (!CompatibleHost()) {
        Log("RetroInput Torrente3: unsupported executable or hook signature.\n");
        return FALSE;
    }
    DWORD combatProtection = 0;
    auto combatTarget = reinterpret_cast<BYTE*>(CombatCall);
    if (!VirtualProtect(combatTarget, sizeof(CombatExpected), PAGE_EXECUTE_READWRITE, &combatProtection)) return FALSE;
    BYTE combatPatch[] = {0xE8,0,0,0,0};
    const auto combatRelative = static_cast<std::int32_t>(reinterpret_cast<uintptr_t>(&TorrenteCombatHook) - CombatCall - 5);
    std::memcpy(combatPatch + 1, &combatRelative, sizeof(combatRelative));
    std::memcpy(combatTarget, combatPatch, sizeof(combatPatch));
    FlushInstructionCache(GetCurrentProcess(), combatTarget, sizeof(combatPatch));
    DWORD combatUnused = 0;
    VirtualProtect(combatTarget, sizeof(combatPatch), combatProtection, &combatUnused);
    auto target = reinterpret_cast<BYTE*>(HookAddress);
    DWORD protection = 0;
    if (!VirtualProtect(target, sizeof(Expected), PAGE_EXECUTE_READWRITE, &protection)) {
        if (VirtualProtect(combatTarget, sizeof(CombatExpected), PAGE_EXECUTE_READWRITE, &combatUnused)) {
            std::memcpy(combatTarget, CombatExpected, sizeof(CombatExpected));
            FlushInstructionCache(GetCurrentProcess(), combatTarget, sizeof(CombatExpected));
            VirtualProtect(combatTarget, sizeof(CombatExpected), combatProtection, &combatUnused);
        }
        return FALSE;
    }
    BYTE patch[] = {0xE9,0,0,0,0,0x90,0x90,0x90};
    const auto relative = static_cast<std::int32_t>(reinterpret_cast<uintptr_t>(&TorrenteInputHook) - HookAddress - 5);
    std::memcpy(patch + 1, &relative, sizeof(relative));
    std::memcpy(target, patch, sizeof(patch));
    FlushInstructionCache(GetCurrentProcess(), target, sizeof(patch));
    DWORD unused = 0;
    VirtualProtect(target, sizeof(patch), protection, &unused);
    installed = true;
    Log("RetroInput Torrente3: experimental action and combat hooks installed.\n");
    return TRUE;
}

DWORD WINAPI TorrenteWorker(LPVOID parameter)
{
    if (GetModuleFileNameW(static_cast<HMODULE>(parameter), logPath, MAX_PATH)) {
        wchar_t* slash = wcsrchr(logPath, L'\\');
        if (!slash || wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - logPath), L"Torrente3Input.log"))
            logPath[0] = 0;
    }
    Log("RetroInput Torrente3 experimental input adapter starting\n");
    Combat::logger = Log;
    if (!StartControllerHook()) return 0;
    WorldFix::Install(parameter, Log);
    VideoSkip::Install(PollVideoButtons, Log);
    RetroInput::Torrente3::Prompts::Install(parameter);
    StartDualSenseReader();
    StartDualShock4Reader();
    StartShieldReader();
    StartBackboneReader();
    StartVx2Reader();
    StartJoyConReader();
    return 0;
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        const HANDLE worker = CreateThread(nullptr, 0, TorrenteWorker, module, 0, nullptr);
        if (worker) CloseHandle(worker);
    }
    return TRUE;
}

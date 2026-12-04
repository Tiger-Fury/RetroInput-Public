#pragma once
#include <Windows.h>
#include <Xinput.h>
#include <cstdint>
#include <cstring>

namespace VideoSkip {
inline WORD (*pollButtons)() = nullptr;
inline DWORD originalEscape = 0x0055E100;
inline bool consumeStart = false;
inline void FilterGameplayStart(XINPUT_GAMEPAD& pad) {
    if (!consumeStart) return;
    if (!(pad.wButtons & XINPUT_GAMEPAD_START)) consumeStart = false;
    else pad.wButtons &= ~XINPUT_GAMEPAD_START;
}
inline BYTE __stdcall ExtendEscape(DWORD nativeEscape) {
    const WORD buttons = pollButtons ? pollButtons() : 0;
    const bool start = (buttons & XINPUT_GAMEPAD_START) != 0;
    if (start) consumeStart = true;
    return static_cast<BYTE>((nativeEscape & 0xFF) || start);
}
__declspec(naked) inline void Hook() {
    __asm {
        call dword ptr [originalEscape]
        pushfd
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        fninit
        push dword ptr [ebp+28]
        call ExtendEscape
        mov byte ptr [ebp+28], al
        fxrstor [esp]
        mov esp, ebp
        popad
        popfd
        ret
    }
}
// Called only after the supported-host guard. This call is inside the native
// skippable-video loop; gameplay Escape and Pause checks are untouched.
inline bool Install(WORD (*poll)(), void (*log)(const char*)) {
    constexpr uintptr_t address = 0x0055EB00;
    constexpr BYTE expected[] = {0xE8,0xFB,0xF5,0xFF,0xFF};
    if (std::memcmp(reinterpret_cast<const void*>(address), expected, sizeof(expected))) {
        log("Video: skip signature mismatch; Start skip not installed.\n"); return false;
    }
    BYTE patch[] = {0xE8,0,0,0,0};
    const auto relative = static_cast<std::int32_t>(reinterpret_cast<uintptr_t>(&Hook)-address-5);
    std::memcpy(patch+1,&relative,sizeof(relative));
    DWORD protection=0,unused=0;
    if (!VirtualProtect(reinterpret_cast<void*>(address),sizeof(patch),PAGE_EXECUTE_READWRITE,&protection)) return false;
    pollButtons = poll;
    std::memcpy(reinterpret_cast<void*>(address),patch,sizeof(patch));
    FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(address),sizeof(patch));
    VirtualProtect(reinterpret_cast<void*>(address),sizeof(patch),protection,&unused);
    log("Video: Start/Menu skips through the native Escape press/release path.\n");
    return true;
}
}

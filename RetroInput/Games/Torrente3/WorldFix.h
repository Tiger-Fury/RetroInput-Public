#pragma once
#include <Windows.h>
#include <algorithm>
#include <cstdint>
#include <cstring>

// Local graphics/world test. Native visibility, far-distance cleanup, mission
// flags and script removals remain authoritative. No population-cap changes.
namespace WorldFix {
inline bool smoothVisiblePedestrians = true;
inline float offscreenRetentionMs = 10000.f;
inline void (*logger)(const char*) = nullptr;
inline DWORD originalRate = 0x004F1130;

template<class T> T& Field(uintptr_t p, unsigned offset) {
    return *reinterpret_cast<T*>(p+offset);
}
inline void AfterRate(uintptr_t component) {
    if (!smoothVisiblePedestrians) return;
    if (Field<DWORD>(component, 0) != 0x0060F7BC || Field<DWORD>(component, 0xC) != 0x63) return;
    const auto entity = Field<uintptr_t>(component, 0x10);
    if (!entity || Field<DWORD>(entity, 0x40) != 7 || !Field<BYTE>(entity, 4) ||
        !(Field<float>(entity, 0x9C) > 0)) return;
    const auto render = Field<uintptr_t>(entity, 0x50);
    // Native Lod63 visibility consumer at 004F15E8 checks this same bit.
    // Keep low-rate updates offscreen; remove distance-based rate transitions
    // only for living pedestrians that are currently rendered.
    if (render && (Field<DWORD>(render, 0x2C) & 2))
        Field<float>(entity, 0x10) = -1.f;
}
inline void __stdcall GuardedAfterRate(uintptr_t component) {
    __try { AfterRate(component); }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        smoothVisiblePedestrians = false;
        if (logger) logger("World: smooth pedestrian updates disabled after guarded access failure.\n");
    }
}
__declspec(naked) inline void RateHook() {
    __asm {
        // Original routine first; save its return registers, flags and FPU/SSE
        // while applying the visible-pedestrian scheduling override.
        push ecx
        call dword ptr [originalRate]
        pushfd
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        fninit
        push dword ptr [ebp+36]
        call GuardedAfterRate
        fxrstor [esp]
        mov esp, ebp
        popad
        popfd
        lea esp, [esp+4]
        ret
    }
}
struct Patch {
    uintptr_t address;
    unsigned size;
    BYTE expected[6];
    BYTE replacement[6];
    bool enabled;
};
inline bool Write(uintptr_t address, const BYTE* bytes, unsigned size) {
    DWORD protection = 0, unused = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(address), size, PAGE_EXECUTE_READWRITE, &protection)) return false;
    std::memcpy(reinterpret_cast<void*>(address), bytes, size);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), size);
    VirtualProtect(reinterpret_cast<void*>(address), size, protection, &unused);
    return true;
}
// Caller must pass the existing supported-host check before entering here.
inline bool Install(void* module, void (*log)(const char*)) {
    logger = log;
    wchar_t path[MAX_PATH]{};
    if (!GetModuleFileNameW(static_cast<HMODULE>(module), path, MAX_PATH)) return false;
    auto slash = wcsrchr(path, L'\\');
    if (!slash || wcscpy_s(slash+1, MAX_PATH-(slash+1-path), L"Torrente3Input.ini")) return false;
    if (!GetPrivateProfileIntW(L"Graphics", L"Enabled", 1, path)) {
        if (logger) logger("World: graphics/world changes disabled in INI.\n");
        return true;
    }
    smoothVisiblePedestrians = GetPrivateProfileIntW(L"Graphics", L"SmoothVisiblePedestrians", 1, path) != 0;
    const unsigned seconds = (std::min)(GetPrivateProfileIntW(L"Graphics", L"OffscreenRetentionSeconds", 10, path), 60u);
    offscreenRetentionMs = seconds*1000.f;
    Patch patches[] = {
        {0x004F15BD,5,{0xE8,0x6E,0xFB,0xFF,0xFF},{},smoothVisiblePedestrians},
        {0x004F17BB,5,{0xE8,0x70,0xF9,0xFF,0xFF},{},smoothVisiblePedestrians},
        {0x004F176B,6,{0xD9,0x05,0xE0,0x59,0x60,0x00},{},seconds != 0}
    };
    for (unsigned i=0;i<3;++i) {
        auto& patch = patches[i];
        if (!patch.enabled) continue;
        if (std::memcmp(reinterpret_cast<const void*>(patch.address), patch.expected, patch.size)) {
            if (logger) logger("World: hook signature mismatch; world patches skipped.\n");
            return false;
        }
        if (i<2) {
            patch.replacement[0] = 0xE8;
            const auto relative = static_cast<std::int32_t>(reinterpret_cast<uintptr_t>(&RateHook)-patch.address-5);
            std::memcpy(patch.replacement+1, &relative, sizeof(relative));
        } else {
            patch.replacement[0] = 0xD9; patch.replacement[1] = 0x05;
            const auto pointer = reinterpret_cast<uintptr_t>(&offscreenRetentionMs);
            std::memcpy(patch.replacement+2, &pointer, sizeof(pointer));
        }
    }
    for (unsigned i=0;i<3;++i) {
        auto& patch = patches[i];
        if (!patch.enabled || Write(patch.address, patch.replacement, patch.size)) continue;
        bool restored = true;
        for (unsigned j=0;j<i;++j)
            if (patches[j].enabled) restored = Write(patches[j].address, patches[j].expected, patches[j].size) && restored;
        if (logger) logger(restored ? "World: installation failed; prior patches restored.\n" :
            "World: installation failed; rollback incomplete.\n");
        return false;
    }
    if (logger) logger("World: configured visible-pedestrian rate and offscreen-retention patches installed.\n");
    return true;
}
}

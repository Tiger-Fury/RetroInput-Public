#pragma once
#include <cstdint>

// Blocking uses the English PC executable's actor and animation helpers.
namespace Combat {
template<class T> T& Field(uintptr_t object, unsigned offset) {
    return *reinterpret_cast<T*>(object + offset);
}
inline WORD buttons = 0;
inline bool keyboardBlock = false;
inline DWORD sampledAt = 0;
inline uintptr_t controlledActor = 0;
inline bool ownedCommand = false;
inline bool blockWasDown = false;
inline bool faulted = false;
inline void (*logger)(const char*) = nullptr;

inline void Update(uintptr_t actor) {
    if (faulted) return;
    // Called on the game thread immediately before 0049ED00 consumes commands.
    const auto game = *reinterpret_cast<const uintptr_t*>(0x00761AE8);
    if (!game) return;
    const auto owner = Field<uintptr_t>(game, 0x220);
    if (!owner || Field<uintptr_t>(owner, 0x238) != actor) return;
    if (controlledActor != actor) {
        controlledActor = actor; ownedCommand = false;
        blockWasDown = false;
    }
    const auto weapon = Field<uintptr_t>(actor, 0x128);
    const bool enabled = GetTickCount() - sampledAt < 150 &&
        !Field<BYTE>(owner, 0xC19) && !Field<uintptr_t>(actor, 0x298) &&
        !Field<DWORD>(actor, 0x48) && Field<float>(actor, 0x9C) > 0;
    const int actorState = Field<int>(actor, 0x20C);
    const bool block = enabled && !weapon && (keyboardBlock || (buttons & XINPUT_GAMEPAD_X)) &&
        (actorState == 0 || (actorState == 7 && blockWasDown && ownedCommand));
    // Command40 belongs to blocking only. CameraLock.h handles RB without
    // changing actor aim flags, target fields or movement commands.
    if (block) {
        if (!(Field<DWORD>(actor, 0x60) & 0x40)) ownedCommand = true;
        Field<DWORD>(actor, 0x60) |= 0x40;
    } else if (ownedCommand) {
        Field<DWORD>(actor, 0x60) &= ~0x40u;
        ownedCommand = false;
    }
    if (block && Field<int>(actor, 0x20C) == 0) {
        // PS2 00203818..002038C4: normal animation 34h, blend .2, no fire.
        using Animation = void*(__thiscall*)(void*, unsigned);
        const auto animation = reinterpret_cast<Animation>(0x0044AFF0)(reinterpret_cast<void*>(actor), 0x34);
        using Layer = void*(__thiscall*)(void*, unsigned);
        const auto layer = reinterpret_cast<Layer>(0x00443250)(reinterpret_cast<void*>(actor), 0);
        if (animation && layer) {
            using Play = void(__thiscall*)(void*, void*, float, float, float, float);
            reinterpret_cast<Play>(0x004376C0)(layer, animation, .2f, 0, 0, 0);
        }
        Field<DWORD>(actor, 0x60) &= ~1u;
    }
    if (block != blockWasDown && logger)
        logger(block ? "Combat: block held (X/Square or keyboard B).\n" : "Combat: block released.\n");
    blockWasDown = block;
}
} // namespace Combat

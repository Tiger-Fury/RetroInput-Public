#pragma once
#include "InputMapping.h"
#include <cstdint>
#include <cstring>

namespace RetroInput::Torrente3 {
template<class T> inline T& MenuField(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
// Verified UI manager layout. The caller encloses game-memory reads in SEH.
// +C19 is a shared menu flag, not a map flag. Require a visible map element
// within an enabled, loaded menu before treating the sticks as map input.
inline void* FindMapWidget(void* manager) {
    if (!manager) return nullptr;
    const int menuCount = MenuField<int>(manager, 0x88);
    auto records = MenuField<unsigned char*>(manager, 0x8C);
    if (!records || menuCount <= 0 || menuCount > 128) return nullptr;
    for (int m = 0; m < menuCount; ++m) {
        auto record = records + m * 0x34;
        if (!record[0x22]) continue;
        const int count = MenuField<int>(record, 0x28);
        auto elements = MenuField<unsigned char*>(record, 0x30);
        if (!elements || count <= 0 || count > 2048) continue;
        for (int i = 0; i < count; ++i) {
            auto element = elements + i * 0x90;
            if (!element[0x0C]) continue;
            const char* name = MenuField<const char*>(element, 0);
            if (name && std::strncmp(name, "mapa menu", sizeof("mapa menu")) == 0)
                return element;
        }
    }
    return nullptr;
}
struct MapView { float zoom, x, y; };
inline bool IsSaveLoadMenu(void* manager) {
    if (!manager) return false;
    const int menus = MenuField<int>(manager, 0x88);
    auto records = MenuField<unsigned char*>(manager, 0x8C);
    if (!records || menus <= 0 || menus > 128) return false;
    for (int m = 0; m < menus; ++m) {
        auto record = records + m * 0x34;
        if (!record[0x22]) continue;
        const int count = MenuField<int>(record, 0x28);
        auto elements = MenuField<unsigned char*>(record, 0x30);
        if (!elements || count <= 0 || count > 2048) continue;
        for (int i = 0; i < count; ++i) {
            auto element = elements + i * 0x90;
            const char* name = MenuField<const char*>(element, 0);
            // Both native save and load layouts use this visible background.
            if (element[0x0C] && MenuField<int>(element, 4) == 8 && name &&
                !strcmp(name, "fondo pantalla partidas")) return true;
        }
    }
    return false;
}
// Identify list-style screens using exact visible widgets of the expected
// types in the same enabled native record, not shared tab/button names.
inline bool HasVisibleMenuPair(void* manager, const char* firstName, int firstType,
    const char* secondName, int secondType) {
    if (!manager) return false;
    const int menus = MenuField<int>(manager, 0x88);
    auto records = MenuField<unsigned char*>(manager, 0x8C);
    if (!records || menus <= 0 || menus > 128) return false;
    for (int m = 0; m < menus; ++m) {
        auto record = records + m * 0x34;
        if (!record[0x22]) continue;
        const int count = MenuField<int>(record, 0x28);
        auto elements = MenuField<unsigned char*>(record, 0x30);
        if (!elements || count <= 0 || count > 2048) continue;
        bool first = false, second = false;
        for (int i = 0; i < count; ++i) {
            auto element = elements + i * 0x90;
            if (!element[0x0C]) continue;
            const int type = MenuField<int>(element, 4);
            const char* name = MenuField<const char*>(element, 0);
            if (!name) continue;
            if (type == firstType && !strcmp(name, firstName)) first = true;
            if (type == secondType && !strcmp(name, secondName)) second = true;
            if (first && second) return true;
        }
    }
    return false;
}
inline bool IsProfileMenu(void* manager) {
    return HasVisibleMenuPair(manager, "punteria", 2, "compra punteria", 2);
}
inline bool IsTasksMenu(void* manager) {
    return HasVisibleMenuPair(manager, "cabecera tarea", 4, "area banda seleccion tarea 1", 13);
}
struct MapLimits { float minZoom, maxZoom, minX, maxX, minY, maxY, worldWidth, worldHeight; };
inline bool UpdateMapView(MapView& map, const MapLimits& limits,
    const XINPUT_GAMEPAD& pad, float elapsedSeconds, int width, int height) {
    if (!std::isfinite(map.zoom) || !std::isfinite(map.x) || !std::isfinite(map.y) ||
        !std::isfinite(elapsedSeconds) || elapsedSeconds <= 0 || width <= 0 || height <= 0 ||
        limits.minZoom <= 0 || limits.minZoom > limits.maxZoom ||
        limits.minX > limits.maxX || limits.minY > limits.maxY) return false;
    const float dt = (std::min)(elapsedSeconds, 0.05f);
    const float rx = Axis(pad.sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
    const float ry = Axis(pad.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
    const float ly = Axis(pad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    if (!rx && !ry && !ly) return false;
    map.zoom = (std::clamp)(map.zoom + ly * dt * 0.65f, limits.minZoom, limits.maxZoom);
    // Update the map offset directly with zoom compensation, without moving
    // the pointer or setting mouse-button actions. Reverse both right-stick
    // pan axes relative to the original mapping (public issue #1 follow-up).
    map.x = (std::clamp)(map.x + rx * dt * 900 * limits.worldWidth / width / map.zoom,
        limits.minX, limits.maxX);
    map.y = (std::clamp)(map.y - ry * dt * 900 * limits.worldHeight / height / map.zoom,
        limits.minY, limits.maxY);
    return true;
}
}

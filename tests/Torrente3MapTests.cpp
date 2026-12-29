#include "../RetroInput/Games/Torrente3/MenuMap.h"
#include "../RetroInput/Games/Torrente3/MenuPrompts.h"
#include <array>
#include <cassert>
#include <iostream>
using namespace RetroInput::Torrente3;
int main() {
    std::array<unsigned char, 0x90> manager{};
    std::array<unsigned char, 0x68> menus{};
    std::array<unsigned char, 0x120> elements{};
    MenuField<int>(manager.data(), 0x88) = 2;
    MenuField<void*>(manager.data(), 0x8C) = menus.data();
    MenuField<int>(menus.data(), 0x28) = 2;
    MenuField<void*>(menus.data(), 0x30) = elements.data();
    MenuField<const char*>(elements.data(), 0) = "mapa menu";
    MenuField<const char*>(elements.data(), 0x90) = "area volvermapa on";
    elements[0x0C] = 1;
    assert(FindMapWidget(manager.data()) == nullptr); // Disabled menu.
    menus[0x22] = 1;
    assert(FindMapWidget(manager.data()) == elements.data());
    elements[0x0C] = 0;
    elements[0x90 + 0x0C] = 1;
    assert(FindMapWidget(manager.data()) == nullptr); // Back button is not a map.
    elements[0x0C] = 1;
    MenuField<const char*>(elements.data(), 0) = "mapa menu other";
    assert(FindMapWidget(manager.data()) == nullptr);
    MenuField<const char*>(elements.data(), 0) = "mapa menu";
    MenuField<int>(manager.data(), 0x88) = 1000;
    assert(FindMapWidget(manager.data()) == nullptr);
    assert(FindMapWidget(nullptr) == nullptr);
    const MapLimits limits{0.47f, 1, -10000, 10000, -10000, 10000, 131500, 99000};
    MapView view{0.7f, 0, 0};
    XINPUT_GAMEPAD pad{};
    assert(!UpdateMapView(view, limits, pad, 0.016f, 1920, 1080));
    pad.sThumbRX = 32767;
    assert(UpdateMapView(view, limits, pad, 0.016f, 1920, 1080));
    assert(view.x > 0 && view.y == 0 && view.zoom == 0.7f);
    // The native map offset has the opposite sign to the requested pan.
    // Both pan axes are reversed relative to the previous mapping.
    view = {0.7f, 0, 0};
    pad = {}; pad.sThumbRX = -32768;
    assert(UpdateMapView(view, limits, pad, 0.016f, 1920, 1080));
    assert(view.x < 0 && view.y == 0 && view.zoom == 0.7f);
    view = {0.7f, 0, 0};
    pad = {}; pad.sThumbRY = 32767;
    assert(UpdateMapView(view, limits, pad, 0.016f, 1920, 1080));
    assert(view.y < 0 && view.x == 0 && view.zoom == 0.7f);
    view = {0.7f, 0, 0};
    pad = {}; pad.sThumbRY = -32768;
    assert(UpdateMapView(view, limits, pad, 0.016f, 1920, 1080));
    assert(view.y > 0 && view.x == 0 && view.zoom == 0.7f);
    const MapView released = view;
    pad = {};
    assert(!UpdateMapView(view, limits, pad, 0.016f, 1920, 1080));
    assert(view.y == released.y && view.x == released.x && view.zoom == released.zoom);
    pad = {}; pad.sThumbLY = 32767;
    const float before = view.zoom;
    assert(UpdateMapView(view, limits, pad, 0.016f, 1920, 1080) && view.zoom > before);
    view.zoom = 1;
    UpdateMapView(view, limits, pad, 1, 1920, 1080);
    assert(view.zoom == 1);
    pad.sThumbLY = -32768;
    view.zoom = 0.47f;
    UpdateMapView(view, limits, pad, 1, 1920, 1080);
    assert(view.zoom == 0.47f);
    assert(!UpdateMapView(view, limits, pad, 0.016f, 0, 1080));
    assert(!UpdateMapView(view, limits, pad, -1, 1920, 1080));
    MapView capped{0.7f, 0, 0}, delayed = capped;
    pad = {}; pad.sThumbRX = 32767;
    UpdateMapView(capped, limits, pad, 0.05f, 1920, 1080);
    UpdateMapView(delayed, limits, pad, 2, 1920, 1080);
    assert(capped.x == delayed.x);
    view = {0.7f, -10000, -10000}; pad.sThumbRX = -32768; pad.sThumbRY = 32767;
    UpdateMapView(view, limits, pad, 0.05f, 1920, 1080);
    assert(view.x == -10000 && view.y == -10000);
    view = {0.7f, 10000, 10000}; pad.sThumbRX = 32767; pad.sThumbRY = -32768;
    UpdateMapView(view, limits, pad, 0.05f, 1920, 1080);
    assert(view.x == 10000 && view.y == 10000);
    MenuField<int>(manager.data(), 0x88) = 2;
    menus[0x23] = 1;
    MenuField<int>(elements.data(), 4) = 13;
    MenuField<const char*>(elements.data(), 0) = "area borrar partida on";
    MenuField<float>(elements.data(), 0x14) = 340.0f/640;
    MenuField<float>(elements.data(), 0x18) = 433.0f/480;
    MenuField<float>(elements.data(), 0x1C) = 123.0f/640;
    MenuPrompt prompts[2]{};
    const auto sourceMenus = menus;
    const auto sourceElements = elements;
    assert(CollectMenuPrompts(manager.data(),prompts,2) == 1);
    assert(prompts[0].button == RetroInput::Buttons::Button::West);
    assert(std::abs(prompts[0].x - 266.5f/640) < 0.00001f);
    assert(prompts[0].y == 433.0f/480);
    assert(menus == sourceMenus && elements == sourceElements);
    // English save/load SELECT texture starts 34px into its 128px sprite.
    // Position A by that visible label while leaving other menus alone.
    MenuField<const char*>(elements.data(), 0) = "area seleccionar on";
    MenuField<float>(elements.data(), 0x14) = 190.f/640;
    MenuField<float>(elements.data(), 0x1C) = 104.f/640;
    MenuField<const char*>(elements.data()+0x90, 0) = "fondo pantalla partidas";
    MenuField<int>(elements.data()+0x90, 4) = 8;
    assert(CollectMenuPrompts(manager.data(),prompts,2) == 1);
    assert(prompts[0].button == RetroInput::Buttons::Button::South);
    assert(std::abs(prompts[0].x - 148.f/640) < .00001f);
    MenuField<int>(elements.data()+0x90, 4) = 0;
    assert(CollectMenuPrompts(manager.data(),prompts,2) == 1);
    assert(std::abs(prompts[0].x - 126.f/640) < .00001f);
    MenuField<const char*>(elements.data(), 0) = "area borrar partida on";
    MenuField<float>(elements.data(), 0x14) = 340.f/640;
    MenuField<float>(elements.data(), 0x1C) = 123.f/640;
    menus[0x22] = 0;
    assert(CollectMenuPrompts(manager.data(),prompts,2) == 0);
    menus[0x22] = 1; menus[0x23] = 0;
    // +23 clears after loading. A ready, visible menu must retain its icons.
    assert(CollectMenuPrompts(manager.data(),prompts,2) == 1);
    menus[0x23] = 1; elements[0x0C] = 0;
    assert(CollectMenuPrompts(manager.data(),prompts,2) == 0);
    elements[0x0C] = 1;
    assert(CollectMenuPrompts(manager.data(),prompts,0) == 0);
    RetroInput::Buttons::Button button{};
    assert(MenuPromptButton("area volvermapa on",button) && button == RetroInput::Buttons::Button::North);
    assert(MenuPromptButton("area seleccionar on",button) && button == RetroInput::Buttons::Button::South);
    assert(!MenuPromptButton("area slot_1",button));
    assert(!MenuPromptButton("volver on",button));
    MenuField<const char*>(elements.data(), 0) = "fondo pantalla partidas";
    MenuField<int>(elements.data(), 4) = 8;
    assert(IsSaveLoadMenu(manager.data()));
    menus[0x22] = 0;
    assert(!IsSaveLoadMenu(manager.data()));
    menus[0x22] = 1; elements[0x0C] = 0;
    assert(!IsSaveLoadMenu(manager.data()));
    elements[0x0C] = 1;
    MenuField<const char*>(elements.data(), 0) = "fondo pantalla inicio";
    assert(!IsSaveLoadMenu(manager.data()));
    // Profile skill and purchase widgets must both be visible, type 2,
    // in the same enabled menu. Other screens retain pointer behaviour.
    assert(!IsProfileMenu(manager.data()));
    assert(!IsProfileMenu(nullptr));
    MenuField<const char*>(elements.data(), 0) = "punteria";
    MenuField<int>(elements.data(), 4) = 2;
    MenuField<const char*>(elements.data()+0x90, 0) = "compra punteria";
    MenuField<int>(elements.data()+0x90, 4) = 2;
    elements[0x0C] = elements[0x90+0x0C] = 1;
    assert(IsProfileMenu(manager.data()));
    assert(!IsSaveLoadMenu(manager.data()));
    elements[0x90+0x0C] = 0;
    assert(!IsProfileMenu(manager.data()));
    elements[0x90+0x0C] = 1;
    MenuField<int>(elements.data()+0x90, 4) = 13;
    assert(!IsProfileMenu(manager.data()));
    MenuField<int>(elements.data()+0x90, 4) = 2;
    MenuField<const char*>(elements.data()+0x90, 0) = "compra punteria other";
    assert(!IsProfileMenu(manager.data()));
    MenuField<const char*>(elements.data()+0x90, 0) = "compra punteria";
    menus[0x22] = 0;
    assert(!IsProfileMenu(manager.data()));
    menus[0x22] = 1;
    MenuField<int>(menus.data(), 0x28) = 1;
    menus[0x34+0x22] = 1;
    MenuField<int>(menus.data()+0x34, 0x28) = 1;
    MenuField<void*>(menus.data()+0x34, 0x30) = elements.data()+0x90;
    assert(!IsProfileMenu(manager.data())); // Different menus.
    // The Tasks screen has a visible task header and selection row; require
    // both in the same enabled record and avoid suppressing other menus.
    menus[0x34+0x22] = 0;
    MenuField<int>(menus.data(), 0x28) = 2;
    MenuField<const char*>(elements.data(), 0) = "cabecera tarea";
    MenuField<int>(elements.data(), 4) = 4;
    MenuField<const char*>(elements.data()+0x90, 0) = "area banda seleccion tarea 1";
    MenuField<int>(elements.data()+0x90, 4) = 13;
    assert(IsTasksMenu(manager.data()));
    assert(!IsProfileMenu(manager.data()) && !IsSaveLoadMenu(manager.data()));
    elements[0x90+0x0C] = 0;
    assert(!IsTasksMenu(manager.data()));
    elements[0x90+0x0C] = 1;
    MenuField<int>(elements.data()+0x90, 4) = 2;
    assert(!IsTasksMenu(manager.data()));
    MenuField<int>(elements.data()+0x90, 4) = 13;
    MenuField<const char*>(elements.data(), 0) = "cabecera tarea extra";
    assert(!IsTasksMenu(manager.data()));
    MenuField<const char*>(elements.data(), 0) = "cabecera tarea";
    menus[0x22] = 0;
    assert(!IsTasksMenu(manager.data()));
    menus[0x22] = 1;
    MenuField<int>(menus.data(), 0x28) = 1;
    menus[0x34+0x22] = 1;
    assert(!IsTasksMenu(manager.data()));
    assert(!IsTasksMenu(nullptr));
    std::cout << "Map controls and visible menu prompt placement/scope checks passed\n";
}

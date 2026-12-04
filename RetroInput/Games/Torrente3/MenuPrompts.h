#pragma once
#include "MenuMap.h"
#include "../../Core/ButtonImages.h"

namespace RetroInput::Torrente3 {
struct MenuPrompt { Buttons::Button button; float x, y; };
inline bool MenuPromptButton(const char* name, Buttons::Button& button) {
    if (!name || strncmp(name, "area ", 5)) return false;
    if (strstr(name, "volver") || !strcmp(name, "area cancelar on") ||
        !strcmp(name, "area controles cancelar on")) button = Buttons::Button::North;
    else if (!strcmp(name, "area seleccionar on") || !strcmp(name, "area aceptar on") ||
        !strcmp(name, "area controles aceptar on")) button = Buttons::Button::South;
    else if (!strcmp(name, "area borrar partida on")) button = Buttons::Button::West;
    else return false;
    return true;
}
// Use the live hit-area geometry so inactive screens and moving menu layouts
// cannot leave stray prompts. Call game-memory traversal inside SEH.
inline unsigned CollectMenuPrompts(void* manager, MenuPrompt* prompts, unsigned capacity) {
    if (!manager || !prompts || !capacity) return 0;
    const int menus = MenuField<int>(manager, 0x88);
    auto records = MenuField<unsigned char*>(manager, 0x8C);
    if (!records || menus <= 0 || menus > 128) return 0;
    const bool saveLoad = IsSaveLoadMenu(manager);
    unsigned found = 0;
    for (int m = 0; m < menus; ++m) {
        auto record = records + m * 0x34;
        // +23 means a load is queued, and clears once the element buffer is
        // ready. +22 and the validated buffer identify a usable active menu.
        if (!record[0x22]) continue;
        const int count = MenuField<int>(record, 0x28);
        auto elements = MenuField<unsigned char*>(record, 0x30);
        if (!elements || count <= 0 || count > 2048) continue;
        for (int i = 0; i < count; ++i) {
            auto element = elements + i * 0x90;
            if (!element[0x0C] || MenuField<int>(element, 4) != 13) continue;
            Buttons::Button button{};
            const auto name = MenuField<const char*>(element, 0);
            if (!MenuPromptButton(name, button)) continue;
            const float x = MenuField<float>(element, 0x14);
            const float y = MenuField<float>(element, 0x18);
            const float width = MenuField<float>(element, 0x1C);
            if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(width) ||
                width <= 0 || x < 0 || x > 1 || y < 0 || y > 1) continue;
            // English partidas_selec_on texture has 34px padding before SELECT;
            // its hit area starts 12px into that texture. Follow the visible
            // label by shifting this icon 22px, only on the save/load screen.
            const float labelInset = saveLoad && !strcmp(name, "area seleccionar on") ? 22.f/640 : 0;
            prompts[found++] = {button, x - width * 0.5f - 12.0f / 640 + labelInset, y};
            if (found == capacity) return found;
        }
    }
    return found;
}
}

#pragma once
#include <string>
#include <string_view>
#include "../../Core/ButtonImages.h"

namespace RetroInput::Torrente3::Prompts {
// Private transport inside a cloned native font. Never persisted into game text.
inline constexpr unsigned FirstGlyph = 1;
inline constexpr unsigned GlyphCount = Buttons::LegacyButtonCount;
// Skip TAB, LF, VT, FF and CR: dictionary lines can retain their CR ending.
inline constexpr unsigned GlyphCode(unsigned button) {
    return button < 8 ? FirstGlyph + button : 14 + button - 8;
}
inline bool Word(unsigned c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9') || c == '_' || (c >= 0xC0 && c <= 0xFF);
}
template<class Char> bool Substitute(std::basic_string_view<Char> text,
    bool vehicle, std::basic_string<Char>& result) {
    struct Token { const char* name; Buttons::Button button; };
    const Token tokens[] = {
        {"ACTION", Buttons::Button::North}, {"PUNCH", Buttons::Button::East},
        {"KICK", Buttons::Button::South},
        {"SHOOT", vehicle ? Buttons::Button::LeftShoulder : Buttons::Button::South},
        {"DUCK", Buttons::Button::LeftShoulder},
        // Spanish pack retains the English executable but translates these labels.
        {"ACCI\xD3" "N", Buttons::Button::North},
        {"PU\xD1" "ETAZO", Buttons::Button::East},
        {"PATADA", Buttons::Button::South},
        {"DISPARO", vehicle ? Buttons::Button::LeftShoulder : Buttons::Button::South},
        {"AGACHARSE", Buttons::Button::LeftShoulder}
    };
    result.clear();
    bool changed = false;
    for (size_t i = 0; i < text.size();) {
        bool found = false;
        if (i == 0 || !Word(static_cast<unsigned>(text[i - 1]))) {
            for (const auto& token : tokens) {
                const size_t length = std::char_traits<char>::length(token.name);
                if (i + length > text.size() ||
                    (i + length < text.size() && Word(static_cast<unsigned>(text[i + length])))) continue;
                size_t j = 0;
                while (j < length && text[i + j] == static_cast<Char>(static_cast<unsigned char>(token.name[j]))) ++j;
                if (j != length) continue;
                result.push_back(static_cast<Char>(GlyphCode(static_cast<unsigned>(token.button))));
                i += length;
                changed = found = true;
                break;
            }
        }
        if (!found) result.push_back(text[i++]);
    }
    return changed;
}
}

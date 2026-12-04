#include "../RetroInput/Games/Torrente3/PromptText.h"
#include <cassert>
#include <iostream>
using namespace RetroInput::Torrente3::Prompts;
using RetroInput::Buttons::Button;
int main() {
    const auto glyph = [](Button b) { return static_cast<char>(GlyphCode(static_cast<unsigned>(b))); };
    std::string result;
    assert(Substitute<char>("Press ACTION to talk.", false, result));
    assert(result == std::string("Press ") + glyph(Button::North) + " to talk.");
    assert(Substitute<char>("PUNCH or KICK. SHOOT DUCK", false, result));
    assert(result == std::string(1, glyph(Button::East)) + " or " + glyph(Button::South) + ". " +
        glyph(Button::South) + " " + glyph(Button::LeftShoulder));
    assert(Substitute<char>("SHOOT", true, result) && result == std::string(1, glyph(Button::LeftShoulder)));
    assert(Substitute<char>("Press ACTION to catch a fork and SHOOT to throw it.\r\n", false, result));
    assert(result == std::string("Press ") + glyph(Button::North) + " to catch a fork and " +
        glyph(Button::South) + " to throw it.\r\n");
    assert(Substitute<char>("Press SHOOT to fire the gun.\r", false, result));
    assert(result == std::string("Press ") + glyph(Button::South) + " to fire the gun.\r");
    assert(Substitute<char>("\tPress ACTION.\r\n", false, result));
    assert(result == std::string("\tPress ") + glyph(Button::North) + ".\r\n");
    std::wstring fork;
    assert(Substitute<wchar_t>(L"Press ACTION to catch a fork and SHOOT to throw it.\r\n", false, fork));
    assert(fork == std::wstring(L"Press ") + static_cast<wchar_t>(glyph(Button::North)) +
        L" to catch a fork and " + static_cast<wchar_t>(glyph(Button::South)) + L" to throw it.\r\n");
    assert(!Substitute<char>("FACTION ACTIONABLE ACTION_1 action Pause MAP", false, result));
    assert(result == "FACTION ACTIONABLE ACTION_1 action Pause MAP");
    assert(Substitute<char>("(ACTION), ACTION!", false, result));
    assert(result == std::string("(") + glyph(Button::North) + "), " + glyph(Button::North) + "!");
    std::wstring wide;
    assert(Substitute<wchar_t>(L"Press ACTION. \u00f1 \u20ac", false, wide));
    assert(wide == std::wstring(L"Press ") + static_cast<wchar_t>(glyph(Button::North)) + L". \u00f1 \u20ac");
    assert(Substitute<char>("Pulsa ACCI\xD3" "N para hablar.", false, result));
    assert(result == std::string("Pulsa ") + glyph(Button::North) + " para hablar.");
    assert(Substitute<char>("PU\xD1" "ETAZO PATADA DISPARO AGACHARSE", false, result));
    assert(result == std::string(1, glyph(Button::East)) + " " + glyph(Button::South) + " " +
        glyph(Button::South) + " " + glyph(Button::LeftShoulder));
    assert(Substitute<char>("DISPARO", true, result) && result == std::string(1, glyph(Button::LeftShoulder)));
    assert(Substitute<wchar_t>(L"Pulsa ACCI\u00d3N. PU\u00d1ETAZO PATADA DISPARO AGACHARSE", false, wide));
    assert(wide == std::wstring(L"Pulsa ") + static_cast<wchar_t>(glyph(Button::North)) + L". " +
        static_cast<wchar_t>(glyph(Button::East)) + L" " + static_cast<wchar_t>(glyph(Button::South)) + L" " +
        static_cast<wchar_t>(glyph(Button::South)) + L" " + static_cast<wchar_t>(glyph(Button::LeftShoulder)));
    assert(!Substitute<wchar_t>(L"REACCI\u00d3N PATADAS DISPAROS", false, wide));
    const std::string unchanged = "Press ACTION to use.";
    assert(Substitute<char>(unchanged, false, result));
    assert(unchanged == "Press ACTION to use.");
    // Already transported glyphs survive the native renderer's nested width call.
    const std::string transported = result;
    assert(!Substitute<char>(transported, false, result) && transported == result);
    assert(!Substitute<char>("", false, result) && result.empty());
    std::cout << "Torrente 3 prompt substitution checks passed\n";
}

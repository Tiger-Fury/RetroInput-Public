#include "pch.h"
#include "Prompts.h"
#include "PromptText.h"
#include "MenuPrompts.h"
#include "../../Core/AtlasUpload.h"
#include "../../Core/ControllerTypes.h"
#include <array>
#include <atomic>
#include <cstring>
#include <vector>
#include <cmath>
#include <Xinput.h>

extern "C" { BYTE g_TorrenteMoreInfo = 0; DWORD g_TorrenteMoreInfoReturn = 0x0048FD29; }
void __stdcall DrawTorrenteMenuPrompts(void* scene);
extern "C" { DWORD g_TorrenteMenuReturn = 0x00431076; DWORD g_TorrenteEnd2D = 0x00407560; }
__declspec(naked) void TorrenteMenuPromptsHook() {
    __asm {
        pushfd
        pushad
        mov ebp, esp
        sub esp, 528
        and esp, 0FFFFFFF0h
        fxsave [esp]
        fninit
        push esi
        call DrawTorrenteMenuPrompts
        fxrstor [esp]
        mov esp, ebp
        popad
        popfd
        mov ecx, dword ptr [esi+1Ch]
        call dword ptr [g_TorrenteEnd2D]
        jmp dword ptr [g_TorrenteMenuReturn]
    }
}
__declspec(naked) void TorrenteMoreInfoHook() {
    __asm {
        mov cl, byte ptr ds:[007653AEh]
        cmp byte ptr [g_TorrenteMoreInfo], 0
        je resumeNative
        or cl, 80h
    resumeNative:
        jmp dword ptr [g_TorrenteMoreInfoReturn]
    }
}

namespace RetroInput::Torrente3::Prompts {
namespace {
std::atomic<int> activeController{0};
std::atomic<bool> driving{false};
WORD currentButtons = 0, previousButtons = 0;
using SpriteRender = void (__thiscall*)(void*);
using DialogUpdate = BYTE (__thiscall*)(void*);
SpriteRender originalSprite = nullptr;
DialogUpdate originalDialog = nullptr;
using Render = void* (__cdecl*)(void*, const void*, float, void*, void*);
using Measure = float (__cdecl*)(void*, const void*, float);
Render originalRender = nullptr;
Measure originalMeasure = nullptr;
void* atlasTexture = nullptr;
Buttons::AtlasSize atlasSize{};
const Buttons::AtlasImage* uploaded = nullptr;
DWORD renderThread = 0;
bool failed = false;
wchar_t logPath[MAX_PATH]{};

void Log(const char* text) {
    if (!logPath[0]) return;
    HANDLE file = CreateFileW(logPath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD written;
    WriteFile(file, text, static_cast<DWORD>(strlen(text)), &written, nullptr);
    CloseHandle(file);
}
template<class T> T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<BYTE*>(object) + offset);
}
Buttons::Controller Artwork(int type) {
    if (type == static_cast<int>(Controllers::DeviceType::DualShock4)) return Buttons::Controller::DualShock4;
    if (type == static_cast<int>(Controllers::DeviceType::JoyCon)) return Buttons::Controller::Nintendo;
    return Controllers::IsPlayStation(type) ? Buttons::Controller::PlayStation : Buttons::Controller::Xbox;
}

// RenderWare entry points verified in the supported English executable.
bool EnsureAtlas(const Buttons::AtlasImage& image) {
    if (failed) return false;
    using CreateRaster = void* (__cdecl*)(int, int, int, int);
    using CreateTexture = void* (__cdecl*)(void*);
    using LockRaster = BYTE* (__cdecl*)(void*, unsigned, int);
    using UnlockRaster = void* (__cdecl*)(void*);
    using DestroyRaster = int (__cdecl*)(void*);
    if (!atlasTexture) {
        atlasSize = Buttons::GetButtonAtlasSize();
        // rwRASTERTYPETEXTURE | rwRASTERFORMAT8888, no mipmaps.
        void* raster = reinterpret_cast<CreateRaster>(0x005BF1E0)(atlasSize.width, atlasSize.height, 32, 0x0504);
        if (!raster) { failed = true; Log("Icon raster creation failed; keeping original prompts.\n"); return false; }
        atlasTexture = reinterpret_cast<CreateTexture>(0x005BA8A0)(raster);
        if (!atlasTexture) {
            reinterpret_cast<DestroyRaster>(0x005BF070)(raster);
            failed = true;
            Log("Icon texture creation failed; keeping original prompts.\n");
            return false;
        }
        // Linear filtering, clamp U/V. One texture for all controller packs.
        Field<unsigned>(atlasTexture, 0x50) = 0x3302;
        Log("Created reusable native controller icon texture.\n");
    }
    if (uploaded == &image) return true;
    void* raster = Field<void*>(atlasTexture, 0);
    BYTE* pixels = reinterpret_cast<LockRaster>(0x005BF280)(raster, 0, 1); // rwRASTERLOCKWRITE
    if (!pixels) { failed = true; Log("Icon raster lock failed; keeping original prompts.\n"); return false; }
    const bool copied = Field<int>(raster, 0x14) == 32 &&
        Buttons::CopyAtlasPixels(image, pixels, Field<int>(raster, 0x18), atlasSize,
            Buttons::AtlasRowOrder::TopToBottom);
    const bool unlocked = reinterpret_cast<UnlockRaster>(0x005BF040)(raster) != nullptr;
    if (!copied || !unlocked) { failed = true; Log("Icon upload failed; keeping original prompts.\n"); return false; }
    uploaded = &image;
    Log("Uploaded active controller icon pack.\n");
    return true;
}

struct Glyph {
    float advance;
    void* texture;
    float u0, v0, u1, v1;
    float unused;
    unsigned flags;
};
static_assert(sizeof(Glyph) == 0x20);
// The native font's glyph list only uses buffer and nonzero count when read.
struct GlyphList { Glyph* buffer; unsigned count; };
struct FontView {
    std::array<BYTE, 0x144> font{};
    std::vector<Glyph> glyphs;
    GlyphList list{};
    bool Build(void* source, Buttons::Controller controller) {
        const unsigned count = Field<unsigned>(source, 0x130);
        void* sourceList = Field<void*>(source, 0x134);
        if (!count || count > 4096 || !sourceList || !Field<unsigned>(sourceList, 4)) return false;
        const Glyph* data = Field<Glyph*>(sourceList, 0);
        if (!data) return false;
        // Do not overwrite control characters already meaningful to this font.
        for (unsigned i = 0; i < GlyphCount; ++i)
            if (Field<short>(source, 0x24 + GlyphCode(i) * 2) >= 0) return false;
        std::memcpy(font.data(), source, font.size());
        glyphs.assign(data, data + count);
        glyphs.reserve(count + GlyphCount);
        for (unsigned i = 0; i < GlyphCount; ++i) {
            const auto image = Buttons::GetButtonImage(controller, static_cast<Buttons::Button>(i));
            if (!image || image.width <= 0 || image.height <= 0) return false;
            Glyph glyph{};
            glyph.advance = 1.2f * image.width / image.height;
            glyph.texture = atlasTexture;
            glyph.u0 = static_cast<float>(image.x) / atlasSize.width;
            glyph.v0 = static_cast<float>(image.y) / atlasSize.height;
            glyph.u1 = static_cast<float>(image.x + image.width) / atlasSize.width;
            glyph.v1 = static_cast<float>(image.y + image.height) / atlasSize.height;
            Field<short>(font.data(), 0x24 + GlyphCode(i) * 2) = static_cast<short>(count + i);
            glyphs.push_back(glyph);
        }
        list = {glyphs.data(), static_cast<unsigned>(glyphs.size())};
        Field<unsigned>(font.data(), 0x130) = list.count;
        Field<void*>(font.data(), 0x134) = &list;
        return true;
    }
};
struct PromptView {
    std::string narrow;
    std::wstring wide;
    const void* text = nullptr;
    bool Prepare(void* font, const void* input) {
        if (!font || !input) return false;
        // Font bit 1 is UTF-16; otherwise this backend consumes single bytes.
        if (Field<unsigned>(font, 0x10) & 2) {
            const wchar_t* value = static_cast<const wchar_t*>(input);
            const size_t length = wcsnlen_s(value, 8192);
            if (length == 8192 || !Substitute<wchar_t>({value, length}, driving.load(), wide)) return false;
            text = wide.c_str();
        } else {
            const char* value = static_cast<const char*>(input);
            const size_t length = strnlen_s(value, 8192);
            if (length == 8192 || !Substitute<char>({value, length}, driving.load(), narrow)) return false;
            text = narrow.c_str();
        }
        return true;
    }
};

void* __cdecl RenderPrompt(void* font, const void* text, float height, void* position, void* brush) {
    const int type = activeController.load();
    if (!type || failed) return originalRender(font, text, height, position, brush);
    if (!renderThread) renderThread = GetCurrentThreadId();
    if (renderThread != GetCurrentThreadId()) return originalRender(font, text, height, position, brush);
    try {
        PromptView prompt;
        if (prompt.Prepare(font, text)) {
            const auto controller = Artwork(type);
            const auto image = Buttons::GetButtonImage(controller, Buttons::Button::North);
            FontView view;
            if (image && EnsureAtlas(*image.atlas) && view.Build(font, controller)) {
                static bool reported = false;
                if (!reported) { Log("Drawing inline controller icons in native prompts.\n"); reported = true; }
                originalRender(view.font.data(), prompt.text, height, position, brush);
                return font;
            }
        }
    } catch (...) { Log("Icon preparation failed; keeping original prompt.\n"); }
    return originalRender(font, text, height, position, brush);
}
float __cdecl MeasurePrompt(void* font, const void* text, float height) {
    const int type = activeController.load();
    if (type && uploaded && !failed && renderThread == GetCurrentThreadId()) {
        try {
            PromptView prompt;
            FontView view;
            if (prompt.Prepare(font, text) && view.Build(font, Artwork(type)))
                return originalMeasure(view.font.data(), prompt.text, height);
        } catch (...) {}
    }
    return originalMeasure(font, text, height);
}

// CSprite2D's four pretransformed vertices (00424030), copied for each draw.
struct SpriteVertex { float x, y, z, rhw; unsigned color; float u, v; };
static_assert(sizeof(SpriteVertex) == 0x1C);
using SpriteCopy = std::array<BYTE, 0xF4>;
SpriteVertex menuDepth{};
bool menuDepthValid = false;
void DrawNativeSprite(void* sprite) {
    originalSprite(sprite);
    if (!Field<BYTE>(sprite, 0x28)) return;
    const auto& vertex = Field<SpriteVertex>(sprite, 0x2C);
    if (std::isfinite(vertex.z) && std::isfinite(vertex.rhw) && vertex.rhw > 0) {
        menuDepth = vertex;
        menuDepthValid = true;
    }
}
bool PrepareMenuSprite(SpriteCopy& sprite, const MenuPrompt& prompt,
    const Buttons::ButtonImage& image, int width, int height, const SpriteVertex& depth) {
    if (width <= 0 || height <= 0 || !std::isfinite(depth.z) ||
        !std::isfinite(depth.rhw) || depth.rhw <= 0 || !image ||
        image.width <= 0 || image.height <= 0) return false;
    const float halfHeight = 8.0f * height / 480;
    const float halfWidth = 8.0f * width / 640 * image.width / image.height;
    const float x = prompt.x * width, y = prompt.y * height;
    const float u0 = static_cast<float>(image.x) / atlasSize.width;
    const float u1 = static_cast<float>(image.x + image.width) / atlasSize.width;
    const float v0 = static_cast<float>(image.y) / atlasSize.height;
    const float v1 = static_cast<float>(image.y + image.height) / atlasSize.height;
    auto* quad = reinterpret_cast<SpriteVertex*>(sprite.data() + 0x2C);
    quad[0] = {x + halfWidth,y - halfHeight,depth.z,depth.rhw,0xFFFFFFFF,u1,v0};
    quad[1] = {x + halfWidth,y + halfHeight,depth.z,depth.rhw,0xFFFFFFFF,u1,v1};
    quad[2] = {x - halfWidth,y - halfHeight,depth.z,depth.rhw,0xFFFFFFFF,u0,v0};
    quad[3] = {x - halfWidth,y + halfHeight,depth.z,depth.rhw,0xFFFFFFFF,u0,v1};
    Field<BYTE>(sprite.data(), 0x28) = 1;
    // Already transformed. Never call 00422F50 after the UI scene's context
    // has been released: its 00597FE0 result no longer has a viewport at +60.
    Field<BYTE>(sprite.data(), 0xF0) = 0;
    Field<void*>(sprite.data(), 0xA8) = atlasTexture;
    return true;
}
bool ReadSceneMenuPrompts(void* scene, MenuPrompt* prompts, unsigned& count) {
    __try {
        void* game = *reinterpret_cast<void**>(0x00761AE8);
        if (!game || scene != Field<void*>(game, 0x238)) return false;
        void* owner = Field<void*>(game, 0x220);
        if (!owner) return false;
        count = CollectMenuPrompts(Field<void*>(owner, 0x240), prompts, 32);
        return count != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void DrawMenuPrompts(void* scene) {
    const int type = activeController.load();
    if (!type || failed) return;
    MenuPrompt prompts[32]{};
    unsigned count = 0;
    if (!ReadSceneMenuPrompts(scene, prompts, count)) return;
    RECT bounds{};
    HWND window = GetForegroundWindow();
    DWORD process = 0;
    if (!window || !GetWindowThreadProcessId(window, &process) ||
        process != GetCurrentProcessId() || !GetClientRect(window, &bounds) || !menuDepthValid) return;
    if (!renderThread) renderThread = GetCurrentThreadId();
    if (renderThread != GetCurrentThreadId()) return;
    try {
        for (unsigned i = 0; i < count; ++i) {
            const auto image = Buttons::GetButtonImage(Artwork(type), prompts[i].button);
            if (!image || !EnsureAtlas(*image.atlas)) return;
            SpriteCopy sprite{};
            if (PrepareMenuSprite(sprite, prompts[i], image, bounds.right, bounds.bottom, menuDepth))
                originalSprite(sprite.data());
        }
    } catch (...) { Log("Menu prompt preparation failed; keeping native menu.\n"); }
}
enum class DialogSpriteKind { Accept, MoreInfo, Cancel };
bool PrepareMissionSprites(SpriteCopy& label, SpriteCopy& icon,
    const Buttons::ButtonImage& image, DialogSpriteKind kind = DialogSpriteKind::Accept) {
    auto* vertices = reinterpret_cast<SpriteVertex*>(label.data() + 0x2C);
    float left = vertices[0].x, right = left, top = vertices[0].y, bottom = top;
    float u0 = vertices[0].u, u1 = u0;
    for (unsigned i = 0; i < 4; ++i) {
        left = (std::min)(left, vertices[i].x); right = (std::max)(right, vertices[i].x);
        top = (std::min)(top, vertices[i].y); bottom = (std::max)(bottom, vertices[i].y);
        u0 = (std::min)(u0, vertices[i].u); u1 = (std::max)(u1, vertices[i].u);
    }
    if (!(right > left && bottom > top && u1 > u0)) return false;
    // Native English 128x32 textures: Accept mouse at0..25, More Info
    // plus after28px padding, and Cancel mouse at48..71. Keep label text.
    const bool moreInfo = kind == DialogSpriteKind::MoreInfo;
    const bool cancel = kind == DialogSpriteKind::Cancel;
    const float cut = (cancel ? 72.f : moreInfo ? 56.f : 26.f) / 128;
    const float center = (cancel ? 60.f : moreInfo ? 42.f : 13.f) / 128;
    icon = label;
    auto* icons = reinterpret_cast<SpriteVertex*>(icon.data() + 0x2C);
    const float iconHeight = (bottom - top) * 24 / 32;
    const float iconWidth = iconHeight * image.width / image.height;
    const float iconLeft = left + (right - left) * center - iconWidth * 0.5f;
    const float iconTop = (top + bottom - iconHeight) * 0.5f;
    for (unsigned i = 0; i < 4; ++i) {
        const bool onLeft = vertices[i].x < (left + right) * 0.5f;
        const bool onTop = vertices[i].y < (top + bottom) * 0.5f;
        if (onLeft) {
            vertices[i].x = left + (right - left) * cut;
            vertices[i].u = u0 + (u1 - u0) * cut;
        }
        icons[i].x = iconLeft + (onLeft ? 0 : iconWidth);
        icons[i].y = iconTop + (onTop ? 0 : iconHeight);
        icons[i].u = static_cast<float>(image.x + (onLeft ? 0 : image.width)) / atlasSize.width;
        icons[i].v = static_cast<float>(image.y + (onTop ? 0 : image.height)) / atlasSize.height;
        icons[i].color |= 0x00FFFFFF; // Preserve native fade alpha, keep artwork untinted.
    }
    Field<BYTE>(label.data(), 0xF0) = 0;
    Field<BYTE>(icon.data(), 0xF0) = 0;
    Field<void*>(icon.data(), 0xA8) = atlasTexture;
    return true;
}

void __fastcall RenderMissionSprite(void* sprite, void*) {
    const int type = activeController.load();
    if (!type || failed || !Field<BYTE>(sprite, 0x28)) { DrawNativeSprite(sprite); return; }
    void* texture = Field<void*>(sprite, 0xA8);
    if (!texture) { DrawNativeSprite(sprite); return; }
    const char* name = static_cast<char*>(texture) + 0x10;
    Buttons::Button button;
    DialogSpriteKind kind{};
    if (!strcmp(name, "ventana_dialogos_aceptar")) button = Buttons::Button::South;
    else if (!strcmp(name, "ventana_dialogos_sabermas")) {
        button = Buttons::Button::West; kind = DialogSpriteKind::MoreInfo;
    } else if (!strcmp(name, "ventana_dialogos_cancelar")) {
        button = Buttons::Button::West; kind = DialogSpriteKind::Cancel;
    }
    else { DrawNativeSprite(sprite); return; }
    if (!renderThread) renderThread = GetCurrentThreadId();
    if (renderThread != GetCurrentThreadId()) { DrawNativeSprite(sprite); return; }
    try {
        const auto image = Buttons::GetButtonImage(Artwork(type), button);
        if (image && EnsureAtlas(*image.atlas)) {
            SpriteCopy label{}, icon{};
            memcpy(label.data(), sprite, label.size());
            if (Field<BYTE>(label.data(), 0xF0))
                reinterpret_cast<SpriteRender>(0x00422F50)(label.data());
            if (PrepareMissionSprites(label, icon, image, kind)) {
                originalSprite(label.data());
                originalSprite(icon.data());
                return;
            }
        }
    } catch (...) { Log("Mission sprite preparation failed; keeping native graphic.\n"); }
    DrawNativeSprite(sprite);
}

bool IsMissionOffer(void* dialog) {
    return Field<unsigned>(dialog, 0xDC) == 3 &&
        Field<BYTE>(dialog, 0xC8) && Field<BYTE>(dialog, 0xC9) &&
        !Field<BYTE>(dialog, 0xF0) && !Field<BYTE>(dialog, 0xF1);
}
bool IsConversationClose(void* dialog) {
    const auto mode = Field<unsigned>(dialog, 0xDC);
    return (mode == 1 || mode == 2) &&
        Field<BYTE>(dialog, 0xC8) && Field<BYTE>(dialog, 0xC9) &&
        !Field<BYTE>(dialog, 0xF0) && !Field<BYTE>(dialog, 0xF1);
}
BYTE __fastcall UpdateMissionDialog(void* dialog, void*) {
    // Mode3: A accepts / X more info. Modes1/2: X closes via native right click.
    const bool offer = activeController.load() && IsMissionOffer(dialog);
    const bool close = activeController.load() && IsConversationClose(dialog);
    float* mouse = nullptr;
    float oldCurrent = 0, oldPrevious = 0;
    if (offer || close) {
        const auto game = *reinterpret_cast<const uintptr_t*>(0x00761AE8);
        void* owner = Field<void*>(reinterpret_cast<void*>(game), 0x220);
        // 0048FC9B queries25h left-click, 0048FCE6 queries26h right-click.
        // Restore both current/history slots after the native dialog update.
        mouse = reinterpret_cast<float*>(static_cast<BYTE*>(owner) + (close ? 0xEC : 0xE8));
        oldCurrent = mouse[0]; oldPrevious = mouse[0xF0 / sizeof(float)];
        const WORD button = close ? XINPUT_GAMEPAD_X : XINPUT_GAMEPAD_A;
        mouse[0] = (currentButtons & button) ? 1.0f : 0;
        mouse[0xF0 / sizeof(float)] = (previousButtons & button) ? 1.0f : 0;
    }
    g_TorrenteMoreInfo = offer && (currentButtons & XINPUT_GAMEPAD_X);
    const BYTE result = originalDialog(dialog);
    g_TorrenteMoreInfo = 0;
    if (mouse) { mouse[0] = oldCurrent; mouse[0xF0 / sizeof(float)] = oldPrevious; }
    return result;
}

struct Hook {
    BYTE* target;
    const BYTE* signature;
    size_t size;
    void* replacement;
    BYTE* trampoline = nullptr;
    DWORD protection = 0;
    bool Prepare() {
        if (memcmp(target, signature, size)) return false;
        trampoline = static_cast<BYTE*>(VirtualAlloc(nullptr, size + 5, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!trampoline) return false;
        memcpy(trampoline, target, size);
        trampoline[size] = 0xE9;
        const auto back = static_cast<std::int32_t>((target + size) - (trampoline + size + 5));
        memcpy(trampoline + size + 1, &back, 4);
        FlushInstructionCache(GetCurrentProcess(), trampoline, size + 5);
        return VirtualProtect(target, size, PAGE_EXECUTE_READWRITE, &protection) != FALSE;
    }
    void Apply() {
        const auto relative = static_cast<std::int32_t>(static_cast<BYTE*>(replacement) - target - 5);
        target[0] = 0xE9;
        memcpy(target + 1, &relative, 4);
        for (size_t i = 5; i < size; ++i) target[i] = 0x90;
        FlushInstructionCache(GetCurrentProcess(), target, size);
        DWORD ignored;
        VirtualProtect(target, size, protection, &ignored);
    }
    void Cancel() {
        if (protection) { DWORD ignored; VirtualProtect(target, size, protection, &ignored); }
        if (trampoline) VirtualFree(trampoline, 0, MEM_RELEASE);
    }
};
}
void SetInput(int controllerType, bool vehicle, WORD buttons) {
    previousButtons = currentButtons;
    currentButtons = controllerType ? buttons : 0;
    driving.store(vehicle);
    activeController.store(controllerType);
}
bool Install(void* module) {
    if (originalRender) return true;
    if (GetModuleFileNameW(static_cast<HMODULE>(module), logPath, MAX_PATH)) {
        wchar_t* slash = wcsrchr(logPath, L'\\');
        if (!slash || wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - logPath), L"Torrente3Icons.log")) logPath[0] = 0;
    }
    Buttons::InitializeButtonImages(module);
    // Complete instructions, no PC-relative operands in either prologue.
    static constexpr BYTE renderBytes[] = {0x81,0xEC,0xC8,0,0,0};
    static constexpr BYTE measureBytes[] = {0x83,0xEC,0x0C,0x53,0x55};
    Hook render{reinterpret_cast<BYTE*>(0x00595890), renderBytes, sizeof(renderBytes), reinterpret_cast<void*>(&RenderPrompt)};
    Hook measure{reinterpret_cast<BYTE*>(0x005964C0), measureBytes, sizeof(measureBytes), reinterpret_cast<void*>(&MeasurePrompt)};
    static constexpr BYTE spriteBytes[] = {0x83,0xEC,0x08,0x56,0x8B,0xF1};
    static constexpr BYTE dialogBytes[] = {0x56,0x8B,0xF1,0x8A,0x86,0x34,0x01,0,0};
    static constexpr BYTE moreBytes[] = {0x8A,0x0D,0xAE,0x53,0x76,0};
    Hook sprite{reinterpret_cast<BYTE*>(0x00424030), spriteBytes, sizeof(spriteBytes), reinterpret_cast<void*>(&RenderMissionSprite)};
    Hook dialog{reinterpret_cast<BYTE*>(0x0048FC10), dialogBytes, sizeof(dialogBytes), reinterpret_cast<void*>(&UpdateMissionDialog)};
    Hook more{reinterpret_cast<BYTE*>(0x0048FD23), moreBytes, sizeof(moreBytes), reinterpret_cast<void*>(&TorrenteMoreInfoHook)};
    // End of the UI scene, before native End2D. The naked hook replays this
    // relative call explicitly; its allocated trampoline is never executed.
    static constexpr BYTE menuBytes[] = {0x8B,0x4E,0x1C,0xE8,0xEA,0x64,0xFD,0xFF};
    Hook menu{reinterpret_cast<BYTE*>(0x0043106E), menuBytes, sizeof(menuBytes), reinterpret_cast<void*>(&TorrenteMenuPromptsHook)};
    if (!render.Prepare() || !measure.Prepare() || !sprite.Prepare() || !dialog.Prepare() || !more.Prepare() || !menu.Prepare()) {
        render.Cancel(); measure.Cancel(); sprite.Cancel(); dialog.Cancel(); more.Cancel(); menu.Cancel();
        Log("Font signatures or hook setup failed; keeping original prompts.\n");
        return false;
    }
    originalRender = reinterpret_cast<Render>(render.trampoline);
    originalMeasure = reinterpret_cast<Measure>(measure.trampoline);
    originalSprite = reinterpret_cast<SpriteRender>(sprite.trampoline);
    originalDialog = reinterpret_cast<DialogUpdate>(dialog.trampoline);
    more.Apply(); dialog.Apply(); sprite.Apply(); measure.Apply(); render.Apply(); menu.Apply();
    Log("Native prompt render and measurement hooks installed.\n");
    return true;
}
}
void __stdcall DrawTorrenteMenuPrompts(void* scene) {
    RetroInput::Torrente3::Prompts::DrawMenuPrompts(scene);
}

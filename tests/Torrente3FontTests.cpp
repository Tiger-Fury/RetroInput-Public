// Exercise the native-font view without calling any fixed-address game API.
#include "../RetroInput/Games/Torrente3/Prompts.cpp"
#include <cassert>
#include <iostream>
using namespace RetroInput::Torrente3::Prompts;
int main() {
    atlasSize = RetroInput::Buttons::GetButtonAtlasSize();
    std::array<BYTE, 0x144> source{};
    for (unsigned i = 0; i < 128; ++i) Field<short>(source.data(), 0x24 + i * 2) = -1;
    Glyph originalGlyph{};
    originalGlyph.advance = 0.75f;
    GlyphList originalList{&originalGlyph, 1};
    Field<unsigned>(source.data(), 0x130) = 1;
    Field<void*>(source.data(), 0x134) = &originalList;
    Field<short>(source.data(), 0x24 + 'A' * 2) = 0;
    Field<unsigned>(source.data(), 0x10) = 2;
    const auto before = source;
    FontView view;
    assert(view.Build(source.data(), RetroInput::Buttons::Controller::Xbox));
    assert(source == before && originalList.buffer == &originalGlyph && originalList.count == 1);
    assert(view.glyphs.size() == 1 + GlyphCount && view.glyphs[0].advance == 0.75f);
    assert(Field<unsigned>(view.font.data(), 0x10) == 2);
    assert(Field<short>(view.font.data(), 0x24 + 'A' * 2) == 0);
    assert(Field<void*>(view.font.data(), 0x134) == &view.list);
    assert(view.list.buffer == view.glyphs.data() && view.list.count == 1 + GlyphCount);
    for (unsigned i = 0; i < GlyphCount; ++i) {
        assert(GlyphCode(i) < 128 && (GlyphCode(i) < 9 || GlyphCode(i) > 13));
        assert(Field<short>(view.font.data(), 0x24 + GlyphCode(i) * 2) == 1 + i);
        const auto& glyph = view.glyphs[1+i];
        assert(glyph.advance > 0 && glyph.u0 >= 0 && glyph.v0 >= 0);
        assert(glyph.u1 > glyph.u0 && glyph.v1 > glyph.v0 && glyph.u1 <= 1 && glyph.v1 <= 1);
    }
    // Ordinary dictionary whitespace must never turn into a controller icon.
    for (unsigned c = 9; c <= 13; ++c)
        assert(Field<short>(view.font.data(), 0x24 + c * 2) == Field<short>(source.data(), 0x24 + c * 2));
    Field<short>(source.data(), 0x24 + GlyphCode(0) * 2) = 0;
    assert(!view.Build(source.data(), RetroInput::Buttons::Controller::Xbox));
    source = before;
    Field<unsigned>(source.data(), 0x130) = 5000;
    assert(!view.Build(source.data(), RetroInput::Buttons::Controller::Xbox));
    source = before;
    Field<void*>(source.data(), 0x134) = nullptr;
    assert(!view.Build(source.data(), RetroInput::Buttons::Controller::Xbox));
    SpriteCopy sprite{};
    auto* quad = reinterpret_cast<SpriteVertex*>(sprite.data() + 0x2C);
    quad[0] = {128,0,1,1,0x80FFFFFF,1,0};
    quad[1] = {128,32,1,1,0x80FFFFFF,1,1};
    quad[2] = {0,0,1,1,0x80FFFFFF,0,0};
    quad[3] = {0,32,1,1,0x80FFFFFF,0,1};
    const auto originalSprite = sprite;
    for (auto kind : {DialogSpriteKind::Accept, DialogSpriteKind::MoreInfo, DialogSpriteKind::Cancel}) {
        auto label = sprite;
        SpriteCopy icon{};
        const auto button = kind == DialogSpriteKind::Accept ? RetroInput::Buttons::Button::South : RetroInput::Buttons::Button::West;
        const auto image = RetroInput::Buttons::GetButtonImage(RetroInput::Buttons::Controller::Xbox, button);
        const bool moreInfo = kind == DialogSpriteKind::MoreInfo;
        const bool cancel = kind == DialogSpriteKind::Cancel;
        assert(PrepareMissionSprites(label, icon, image, kind));
        assert(sprite == originalSprite);
        auto* labels = reinterpret_cast<SpriteVertex*>(label.data() + 0x2C);
        auto* icons = reinterpret_cast<SpriteVertex*>(icon.data() + 0x2C);
        const float cut = cancel ? 72.f : moreInfo ? 56.f : 26.f;
        assert(labels[2].x == cut && labels[2].u == cut/128);
        assert(labels[0].x == 128 && labels[0].u == 1);
        for (unsigned i=0; i<4; ++i) {
            assert(icons[i].x >= (cancel ? 48 : moreInfo ? 28 : 0) && icons[i].x <= cut && icons[i].y >= 0 && icons[i].y <= 32);
            assert(icons[i].u >= 0 && icons[i].u <= 1 && icons[i].v >= 0 && icons[i].v <= 1);
            assert(icons[i].color == 0x80FFFFFF);
        }
    }
    std::array<BYTE,0x144> dialog{};
    for (const auto& size : {std::pair{640,480},std::pair{2560,1440}}) {
        SpriteCopy menu{};
        const auto image = RetroInput::Buttons::GetButtonImage(RetroInput::Buttons::Controller::Xbox,
            RetroInput::Buttons::Button::North);
        SpriteVertex depth{0,0,0.01f,2.0f,0,0,0};
        assert(PrepareMenuSprite(menu,{RetroInput::Buttons::Button::North,0.2f,0.9f},
            image,size.first,size.second,depth));
        // Regression: an overlay must never request native geometry rebuild.
        // 00422F50 cannot run at this hook point; the UI context is gone.
        assert(Field<BYTE>(menu.data(),0xF0) == 0);
        const auto* vertices = reinterpret_cast<const SpriteVertex*>(menu.data()+0x2C);
        for(unsigned i=0;i<4;++i) {
            assert(vertices[i].z == depth.z && vertices[i].rhw == depth.rhw);
            assert(vertices[i].x > 0 && vertices[i].x < size.first);
            assert(vertices[i].y > 0 && vertices[i].y < size.second);
            assert(vertices[i].color == 0xFFFFFFFF);
        }
        assert(vertices[0].x > vertices[2].x && vertices[1].y > vertices[0].y);
        assert(!PrepareMenuSprite(menu,{},image,0,size.second,depth));
        depth.rhw=0;
        assert(!PrepareMenuSprite(menu,{},image,size.first,size.second,depth));
    }
    Field<unsigned>(dialog.data(),0xDC)=3;
    Field<BYTE>(dialog.data(),0xC8)=Field<BYTE>(dialog.data(),0xC9)=1;
    assert(IsMissionOffer(dialog.data()));
    for(unsigned flag : {0xC8,0xC9,0xF0,0xF1}) {
        Field<BYTE>(dialog.data(),flag)^=1;
        assert(!IsMissionOffer(dialog.data()));
        Field<BYTE>(dialog.data(),flag)^=1;
    }
    Field<unsigned>(dialog.data(),0xDC)=2;
    assert(!IsMissionOffer(dialog.data()));
    for(unsigned mode : {1u,2u}) {
        Field<unsigned>(dialog.data(),0xDC)=mode;
        assert(IsConversationClose(dialog.data()) && !IsMissionOffer(dialog.data()));
        for(unsigned flag : {0xC8,0xC9,0xF0,0xF1}) {
            Field<BYTE>(dialog.data(),flag)^=1;
            assert(!IsConversationClose(dialog.data()));
            Field<BYTE>(dialog.data(),flag)^=1;
        }
    }
    for(unsigned mode : {0u,3u}) {
        Field<unsigned>(dialog.data(),0xDC)=mode;
        assert(!IsConversationClose(dialog.data()));
    }
    std::cout << "Native font, mission sprite bounds, source preservation and dialog scope checks passed\n";
}

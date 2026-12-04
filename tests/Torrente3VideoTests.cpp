#include "Games/Torrente3/VideoSkip.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
BYTE escapeDown=0;
WORD controllerButtons=0;
float fixtureXmm=2.5f;
WORD PollFixture() { return controllerButtons; }
__declspec(naked) void EscapeFixture() {
    __asm {
        mov eax,11223300h
        mov al,escapeDown
        mov ecx,55667788h
        mov edx,13572468h
        movss xmm0,fixtureXmm
        fld1
        stc
        ret
    }
}
void Check(BYTE native, WORD buttons) {
    escapeDown=native; controllerButtons=buttons;
    VideoSkip::pollButtons=PollFixture;
    VideoSkip::originalEscape=reinterpret_cast<DWORD>(&EscapeFixture);
    VideoSkip::consumeStart=false;
    auto hook=&VideoSkip::Hook;
    DWORD before=0,after=0,eaxValue=0,ecxValue=0,edxValue=0,flags=0;
    float xmmValue=0,x87Value=0;
    __asm {
        fninit
        mov before,esp
        call dword ptr [hook]
        pushfd
        pop flags
        mov after,esp
        mov eaxValue,eax
        mov ecxValue,ecx
        mov edxValue,edx
        movss xmmValue,xmm0
        fstp x87Value
    }
    const bool start=(buttons&XINPUT_GAMEPAD_START)!=0;
    assert(before==after && ecxValue==0x55667788 && edxValue==0x13572468);
    assert(eaxValue==(0x11223300u|static_cast<unsigned>(native||start)));
    assert((flags&1) && xmmValue==2.5f && x87Value==1.f);
    assert(VideoSkip::consumeStart==start);
}
int main() {
    for(BYTE native : {BYTE{0},BYTE{1}})
        for(WORD buttons : {WORD{0},WORD{XINPUT_GAMEPAD_A},WORD{XINPUT_GAMEPAD_START}})
            Check(native,buttons);
    VideoSkip::consumeStart=true;
    XINPUT_GAMEPAD pad{};pad.wButtons=XINPUT_GAMEPAD_START|XINPUT_GAMEPAD_A;
    VideoSkip::FilterGameplayStart(pad);
    assert(pad.wButtons==XINPUT_GAMEPAD_A && VideoSkip::consumeStart);
    pad.wButtons=0;VideoSkip::FilterGameplayStart(pad);
    assert(!VideoSkip::consumeStart);
    pad.wButtons=XINPUT_GAMEPAD_START;VideoSkip::FilterGameplayStart(pad);
    assert(pad.wButtons==XINPUT_GAMEPAD_START);
    std::puts("Video Escape/Start extension, hook state preservation and gameplay release guard passed.");
}

#include "Games/Torrente3/WorldFix.h"
#include <cassert>
#include <cstdio>
float nativeXmm = 1.25f;
__declspec(naked) void NativeRateFixture() {
    __asm {
        mov eax, 11223344h
        mov ecx, 55667788h
        mov edx, 13572468h
        movss xmm0, nativeXmm
        fld1
        stc
        ret
    }
}
void Check(bool faultPath) {
    WorldFix::smoothVisiblePedestrians = faultPath;
    WorldFix::originalRate = reinterpret_cast<DWORD>(&NativeRateFixture);
    auto hook = &WorldFix::RateHook;
    DWORD before=0,after=0,eaxValue=0,ecxValue=0,edxValue=0,flags=0;
    float xmmValue=0,x87Value=0;
    __asm {
        fninit
        mov before, esp
        xor ecx, ecx // Invalid component tests the SEH fallback when enabled.
        call dword ptr [hook]
        pushfd
        pop flags
        mov after, esp
        mov eaxValue, eax
        mov ecxValue, ecx
        mov edxValue, edx
        movss xmmValue, xmm0
        fstp x87Value
    }
    assert(before==after);
    assert(eaxValue==0x11223344 && ecxValue==0x55667788 && edxValue==0x13572468);
    assert((flags&1)!=0 && xmmValue==1.25f && x87Value==1.f);
    assert(!WorldFix::smoothVisiblePedestrians);
}
int main() {
    Check(false);
    Check(true);
    std::puts("World hook stack, native return registers, CF, x87, SSE and guarded-fault preservation passed.");
}

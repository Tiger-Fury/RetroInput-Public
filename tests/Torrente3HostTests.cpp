#include <Windows.h>
#include <cassert>
#include <cstdio>

int wmain(int argc, wchar_t** argv)
{
    assert(argc == 2);
    HMODULE module = LoadLibraryW(argv[1]);
    assert(module);
    using StartHook = BOOL (*)();
    const auto start = reinterpret_cast<StartHook>(GetProcAddress(module, "StartControllerHook"));
    assert(start);
    // A PE32 test program must be rejected before touching any game addresses.
    assert(!start());
    std::puts("Unsupported-host guard passed");
    // The library has an initialization worker; process teardown owns unloading.
}

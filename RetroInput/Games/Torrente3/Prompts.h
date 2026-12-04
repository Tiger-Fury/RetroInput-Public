#pragma once
#include <Windows.h>
namespace RetroInput::Torrente3::Prompts {
bool Install(void* module);
void SetInput(int controllerType, bool vehicle, WORD buttons = 0);
}

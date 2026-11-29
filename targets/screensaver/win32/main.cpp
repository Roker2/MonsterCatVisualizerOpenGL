// SPDX-License-Identifier: MIT

#include <Windows.h>

#include <exception>
#include <string_view>

#include "screensaver.h"

int WINAPI wWinMain(
    HINSTANCE,
    HINSTANCE,
    PWSTR commandLine,
    int)
{
    try
    {
        const std::wstring_view args{commandLine};

        if (args == L"/s" || args == L"/S")
            return monsterCatVisualizerOpenGL::screensaver::runScreensaver();

        // TODO: implement configuration and preview.

        return 0;
    }
    catch (const std::exception& error)
    {
        OutputDebugStringA(error.what());
        return 1;
    }
}

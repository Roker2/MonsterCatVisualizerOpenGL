// SPDX-License-Identifier: MIT

#include <Windows.h>

#include <exception>

#include "screensaver.h"
#include "commandLineParser.h"

int WINAPI wWinMain(
    HINSTANCE,
    HINSTANCE,
    PWSTR commandLine,
    int)
{
    using namespace monsterCatVisualizerOpenGL::screensaver;

    try
    {
        const CommandLineParser parser{commandLine};

        switch (parser.getMode())
        {
            case LaunchMode::Screensaver:
                return runScreensaver();

            case LaunchMode::Preview:
                return runPreview(parser.getPreviewHandle());

            case LaunchMode::Configuration:
                // TODO: implement configuration.
                return 0;

            case LaunchMode::Undefined:
                return 0;
        }

        return 0;
    }
    catch (const std::exception& error)
    {
        OutputDebugStringA(error.what());
        return 1;
    }
}

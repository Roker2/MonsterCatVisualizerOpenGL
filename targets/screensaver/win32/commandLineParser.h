// SPDX-License-Identifier: MIT

#pragma once

#include <Windows.h>

#include <string_view>

namespace monsterCatVisualizerOpenGL::screensaver
{

enum class LaunchMode
{
    Undefined,
    Screensaver,
    Preview,
    Configuration
};

class CommandLineParser
{
public:
    explicit CommandLineParser(std::wstring_view commandLine);

    LaunchMode getMode() const noexcept { return m_mode; }
    HWND getPreviewHandle() const;

private:
    static std::wstring_view nextToken(std::wstring_view& args);
    static LaunchMode parseMode(std::wstring_view token);
    static HWND parsePreviewHandle(std::wstring_view token);

    LaunchMode m_mode{LaunchMode::Undefined};
    HWND m_previewHandle{};
};

} // namespace monsterCatVisualizerOpenGL::screensaver

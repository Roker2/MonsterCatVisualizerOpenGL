// SPDX-License-Identifier: MIT

#include "commandLineParser.h"

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace monsterCatVisualizerOpenGL::screensaver
{

CommandLineParser::CommandLineParser(std::wstring_view commandLine)
{
    m_mode = parseMode(nextToken(commandLine));

    switch (m_mode)
    {
        case LaunchMode::Preview:
            m_previewHandle = parsePreviewHandle(nextToken(commandLine));
            break;
        case LaunchMode::Screensaver:
            break;
        case LaunchMode::Configuration:
            return;
        case LaunchMode::Undefined:
            return;
    }

    if (!nextToken(commandLine).empty())
        throw std::invalid_argument("Unexpected command line arguments");
}

HWND CommandLineParser::getPreviewHandle() const
{
    if (m_mode != LaunchMode::Preview)
        throw std::logic_error("Invalid launch mode");

    return m_previewHandle;
}

std::wstring_view CommandLineParser::nextToken(std::wstring_view& args)
{
    constexpr auto separators = L" \t\r\n\v\f:";

    const auto begin = args.find_first_not_of(separators);

    if (begin == std::wstring_view::npos)
    {
        args = {};
        return {};
    }

    args.remove_prefix(begin);

    const auto end = args.find_first_of(separators);

    const auto token = args.substr(0, end);
    args.remove_prefix(token.size());

    return token;
}

LaunchMode CommandLineParser::parseMode(std::wstring_view token)
{
    if (token == L"/s" || token == L"/S")
        return LaunchMode::Screensaver;

    if (token == L"/p" || token == L"/P")
        return LaunchMode::Preview;

    if (token == L"/c" || token == L"/C")
        return LaunchMode::Configuration;

    return LaunchMode::Undefined;
}

HWND CommandLineParser::parsePreviewHandle(std::wstring_view token)
{
    if (token.empty())
        throw std::invalid_argument("Missing preview window handle");

    constexpr auto maxHandle = std::numeric_limits<std::uintptr_t>::max();

    std::uintptr_t handle{};

    for (const auto ch : token)
    {
        if (ch < L'0' || ch > L'9')
            throw std::invalid_argument("Invalid preview window handle");

        const auto digit = static_cast<std::uintptr_t>(ch - L'0');

        if (handle > (maxHandle - digit) / 10)
            throw std::out_of_range("Preview window handle overflow");

        handle = handle * 10 + digit;
    }

    if (!handle)
        throw std::invalid_argument("Null preview window handle");

    return reinterpret_cast<HWND>(handle);
}

} // namespace monsterCatVisualizerOpenGL::screensaver

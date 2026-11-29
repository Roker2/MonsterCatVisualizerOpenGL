// SPDX-License-Identifier: MIT

#include "settingsStorage.h"

#include <Windows.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <system_error>

namespace
{

using VisualizerSettings = monsterCatVisualizerOpenGL::models::VisualizerSettings;
using ColorRGB = VisualizerSettings::ColorRGB;
using MinMaxU32 = VisualizerSettings::MinMaxU32;

constexpr auto registryPath = L"Software\\MonsterCatVisualizer\\Screensaver";

constexpr auto animationSpeedPercentKey = L"AnimationSpeedPercent";
constexpr auto cloudsEnabledKey = L"CloudsEnabled";
constexpr auto cloudsDensityPercentKey = L"CloudsDensityPercent";
constexpr auto cloudsThemeColorKey = L"CloudsThemeColor";
constexpr auto linesEnabledKey = L"LinesEnabled";
constexpr auto linesDensityPercentKey = L"LinesDensityPercent";
constexpr auto particlesEnabledKey = L"ParticlesEnabled";
constexpr auto particlesDensityPercentKey = L"ParticlesDensityPercent";
constexpr auto musicBarsEnabledKey = L"MusicBarsEnabled";
constexpr auto musicBarsCountKey = L"MusicBarsCount";
constexpr auto musicBarsColorKey = L"MusicBarsColor";
constexpr auto musicBarsPanelWidthPercentKey = L"MusicBarsPanelWidthPercent";
constexpr auto musicBarsPanelHeightPercentKey = L"MusicBarsPanelHeightPercent";
constexpr auto musicBarsElementWidthScalePercentKey = L"MusicBarsElementWidthScalePercent";

std::optional<std::uint32_t> readDword(const wchar_t* name)
{
    DWORD data{};
    DWORD size = sizeof(data);

    const auto result = RegGetValueW(
        HKEY_CURRENT_USER, registryPath, name,
        RRF_RT_REG_DWORD, nullptr, &data, &size);

    switch (result)
    {
        case ERROR_SUCCESS:
            if (size != sizeof(data))
                return std::nullopt;
            return static_cast<std::uint32_t>(data);

        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_UNSUPPORTED_TYPE:
        case ERROR_MORE_DATA:
        case ERROR_INVALID_DATA:
            return std::nullopt;

        default:
            throw std::system_error(static_cast<int>(result),
                std::system_category(), "RegGetValueW failed");
    }
}

void writeDword(const wchar_t* name, std::uint32_t value)
{
    const auto data = static_cast<DWORD>(value);
    const auto result = RegSetKeyValueW(
        HKEY_CURRENT_USER, registryPath, name,
        REG_DWORD, &data, sizeof(data));

    if (result != ERROR_SUCCESS)
        throw std::system_error(static_cast<int>(result),
            std::system_category(), "RegSetKeyValueW failed");
}

std::uint32_t readValue(const wchar_t* name,
    std::uint32_t fallback, MinMaxU32 range)
{
    const auto value = readDword(name);
    return value && range.contains(*value, true) ? *value : fallback;
}

bool readValue(const wchar_t* name, bool fallback)
{
    return readValue(name, static_cast<std::uint32_t>(fallback), {0u, 1u}) != 0u;
}

ColorRGB readValue(const wchar_t* name, ColorRGB fallback)
{
    using namespace monsterCatVisualizer::primitives;

    return unpackColor(readValue(name, packColor(fallback), {0u, 0xffffffu}));
}

} // namespace

namespace monsterCatVisualizerOpenGL::screensaver
{

SettingsStorage::VisualizerSettings SettingsStorage::load()
{
    using Settings = VisualizerSettings;
    auto settings = Settings::fromConfig(Settings::VisualizerConfig::getDefaults());

    settings.animationSpeedPercent = readValue(animationSpeedPercentKey,
        settings.animationSpeedPercent, Settings::animationSpeedPercentRange);

    settings.clouds.enabled = readValue(cloudsEnabledKey, settings.clouds.enabled);
    settings.clouds.densityPercent = readValue(cloudsDensityPercentKey,
        settings.clouds.densityPercent, Settings::densityPercentRange);
    settings.clouds.themeColor = readValue(cloudsThemeColorKey, settings.clouds.themeColor);

    settings.lines.enabled = readValue(linesEnabledKey, settings.lines.enabled);
    settings.lines.densityPercent = readValue(linesDensityPercentKey,
        settings.lines.densityPercent, Settings::densityPercentRange);

    settings.particles.enabled = readValue(particlesEnabledKey, settings.particles.enabled);
    settings.particles.densityPercent = readValue(particlesDensityPercentKey,
        settings.particles.densityPercent, Settings::densityPercentRange);

    settings.musicBars.enabled = readValue(musicBarsEnabledKey, settings.musicBars.enabled);
    settings.musicBars.count = readValue(musicBarsCountKey,
        settings.musicBars.count, Settings::musicBarsCountRange);
    settings.musicBars.color = readValue(musicBarsColorKey, settings.musicBars.color);
    settings.musicBars.panelWidthPercent = readValue(musicBarsPanelWidthPercentKey,
        settings.musicBars.panelWidthPercent, Settings::panelSizePercentRange);
    settings.musicBars.panelHeightPercent = readValue(musicBarsPanelHeightPercentKey,
        settings.musicBars.panelHeightPercent, Settings::panelSizePercentRange);
    settings.musicBars.elementWidthScalePercent = readValue(musicBarsElementWidthScalePercentKey,
        settings.musicBars.elementWidthScalePercent, Settings::elementWidthScalePercentRange);

    return settings;
}

void SettingsStorage::save(const VisualizerSettings& settings)
{
    using monsterCatVisualizer::primitives::packColor;

    if (!settings.isValid())
        throw std::invalid_argument("Invalid visualizer settings");

    writeDword(animationSpeedPercentKey, settings.animationSpeedPercent);

    writeDword(cloudsEnabledKey, settings.clouds.enabled);
    writeDword(cloudsDensityPercentKey, settings.clouds.densityPercent);
    writeDword(cloudsThemeColorKey, packColor(settings.clouds.themeColor));

    writeDword(linesEnabledKey, settings.lines.enabled);
    writeDword(linesDensityPercentKey, settings.lines.densityPercent);

    writeDword(particlesEnabledKey, settings.particles.enabled);
    writeDword(particlesDensityPercentKey, settings.particles.densityPercent);

    writeDword(musicBarsEnabledKey, settings.musicBars.enabled);
    writeDword(musicBarsCountKey, settings.musicBars.count);
    writeDword(musicBarsColorKey, packColor(settings.musicBars.color));
    writeDword(musicBarsPanelWidthPercentKey, settings.musicBars.panelWidthPercent);
    writeDword(musicBarsPanelHeightPercentKey, settings.musicBars.panelHeightPercent);
    writeDword(musicBarsElementWidthScalePercentKey, settings.musicBars.elementWidthScalePercent);
}

} // namespace monsterCatVisualizerOpenGL::screensaver

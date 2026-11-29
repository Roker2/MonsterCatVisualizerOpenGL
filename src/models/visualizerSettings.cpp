// SPDX-License-Identifier: MIT

#include "models/visualizerSettings.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{

template <typename T>
constexpr T fromPercent(std::uint32_t percent) noexcept
{
    return static_cast<T>(percent) / T{100};
}

template <typename T>
std::uint32_t toPercent(T multiplier,
    monsterCatVisualizerOpenGL::models::VisualizerSettings::MinMaxU32 range)
{
    if (!std::isfinite(multiplier))
        throw std::invalid_argument("Invalid configuration multiplier");

    const auto value = std::clamp(multiplier,
        fromPercent<T>(range.min), fromPercent<T>(range.max));

    return static_cast<std::uint32_t>(std::lround(value * 100.0));
}

} // namespace

namespace monsterCatVisualizerOpenGL::models
{

VisualizerSettings::VisualizerConfig VisualizerSettings::toConfig() const
{
    if (!isValid())
        throw std::invalid_argument("Invalid visualizer settings");

    auto config = VisualizerConfig::getDefaults();

    config.animationSpeedMultiplier = fromPercent<double>(animationSpeedPercent);

    config.clouds.enabled = clouds.enabled;
    config.clouds.generation.elementsDensity *= fromPercent<float>(clouds.densityPercent);
    config.clouds.themeColor = clouds.themeColor;

    config.lines.enabled = lines.enabled;
    config.lines.generation.elementsDensity *= fromPercent<float>(lines.densityPercent);

    config.particles.enabled = particles.enabled;
    config.particles.generation.elementsDensity *= fromPercent<float>(particles.densityPercent);

    config.musicBars.enabled = musicBars.enabled;
    config.musicBars.count = musicBars.count;
    config.musicBars.state.color.r = musicBars.color.r;
    config.musicBars.state.color.g = musicBars.color.g;
    config.musicBars.state.color.b = musicBars.color.b;
    config.musicBars.state.panelSize =
    {
        fromPercent<float>(musicBars.panelWidthPercent),
        fromPercent<float>(musicBars.panelHeightPercent)
    };
    config.musicBars.state.elementWidthScale =
        fromPercent<float>(musicBars.elementWidthScalePercent);

    return config;
}

VisualizerSettings VisualizerSettings::fromConfig(const VisualizerConfig& config)
{
    const auto defaults = VisualizerConfig::getDefaults();
    VisualizerSettings settings{};

    settings.animationSpeedPercent = toPercent(config.animationSpeedMultiplier,
        VisualizerSettings::animationSpeedPercentRange);

    settings.clouds =
    {
        config.clouds.enabled,
        toPercent(config.clouds.generation.elementsDensity /
            defaults.clouds.generation.elementsDensity,
            VisualizerSettings::densityPercentRange),
        config.clouds.themeColor
    };

    settings.lines =
    {
        config.lines.enabled,
        toPercent(config.lines.generation.elementsDensity /
            defaults.lines.generation.elementsDensity,
            VisualizerSettings::densityPercentRange)
    };

    settings.particles =
    {
        config.particles.enabled,
        toPercent(config.particles.generation.elementsDensity /
            defaults.particles.generation.elementsDensity,
            VisualizerSettings::densityPercentRange)
    };

    const auto& state = config.musicBars.state;
    constexpr auto countRange = VisualizerSettings::musicBarsCountRange;
    settings.musicBars =
    {
        config.musicBars.enabled,
        std::clamp(config.musicBars.count, countRange.min, countRange.max),
        {state.color.r, state.color.g, state.color.b},
        toPercent(state.panelSize.x, VisualizerSettings::panelSizePercentRange),
        toPercent(state.panelSize.y, VisualizerSettings::panelSizePercentRange),
        toPercent(state.elementWidthScale, VisualizerSettings::elementWidthScalePercentRange)
    };

    return settings;
}

} // namespace monsterCatVisualizerOpenGL::models

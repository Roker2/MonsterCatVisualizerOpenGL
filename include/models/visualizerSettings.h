// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <cstdint>

#include "primitives/color.h"
#include "primitives/minMax.h"
#include "models/visualizerConfig.h"

namespace monsterCatVisualizerOpenGL::models
{

struct VisualizerSettings
{
    using VisualizerConfig = monsterCatVisualizer::models::VisualizerConfig;
    using ColorRGB = monsterCatVisualizer::primitives::ColorRGB<>;
    using MinMaxU32 = monsterCatVisualizer::primitives::MinMax<std::uint32_t>;

    static constexpr MinMaxU32 animationSpeedPercentRange{25u, 200u};
    static constexpr MinMaxU32 densityPercentRange{10u, 200u};
    static constexpr MinMaxU32 musicBarsCountRange{16u, 128u};
    static constexpr MinMaxU32 panelSizePercentRange{10u, 100u};
    static constexpr MinMaxU32 elementWidthScalePercentRange{10u, 100u};

    static constexpr std::array<ColorRGB, 6> cloudsThemeColorPalette
    {{
        {180u, 180u, 180u},
        {180u, 160u, 200u},
        {140u, 170u, 200u},
        {140u, 180u, 170u},
        {200u, 180u, 150u},
        {200u, 150u, 160u}
    }};

    static constexpr std::array<ColorRGB, 6> musicBarsColorPalette
    {{
        {190u, 50u, 80u},
        {136u, 96u, 174u},
        {80u, 126u, 190u},
        {68u, 158u, 146u},
        {190u, 144u, 72u},
        {180u, 180u, 180u}
    }};

    struct DensitySettings
    {
        bool enabled{};
        std::uint32_t densityPercent{};
    };

    struct CloudsSettings
    {
        bool enabled{};
        std::uint32_t densityPercent{};
        ColorRGB themeColor{};
    };

    using LinesSettings = DensitySettings;
    using ParticlesSettings = DensitySettings;

    struct MusicBarsSettings
    {
        bool enabled{};
        std::uint32_t count{};
        ColorRGB color{};
        std::uint32_t panelWidthPercent{};
        std::uint32_t panelHeightPercent{};
        std::uint32_t elementWidthScalePercent{};
    };

    static VisualizerSettings fromConfig(const VisualizerConfig& config);
    VisualizerConfig toConfig() const;

    bool isValid() const noexcept
    {
        return animationSpeedPercentRange.contains(animationSpeedPercent, true) &&
            densityPercentRange.contains(clouds.densityPercent, true) &&
            densityPercentRange.contains(lines.densityPercent, true) &&
            densityPercentRange.contains(particles.densityPercent, true) &&
            musicBarsCountRange.contains(musicBars.count, true) &&
            panelSizePercentRange.contains(musicBars.panelWidthPercent, true) &&
            panelSizePercentRange.contains(musicBars.panelHeightPercent, true) &&
            elementWidthScalePercentRange.contains(musicBars.elementWidthScalePercent, true);
    }

    std::uint32_t animationSpeedPercent{};
    CloudsSettings clouds{};
    LinesSettings lines{};
    ParticlesSettings particles{};
    MusicBarsSettings musicBars{};
};

} // namespace monsterCatVisualizerOpenGL::models

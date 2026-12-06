// SPDX-License-Identifier: MIT

#pragma once

#include <vector>

#include "utils/viewportState.h"
#include "models/visualizerConfig.h"

namespace monsterCatVisualizerOpenGL::utils
{

struct SceneLayout
{
    using ViewportSize = monsterCatVisualizer::utils::ViewportSize;
    using ViewportRect = monsterCatVisualizer::utils::ViewportRect;
    using VisualizerMode = monsterCatVisualizer::models::VisualizerMode;

    static SceneLayout calculateSceneLayout(
        VisualizerMode mode,
        const std::vector<ViewportRect>& viewports);

    ViewportSize size;
    std::vector<ViewportRect> crops;
};

} // namespace monsterCatVisualizerOpenGL::utils

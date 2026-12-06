// SPDX-License-Identifier: MIT

#include "utils/sceneLayout.h"

#include <algorithm>
#include <stdexcept>

namespace
{

using namespace monsterCatVisualizerOpenGL::utils;
using ViewportRect = SceneLayout::ViewportRect;

SceneLayout calculateDuplicateSceneLayout(
    const std::vector<ViewportRect>& viewports)
{
    if (viewports.empty())
        throw std::invalid_argument("calculateDuplicateSceneLayout: empty viewports");

    SceneLayout sceneLayout{};
    sceneLayout.crops.reserve(viewports.size());

    for (const auto& viewport : viewports)
    {
        sceneLayout.size.width = std::max(
            viewport.width,
            sceneLayout.size.width);
        sceneLayout.size.height = std::max(
            viewport.height,
            sceneLayout.size.height);
    }

    for (const auto& viewport : viewports)
    {
        sceneLayout.crops.emplace_back(
            ViewportRect
            {
                (sceneLayout.size.width - viewport.width) / 2,
                (sceneLayout.size.height - viewport.height) / 2,
                viewport.width,
                viewport.height
            });
    }

    return sceneLayout;
}

SceneLayout calculateSpanSceneLayout(
    const std::vector<ViewportRect>& viewports)
{
    if (viewports.empty())
        throw std::invalid_argument("calculateSpanSceneLayout: empty viewports");

    SceneLayout sceneLayout{};
    sceneLayout.crops.reserve(viewports.size());

    auto it = viewports.begin();
    const auto& first = *it;
    auto minX = first.x;
    auto minY = first.y;
    auto maxX = first.x + first.width;
    auto maxY = first.y + first.height;

    for (++it; it != viewports.end(); ++it)
    {
        const auto& viewport = *it;
        minX = std::min(viewport.x, minX);
        minY = std::min(viewport.y, minY);
        maxX = std::max(viewport.x + viewport.width, maxX);
        maxY = std::max(viewport.y + viewport.height, maxY);
    }

    sceneLayout.size.width = maxX - minX;
    sceneLayout.size.height = maxY - minY;

    for (const auto& viewport : viewports)
    {
        sceneLayout.crops.emplace_back(
            ViewportRect
            {
                viewport.x - minX,
                viewport.y - minY,
                viewport.width,
                viewport.height
            });
    }

    return sceneLayout;
}

} // namespace

namespace monsterCatVisualizerOpenGL::utils
{

SceneLayout SceneLayout::calculateSceneLayout(
    VisualizerMode mode,
    const std::vector<ViewportRect>& viewports)
{
    switch (mode)
    {
        case VisualizerMode::Duplicate:
            return calculateDuplicateSceneLayout(viewports);
        case VisualizerMode::Span:
            return calculateSpanSceneLayout(viewports);
        default:
            throw std::runtime_error(
                "SceneLayout: calculateSceneLayout with wrong mode");
    }
}

} // namespace monsterCatVisualizerOpenGL::utils

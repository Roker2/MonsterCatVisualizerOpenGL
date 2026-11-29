// SPDX-License-Identifier: MIT

#pragma once

#include "models/visualizerSettings.h"

namespace monsterCatVisualizerOpenGL::screensaver
{

class SettingsStorage
{
public:
    using VisualizerSettings = models::VisualizerSettings;

    static VisualizerSettings load();
    static void save(const VisualizerSettings& settings);
};

} // namespace monsterCatVisualizerOpenGL::screensaver

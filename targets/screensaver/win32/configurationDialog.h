// SPDX-License-Identifier: MIT

#pragma once

#include <Windows.h>

#include <exception>

#include "configurationControls.h"
#include "models/visualizerSettings.h"

namespace monsterCatVisualizerOpenGL::screensaver
{

class ConfigurationDialog
{
public:
    int run(HWND owner);

private:
    using Settings = models::VisualizerSettings;

    static INT_PTR CALLBACK dialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) noexcept;
    INT_PTR handleMessage(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
    void createControls(HWND dialog);
    void setSettings(const Settings& settings);
    Settings getSettings() const;
    void save(HWND dialog);

    Settings m_initialSettings{};
    std::exception_ptr m_error;
    ui::LabeledSlider m_animationSpeed;
    ui::CheckBox m_cloudsEnabled;
    ui::LabeledSlider m_cloudsDensity;
    ui::ColorSelector m_cloudsColor;
    ui::CheckBox m_linesEnabled;
    ui::LabeledSlider m_linesDensity;
    ui::CheckBox m_particlesEnabled;
    ui::LabeledSlider m_particlesDensity;
    ui::CheckBox m_musicBarsEnabled;
    ui::LabeledSlider m_musicBarsCount;
    ui::ColorSelector m_musicBarsColor;
    ui::LabeledSlider m_panelWidth;
    ui::LabeledSlider m_panelHeight;
    ui::LabeledSlider m_barWidth;
};

int runConfiguration(HWND owner);

} // namespace monsterCatVisualizerOpenGL::screensaver

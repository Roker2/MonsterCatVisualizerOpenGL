// SPDX-License-Identifier: MIT

#include "configurationDialog.h"
#include "settingsStorage.h"

#include <CommCtrl.h>

#include <array>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <system_error>

namespace
{

constexpr int dialogWidth = 337;
constexpr int dialogHeight = 304;
constexpr int resetDefaultsId = 10;

template <std::size_t N>
constexpr auto toArray(const wchar_t (&source)[N]) noexcept
{
    std::array<wchar_t, N> result{};
    for (std::size_t index = 0; index < N; ++index)
        result[index] = source[index];
    return result;
}

constexpr auto dialogTitle = toArray(L"MonsterCatVisualizer settings");
constexpr auto dialogTypeface = toArray(L"Segoe UI");

// Standard dialog template with no predefined controls. The trailing fields
// follow the Win32 template format (menu, class, title, point size, typeface).
struct alignas(DWORD) DialogTemplate
{
    DLGTEMPLATE header{
        WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_SETFONT | DS_CENTER,
        0, 0, 0, 0, dialogWidth, dialogHeight};
    WORD menu{};
    WORD windowClass{};
    std::array<wchar_t, dialogTitle.size()> title = dialogTitle;
    WORD pointSize{9};
    std::array<wchar_t, dialogTypeface.size()> typeface = dialogTypeface;
};

static_assert(sizeof(wchar_t) == sizeof(WORD));
static_assert(sizeof(DLGTEMPLATE) == 18);
static_assert(alignof(DialogTemplate) >= alignof(DWORD));
static_assert(offsetof(DialogTemplate, header) == 0);
static_assert(offsetof(DialogTemplate, menu) == 18);
static_assert(offsetof(DialogTemplate, windowClass) == 20);
static_assert(offsetof(DialogTemplate, title) == 22);
static_assert(sizeof(DialogTemplate::title) == dialogTitle.size() * sizeof(wchar_t));
static_assert(offsetof(DialogTemplate, pointSize) ==
    offsetof(DialogTemplate, title) + sizeof(DialogTemplate::title));
static_assert(offsetof(DialogTemplate, typeface) ==
    offsetof(DialogTemplate, pointSize) + sizeof(WORD));
static_assert(sizeof(DialogTemplate::typeface) == dialogTypeface.size() * sizeof(wchar_t));

} // namespace

namespace monsterCatVisualizerOpenGL::screensaver
{

using namespace ui;

int ConfigurationDialog::run(HWND owner)
{
    const INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX), ICC_BAR_CLASSES};
    if (!InitCommonControlsEx(&controls))
        throw std::runtime_error("InitCommonControlsEx failed");

    m_initialSettings = SettingsStorage::load();
    const DialogTemplate dialogTemplate{};
    const auto result = DialogBoxIndirectParamW(GetModuleHandleW(nullptr),
        &dialogTemplate.header, owner, dialogProc, reinterpret_cast<LPARAM>(this));

    if (m_error)
        std::rethrow_exception(m_error);
    if (result == -1)
        throw std::system_error(static_cast<int>(GetLastError()),
            std::system_category(), "DialogBoxIndirectParamW failed");
    if (result != IDOK && result != IDCANCEL)
        throw std::runtime_error("Unexpected configuration dialog result");

    return 0;
}

INT_PTR CALLBACK ConfigurationDialog::dialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) noexcept
{
    auto* self = reinterpret_cast<ConfigurationDialog*>(GetWindowLongPtrW(dialog, DWLP_USER));
    if (message == WM_INITDIALOG)
    {
        self = reinterpret_cast<ConfigurationDialog*>(lParam);
        SetWindowLongPtrW(dialog, DWLP_USER, reinterpret_cast<LONG_PTR>(self));
    }

    if (!self)
        return FALSE;

    try
    {
        return self->handleMessage(dialog, message, wParam, lParam);
    }
    catch (...)
    {
        self->m_error = std::current_exception();
        EndDialog(dialog, -2);
        return TRUE;
    }
}

INT_PTR ConfigurationDialog::handleMessage(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_INITDIALOG:
            createControls(dialog);
            setSettings(m_initialSettings);
            SetFocus(m_animationSpeed.getHandle());
            return FALSE; // Focus was set explicitly.

        case WM_HSCROLL:
            for (auto* slider : {&m_animationSpeed, &m_cloudsDensity, &m_linesDensity,
                &m_particlesDensity, &m_musicBarsCount, &m_panelWidth,
                &m_panelHeight, &m_barWidth})
            {
                if (slider->handleScroll(reinterpret_cast<HWND>(lParam)))
                    return TRUE;
            }
            break;

        case WM_DRAWITEM:
        {
            const auto& item = *reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            if (item.CtlType == ODT_BUTTON &&
                (m_cloudsColor.handleDraw(item) || m_musicBarsColor.handleDraw(item)))
                return TRUE;
            break;
        }

        case WM_COMMAND:
            if (HIWORD(wParam) != BN_CLICKED)
                break;

            if (m_cloudsColor.handleClick(reinterpret_cast<HWND>(lParam)) ||
                m_musicBarsColor.handleClick(reinterpret_cast<HWND>(lParam)))
                return TRUE;

            switch (LOWORD(wParam))
            {
                case IDOK:
                    save(dialog);
                    return TRUE;
                case IDCANCEL:
                    EndDialog(dialog, IDCANCEL);
                    return TRUE;
                case resetDefaultsId:
                    setSettings(Settings::fromConfig(Settings::VisualizerConfig::getDefaults()));
                    return TRUE;
            }
            break;

        case WM_CLOSE:
            EndDialog(dialog, IDCANCEL);
            return TRUE;
    }

    return FALSE;
}

void ConfigurationDialog::createControls(HWND dialog)
{
    ControlFactory factory{dialog};
    auto general = factory.createGroup(L"General", {7, 7, 330, 51});
    m_animationSpeed.create(factory, general.take(LabeledSlider::height),
        L"Animation speed", Settings::animationSpeedPercentRange);

    VerticalLayout left{{7, 57, 165, 273}, 6};
    auto clouds = factory.createGroup(L"Clouds", left.take(88));
    m_cloudsEnabled.create(factory, clouds.take(12), L"Enabled");
    m_cloudsDensity.create(factory, clouds.take(LabeledSlider::height),
        L"Density", Settings::densityPercentRange);
    m_cloudsColor.create(factory, clouds.take(ColorSelector::height), L"Theme color",
        Settings::cloudsThemeColorPalette.data(), Settings::cloudsThemeColorPalette.size());

    auto lines = factory.createGroup(L"Lines", left.take(58));
    m_linesEnabled.create(factory, lines.take(12), L"Enabled");
    m_linesDensity.create(factory, lines.take(LabeledSlider::height),
        L"Density", Settings::densityPercentRange);

    auto particles = factory.createGroup(L"Particles", left.take(58));
    m_particlesEnabled.create(factory, particles.take(12), L"Enabled");
    m_particlesDensity.create(factory, particles.take(LabeledSlider::height),
        L"Density", Settings::densityPercentRange);

    auto bars = factory.createGroup(L"Music bars", {172, 57, 330, 273});
    m_musicBarsEnabled.create(factory, bars.take(12), L"Enabled");
    m_musicBarsCount.create(factory, bars.take(LabeledSlider::height),
        L"Count", Settings::musicBarsCountRange, false);
    m_musicBarsColor.create(factory, bars.take(ColorSelector::height), L"Color",
        Settings::musicBarsColorPalette.data(), Settings::musicBarsColorPalette.size());
    m_panelWidth.create(factory, bars.take(LabeledSlider::height),
        L"Panel width", Settings::panelSizePercentRange);
    m_panelHeight.create(factory, bars.take(LabeledSlider::height),
        L"Panel height", Settings::panelSizePercentRange);
    m_barWidth.create(factory, bars.take(LabeledSlider::height),
        L"Bar width scale", Settings::elementWidthScalePercentRange);

    factory.create(L"BUTTON", L"Reset defaults", BS_PUSHBUTTON | WS_TABSTOP,
        {7, 280, 87, 296}, resetDefaultsId);
    factory.create(L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP,
        {218, 280, 272, 296}, IDOK);
    factory.create(L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP,
        {276, 280, 330, 296}, IDCANCEL);
    SendMessageW(dialog, DM_SETDEFID, IDOK, 0);
}

void ConfigurationDialog::setSettings(const Settings& settings)
{
    m_animationSpeed.setValue(settings.animationSpeedPercent);
    m_cloudsEnabled.setValue(settings.clouds.enabled);
    m_cloudsDensity.setValue(settings.clouds.densityPercent);
    m_cloudsColor.setValue(settings.clouds.themeColor);
    m_linesEnabled.setValue(settings.lines.enabled);
    m_linesDensity.setValue(settings.lines.densityPercent);
    m_particlesEnabled.setValue(settings.particles.enabled);
    m_particlesDensity.setValue(settings.particles.densityPercent);
    m_musicBarsEnabled.setValue(settings.musicBars.enabled);
    m_musicBarsCount.setValue(settings.musicBars.count);
    m_musicBarsColor.setValue(settings.musicBars.color);
    m_panelWidth.setValue(settings.musicBars.panelWidthPercent);
    m_panelHeight.setValue(settings.musicBars.panelHeightPercent);
    m_barWidth.setValue(settings.musicBars.elementWidthScalePercent);
}

ConfigurationDialog::Settings ConfigurationDialog::getSettings() const
{
    Settings settings{};
    settings.animationSpeedPercent = m_animationSpeed.getValue();
    settings.clouds = {m_cloudsEnabled.getValue(), m_cloudsDensity.getValue(), m_cloudsColor.getValue()};
    settings.lines = {m_linesEnabled.getValue(), m_linesDensity.getValue()};
    settings.particles = {m_particlesEnabled.getValue(), m_particlesDensity.getValue()};
    settings.musicBars = {m_musicBarsEnabled.getValue(), m_musicBarsCount.getValue(),
        m_musicBarsColor.getValue(), m_panelWidth.getValue(), m_panelHeight.getValue(), m_barWidth.getValue()};
    return settings;
}

void ConfigurationDialog::save(HWND dialog)
{
    try
    {
        SettingsStorage::save(getSettings());
    }
    catch (const std::exception& error)
    {
        MessageBoxA(dialog, error.what(), "Failed to save settings", MB_OK | MB_ICONERROR);
        return;
    }

    EndDialog(dialog, IDOK);
}

int runConfiguration(HWND owner)
{
    if (owner && !IsWindow(owner))
        owner = nullptr;

    try
    {
        ConfigurationDialog dialog;
        return dialog.run(owner);
    }
    catch (const std::exception& error)
    {
        OutputDebugStringA(error.what());
        MessageBoxA(owner, error.what(), "MonsterCatVisualizer settings", MB_OK | MB_ICONERROR);
        return 1;
    }
}

} // namespace monsterCatVisualizerOpenGL::screensaver

// SPDX-License-Identifier: MIT

#pragma once

#include <Windows.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "primitives/color.h"
#include "primitives/minMax.h"

namespace monsterCatVisualizerOpenGL::screensaver::ui
{

class VerticalLayout;

/**
 * All layout coordinates are in dialog units.
 * Child controls are destroyed automatically with the dialog.
 */
class ControlFactory
{
public:
    explicit ControlFactory(HWND dialog) : m_dialog(dialog) {}

    HWND create(const wchar_t* className, const wchar_t* text,
        DWORD style, RECT rect, int id = 0);

    VerticalLayout createGroup(const wchar_t* title, RECT rect);

private:
    HWND m_dialog;
    int m_nextId{100};
};

class VerticalLayout
{
public:
    explicit VerticalLayout(RECT rect, int spacing = 2)
        : m_rect(rect), m_spacing(spacing) {}

    RECT take(int height);

private:
    RECT m_rect;
    int m_spacing;
};

class CheckBox
{
public:
    void create(ControlFactory& factory, RECT rect, const wchar_t* label);
    void setValue(bool value);
    bool getValue() const;

private:
    HWND m_handle{};
};

class LabeledSlider
{
public:
    using Range = monsterCatVisualizer::primitives::MinMax<std::uint32_t>;
    static constexpr int height = 28;

    void create(ControlFactory& factory, RECT rect, const wchar_t* label,
        Range range, bool percent = true);
    void setValue(std::uint32_t value);
    std::uint32_t getValue() const;
    bool handleScroll(HWND source);
    HWND getHandle() const noexcept { return m_slider; }

private:
    void updateLabel();

    HWND m_slider{};
    HWND m_valueLabel{};
    bool m_percent{};
};

class ColorSelector
{
public:
    using ColorRGB = monsterCatVisualizer::primitives::ColorRGB<>;
    static constexpr int height = 28;

    void create(ControlFactory& factory, RECT rect, const wchar_t* label,
        const ColorRGB* palette, std::size_t paletteSize);
    void setValue(ColorRGB color);
    ColorRGB getValue() const noexcept { return m_value; }

    bool handleClick(HWND source);
    bool handleDraw(const DRAWITEMSTRUCT& item) const noexcept;

private:
    struct Swatch
    {
        HWND handle{};
        ColorRGB color{};
    };

    const Swatch* findSwatch(HWND handle) const noexcept;
    void invalidateSwatches() const noexcept;

    std::vector<Swatch> m_swatches;
    Swatch m_customSwatch{};
    bool m_hasCustomColor{};
    ColorRGB m_value{};
};

} // namespace monsterCatVisualizerOpenGL::screensaver::ui

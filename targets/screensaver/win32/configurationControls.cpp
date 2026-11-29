// SPDX-License-Identifier: MIT

#include "configurationControls.h"

#include <CommCtrl.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <system_error>

namespace
{

using monsterCatVisualizer::primitives::packColor;

void throwSystemError(const char* message)
{
    throw std::system_error(static_cast<int>(GetLastError()),
        std::system_category(), message);
}

void formatColor(std::uint32_t color, wchar_t (&text)[8]) noexcept
{
    constexpr auto digits = L"0123456789ABCDEF";
    text[0] = L'#';
    for (int index = 6; index > 0; --index)
    {
        text[index] = digits[color & 0xfu];
        color >>= 4u;
    }
    text[7] = L'\0';
}

} // namespace

namespace monsterCatVisualizerOpenGL::screensaver::ui
{

HWND ControlFactory::create(const wchar_t* className, const wchar_t* text,
    DWORD style, RECT rect, int id)
{
    if (!MapDialogRect(m_dialog, &rect))
        throwSystemError("MapDialogRect failed");

    if (!id)
        id = m_nextId++;

    const auto handle = CreateWindowExW(0, className, text,
        WS_CHILD | WS_VISIBLE | style,
        rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
        m_dialog, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);

    if (!handle)
        throwSystemError("CreateWindowExW failed");

    SendMessageW(handle, WM_SETFONT, SendMessageW(m_dialog, WM_GETFONT, 0, 0), TRUE);
    return handle;
}

VerticalLayout ControlFactory::createGroup(const wchar_t* title, RECT rect)
{
    create(L"BUTTON", title, BS_GROUPBOX, rect);
    rect.left += 7;
    rect.right -= 7;
    rect.top += 12;
    rect.bottom -= 4;
    return VerticalLayout{rect};
}

RECT VerticalLayout::take(int height)
{
    if (height <= 0 || m_rect.top + height > m_rect.bottom)
        throw std::logic_error("Configuration layout overflow");

    const RECT result{m_rect.left, m_rect.top, m_rect.right, m_rect.top + height};
    m_rect.top += height + m_spacing;
    return result;
}

void CheckBox::create(ControlFactory& factory, RECT rect, const wchar_t* label)
{
    m_handle = factory.create(L"BUTTON", label, BS_AUTOCHECKBOX | WS_TABSTOP, rect);
}

void CheckBox::setValue(bool value)
{
    SendMessageW(m_handle, BM_SETCHECK, value ? BST_CHECKED : BST_UNCHECKED, 0);
}

bool CheckBox::getValue() const
{
    return SendMessageW(m_handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void LabeledSlider::create(ControlFactory& factory, RECT rect, const wchar_t* label,
    Range range, bool percent)
{
    m_percent = percent;
    factory.create(L"STATIC", label, SS_LEFT,
        {rect.left, rect.top, rect.right - 32, rect.top + 10}, -1);
    m_valueLabel = factory.create(L"STATIC", L"", SS_RIGHT,
        {rect.right - 30, rect.top, rect.right, rect.top + 10}, -1);
    m_slider = factory.create(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
        {rect.left, rect.top + 10, rect.right, rect.bottom});

    SendMessageW(m_slider, TBM_SETRANGEMIN, FALSE, range.min);
    SendMessageW(m_slider, TBM_SETRANGEMAX, TRUE, range.max);
    SendMessageW(m_slider, TBM_SETLINESIZE, 0, 1);
    SendMessageW(m_slider, TBM_SETPAGESIZE, 0, 5);
}

void LabeledSlider::setValue(std::uint32_t value)
{
    SendMessageW(m_slider, TBM_SETPOS, TRUE, value);
    updateLabel();
}

std::uint32_t LabeledSlider::getValue() const
{
    return static_cast<std::uint32_t>(SendMessageW(m_slider, TBM_GETPOS, 0, 0));
}

bool LabeledSlider::handleScroll(HWND source)
{
    if (!m_slider || source != m_slider)
        return false;

    updateLabel();
    return true;
}

void LabeledSlider::updateLabel()
{
    auto text = std::to_wstring(getValue());
    if (m_percent)
        text += L'%';
    SetWindowTextW(m_valueLabel, text.c_str());
}

void ColorSelector::create(ControlFactory& factory, RECT rect, const wchar_t* label,
    const ColorRGB* palette, std::size_t paletteSize)
{
    constexpr LONG gap = 2;
    constexpr LONG minButtonWidth = 12;
    const LONG width = rect.right - rect.left;
    if (!palette || !paletteSize || width < minButtonWidth + gap ||
        paletteSize >= static_cast<std::size_t>((width + gap) / (minButtonWidth + gap)))
        throw std::invalid_argument("Invalid color palette layout");

    factory.create(L"STATIC", label, SS_LEFT,
        {rect.left, rect.top, rect.right, rect.top + 10}, -1);

    // Reserve one additional slot for an arbitrary color loaded from the registry.
    const auto slotCount = static_cast<LONG>(paletteSize + 1);
    const LONG buttonWidth = (width - gap * (slotCount - 1)) / slotCount;
    LONG left = rect.left;
    m_swatches.reserve(paletteSize);

    for (std::size_t index = 0; index < paletteSize; ++index)
    {
        wchar_t text[8]{};
        formatColor(packColor(palette[index]), text);
        const auto handle = factory.create(L"BUTTON", text, BS_OWNERDRAW | WS_TABSTOP,
            {left, rect.top + 12, left + buttonWidth, rect.bottom});
        m_swatches.push_back({handle, palette[index]});
        left += buttonWidth + gap;
    }

    m_customSwatch.handle = factory.create(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP,
        {left, rect.top + 12, left + buttonWidth, rect.bottom});
    ShowWindow(m_customSwatch.handle, SW_HIDE);
}

void ColorSelector::setValue(ColorRGB color)
{
    m_value = color;
    const auto packed = packColor(color);
    m_hasCustomColor = std::none_of(m_swatches.begin(), m_swatches.end(),
        [packed](const Swatch& swatch) { return packColor(swatch.color) == packed; });

    if (m_hasCustomColor)
    {
        m_customSwatch.color = color;
        wchar_t text[8]{};
        formatColor(packed, text);
        SetWindowTextW(m_customSwatch.handle, text);
    }

    ShowWindow(m_customSwatch.handle, m_hasCustomColor ? SW_SHOWNA : SW_HIDE);
    invalidateSwatches();
}

const ColorSelector::Swatch* ColorSelector::findSwatch(HWND handle) const noexcept
{
    if (!handle)
        return nullptr;

    for (const auto& swatch : m_swatches)
    {
        if (swatch.handle == handle)
            return &swatch;
    }

    return m_hasCustomColor && m_customSwatch.handle == handle ? &m_customSwatch : nullptr;
}

void ColorSelector::invalidateSwatches() const noexcept
{
    for (const auto& swatch : m_swatches)
        InvalidateRect(swatch.handle, nullptr, FALSE);
    if (m_hasCustomColor)
        InvalidateRect(m_customSwatch.handle, nullptr, FALSE);
}

bool ColorSelector::handleClick(HWND source)
{
    const auto* swatch = findSwatch(source);
    if (!swatch)
        return false;

    m_value = swatch->color;
    invalidateSwatches();
    return true;
}

bool ColorSelector::handleDraw(const DRAWITEMSTRUCT& item) const noexcept
{
    const auto* swatch = findSwatch(item.hwndItem);
    if (!swatch)
        return false;

    const bool selected = packColor(swatch->color) == packColor(m_value);
    const auto color = swatch->color;
    const auto background = selected ? COLOR_HIGHLIGHT : COLOR_BTNFACE;
    FillRect(item.hDC, &item.rcItem, GetSysColorBrush(background));
    FrameRect(item.hDC, &item.rcItem, GetSysColorBrush(COLOR_BTNSHADOW));

    RECT colorRect = item.rcItem;
    InflateRect(&colorRect, -3, -3);
    if (item.itemState & ODS_SELECTED)
        OffsetRect(&colorRect, 1, 1);

    const auto brush = CreateSolidBrush(RGB(color.r, color.g, color.b));
    if (brush)
    {
        FillRect(item.hDC, &colorRect, brush);
        DeleteObject(brush);
    }
    FrameRect(item.hDC, &colorRect, GetSysColorBrush(COLOR_WINDOWTEXT));

    if (selected)
    {
        RECT selectionRect = colorRect;
        InflateRect(&selectionRect, -1, -1);
        FrameRect(item.hDC, &selectionRect, GetSysColorBrush(COLOR_HIGHLIGHTTEXT));
    }

    if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT))
    {
        RECT focusRect = item.rcItem;
        InflateRect(&focusRect, -1, -1);
        DrawFocusRect(item.hDC, &focusRect);
    }

    return true;
}

} // namespace monsterCatVisualizerOpenGL::screensaver::ui

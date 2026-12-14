#pragma once

#include <d2d1.h>

namespace bv::theme {

    inline constexpr D2D1_COLOR_F rgba(unsigned int hex, float alpha = 1.0f) {
        return D2D1_COLOR_F{
            static_cast<float>((hex >> 16) & 0xFF) / 255.0f,
            static_cast<float>((hex >> 8) & 0xFF) / 255.0f,
            static_cast<float>(hex & 0xFF) / 255.0f,
            alpha
        };
    }

    // Approved BoardVerse Color Palette
    inline constexpr D2D1_COLOR_F MainBg       = rgba(0x101827);
    inline constexpr D2D1_COLOR_F SecondaryBg  = rgba(0x142238);
    inline constexpr D2D1_COLOR_F CardBg       = rgba(0x1B2940);
    inline constexpr D2D1_COLOR_F CardHoverBg  = rgba(0x21324E);
    inline constexpr D2D1_COLOR_F PrimaryTeal  = rgba(0x20C9A6);
    inline constexpr D2D1_COLOR_F BrightTeal   = rgba(0x25E0C0);
    inline constexpr D2D1_COLOR_F AccentOrange = rgba(0xFFB454);
    inline constexpr D2D1_COLOR_F MainText     = rgba(0xF4F7FB);
    inline constexpr D2D1_COLOR_F SecondaryText= rgba(0xA8B4C8);
    inline constexpr D2D1_COLOR_F Border       = rgba(0x2B405C);
    inline constexpr D2D1_COLOR_F DangerRed    = rgba(0xFF5E7A);
    inline constexpr D2D1_COLOR_F TitleBarBg   = rgba(0x0C1320);
    inline constexpr D2D1_COLOR_F SidebarBg    = rgba(0x0E1727);
    inline constexpr D2D1_COLOR_F OverlayDim   = rgba(0x090E18, 0.78f);

    // Layout dimensions
    inline constexpr float TitleBarHeight = 44.0f;
    inline constexpr float SidebarWidth   = 236.0f;
    inline constexpr float PagePadding    = 28.0f;
    inline constexpr float CardRadius     = 14.0f;

} // namespace bv::theme

#pragma once

#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"

namespace theme {
    // High-Contrast, High-Readability Palette
    // Background: Deep dark navy/charcoal (#100E17)
    // Secondary background: #1A162B
    // Card background: #221D38
    // Elevated highlight: #3B2D62
    
    // Crisp, bright readable text:
    // Primary: Pure bright white (#FFFFFF)
    // Secondary: Crisp light lavender (#E2DCF8)
    // Accent: Electric violet / bright purple (#C084FC)
    // Warning: Bright amber gold (#FDE047)
    // Success: Bright vibrant green (#4ADE80)
    // Error/Swap: Bright coral pink (#F87171)
    // Muted: Clear readable slate (#9CA3AF)

    inline const auto c_bg_base        = ftxui::Color::RGB(16, 14, 23);    // #100E17
    inline const auto c_bg_secondary   = ftxui::Color::RGB(26, 22, 43);    // #1A162B
    inline const auto c_bg_elevated    = ftxui::Color::RGB(34, 29, 56);    // #221D38
    inline const auto c_bg_hover       = ftxui::Color::RGB(76, 49, 128);   // Clear active highlight

    inline const auto c_accent         = ftxui::Color::RGB(192, 132, 252); // #C084FC (Bright vibrant purple)
    inline const auto c_accent_sec     = ftxui::Color::RGB(168, 85, 247);  // #A855F7
    inline const auto c_success        = ftxui::Color::RGB(74, 222, 128);  // #4ADE80 (Bright green)
    inline const auto c_warning        = ftxui::Color::RGB(253, 224, 71);  // #FDE047 (Bright amber/yellow)
    inline const auto c_swap           = ftxui::Color::RGB(248, 113, 113); // #F87171 (Bright coral)

    inline const auto c_text_primary   = ftxui::Color::RGB(255, 255, 255); // Crisp pure white
    inline const auto c_text_secondary = ftxui::Color::RGB(226, 220, 248); // Very light lavender
    inline const auto c_text_muted     = ftxui::Color::RGB(156, 163, 175); // Clear light slate (fully visible)
    inline const auto c_border         = ftxui::Color::RGB(88, 72, 128);   // Clearly defined border

    // Style helpers
    inline const auto bg_base       = ftxui::bgcolor(c_bg_base);
    inline const auto bg_secondary  = ftxui::bgcolor(c_bg_secondary);
    inline const auto bg_elevated   = ftxui::bgcolor(c_bg_elevated);

    inline const auto txt_primary   = ftxui::color(c_text_primary);
    inline const auto txt_secondary = ftxui::color(c_text_secondary);
    inline const auto txt_muted     = ftxui::color(c_text_muted);
    inline const auto txt_accent    = ftxui::color(c_accent);
    inline const auto txt_success   = ftxui::color(c_success);
    inline const auto txt_warning   = ftxui::color(c_warning);
    inline const auto txt_swap      = ftxui::color(c_swap);

    inline ftxui::Element card(ftxui::Element content) {
        return content | ftxui::borderRounded | ftxui::color(c_border) | ftxui::bgcolor(c_bg_secondary);
    }
}

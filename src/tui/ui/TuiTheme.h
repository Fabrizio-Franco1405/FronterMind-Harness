#pragma once

#include <ftxui/screen/color.hpp>

namespace fm::tui::theme {

inline const ftxui::Color Accent    = ftxui::Color::RGB(203, 166, 247); // Mauve
inline const ftxui::Color User      = ftxui::Color::RGB(137, 180, 250); // Blue
inline const ftxui::Color Assistant = ftxui::Color::RGB(166, 227, 161); // Green
inline const ftxui::Color Tool      = ftxui::Color::RGB(249, 226, 175); // Yellow
inline const ftxui::Color Error     = ftxui::Color::RGB(243, 139, 168); // Red
inline const ftxui::Color Muted     = ftxui::Color::RGB(147, 153, 178); // Overlay2
inline const ftxui::Color Surface   = ftxui::Color::RGB(49, 50, 68);    // Surface0

} // namespace fm::tui::theme

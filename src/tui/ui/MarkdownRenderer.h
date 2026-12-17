#pragma once

#include <ftxui/dom/elements.hpp>
#include <string>

namespace fm::tui {

class MarkdownRenderer {
public:
    // Renderiza Markdown completo (tablas, listas, código, negritas, encabezados)
    // y separa visualmente los bloques <think>...</think>
    static ftxui::Element render(const std::string& raw_text,
                                 bool is_generating,
                                 size_t spinner_frame,
                                 ftxui::Color base_color = ftxui::Color::White);

    static std::string spinnerChar(size_t frame);

private:
    static ftxui::Element renderInline(const std::string& line, ftxui::Color base_color);
    static ftxui::Element renderMarkdownBody(const std::string& text, ftxui::Color base_color);
};

} // namespace fm::tui

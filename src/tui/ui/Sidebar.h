#pragma once

#include "TuiSession.h"
#include <ftxui/dom/elements.hpp>
#include <string>

namespace fm::tui {

class Sidebar {
public:
    static ftxui::Element render(const SessionStats& stats,
                                 const std::string& active_profile_name,
                                 size_t saved_models_count);
};

} // namespace fm::tui

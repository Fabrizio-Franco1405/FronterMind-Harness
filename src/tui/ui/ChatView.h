#pragma once

#include "TuiSession.h"
#include <ftxui/dom/elements.hpp>
#include <vector>

namespace fm::tui {

class ChatView {
public:
    static ftxui::Element render(const std::vector<ChatEntry>& messages,
                                 const SessionStats& stats,
                                 bool is_generating,
                                 size_t spinner_frame,
                                 float scroll_y);
};

} // namespace fm::tui

#include "Sidebar.h"
#include "TuiTheme.h"

#include <algorithm>

using namespace ftxui;

namespace fm::tui {

Element Sidebar::render(const SessionStats& stats,
                        const std::string& active_profile_name,
                        size_t saved_models_count) {
    float ctx_ratio = std::min(
            1.0f,
            static_cast<float>(stats.total_tokens) / static_cast<float>(stats.max_context_tokens)
        );

    return vbox({
        text(" SESIÓN ") | bold | color(theme::Accent),
        separator() | color(theme::Surface),
        text("Perfil:") | color(theme::Muted),
        text(" " + active_profile_name) | color(theme::Tool) | bold,
        separatorEmpty(),
        text("Motor local:") | color(theme::Muted),
        text(stats.engine_running ? " ● Encendido" : " ○ Apagado")
            | bold | color(stats.engine_running ? theme::Assistant : theme::Muted),
        separatorEmpty(),
        text("Guardados: " + std::to_string(saved_models_count)) | color(theme::Muted),
        separatorEmpty(),
        text("Contexto (" + std::to_string(stats.total_tokens) + " / " + std::to_string(stats.max_context_tokens) + "):")
                    | color(theme::Muted),
        gauge(ctx_ratio) | color(theme::Accent),
        separatorEmpty(),
        text("Herramientas:") | color(theme::Muted),
        text(" • 7 Nativas C++") | color(theme::Assistant),
        text(" • Llamadas: " + std::to_string(stats.tool_calls)) | color(Color::White),
        separatorEmpty(),
        text("Workspace:") | color(theme::Muted),
        paragraph(stats.workspace) | color(theme::Muted),
        filler(),
        text(" [Ctrl+E] Motor ON/OFF") | color(theme::Tool),
        text(" [Ctrl+K] Modelos") | color(theme::Accent),
        text(" [Ctrl+B] Ocultar") | color(theme::Muted),
    }) | size(WIDTH, EQUAL, 30) | borderRounded | color(theme::Surface);
}

} // namespace fm::tui

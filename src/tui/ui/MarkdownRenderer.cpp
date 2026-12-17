#include "MarkdownRenderer.h"
#include "TuiTheme.h"

#include <ftxui/dom/table.hpp>

#include <sstream>
#include <vector>

using namespace ftxui;

namespace fm::tui {

std::string MarkdownRenderer::spinnerChar(size_t frame) {
    static const std::vector<std::string> kFrames = {
        "⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"
    };
    return kFrames[frame % kFrames.size()];
}

// Renderiza **negritas** y `código inline` dentro de una línea
Element MarkdownRenderer::renderInline(const std::string& line, Color base_color) {
    Elements parts;
    size_t i = 0;
    const size_t n = line.size();

    auto pushWords = [&](const std::string& segment, bool is_bold, Color col) {
        size_t pos = 0;
        while (pos < segment.size()) {
            size_t space = segment.find(' ', pos);
            std::string chunk = (space == std::string::npos)
                ? segment.substr(pos)
                : segment.substr(pos, space - pos + 1);
            auto el = text(chunk) | color(col);
            if (is_bold) el = el | bold;
            parts.push_back(std::move(el));
            if (space == std::string::npos) break;
            pos = space + 1;
        }
    };

    while (i < n) {
        // Negrita: **texto**
        if (i + 1 < n && line[i] == '*' && line[i + 1] == '*') {
            size_t end = line.find("**", i + 2);
            if (end != std::string::npos) {
                pushWords(line.substr(i + 2, end - (i + 2)), true, Color::White);
                i = end + 2;
                continue;
            }
        }
        // Código inline: `texto`
        if (line[i] == '`') {
            size_t end = line.find('`', i + 1);
            if (end != std::string::npos) {
                parts.push_back(text(" " + line.substr(i + 1, end - (i + 1)) + " ")
                    | color(theme::Tool) | bgcolor(theme::Surface));
                i = end + 1;
                continue;
            }
        }

        size_t next_bold = line.find("**", i);
        size_t next_code = line.find('`', i);
        size_t next = std::min(next_bold, next_code);
        if (next == std::string::npos) next = n;
        if (next == i) next = i + 1;

        pushWords(line.substr(i, next - i), false, base_color);
        i = next;
    }

    if (parts.empty()) return text(" ");
    return hflow(std::move(parts));
}

Element MarkdownRenderer::renderMarkdownBody(const std::string& content, Color base_color) {
    Elements blocks;
    std::istringstream iss(content);
    std::string line;

    bool in_code_block = false;
    std::string code_lang;
    Elements code_lines;

    std::vector<std::vector<Element>> table_rows;

    auto flushTable = [&]() {
        if (table_rows.empty()) return;
        Table table(table_rows);
        table.SelectAll().Border(LIGHT);
        table.SelectAll().SeparatorVertical(LIGHT);
        table.SelectAll().SeparatorHorizontal(LIGHT);
        table.SelectRow(0).Decorate(bold);
        table.SelectRow(0).DecorateCells(color(theme::User));
        blocks.push_back(table.Render() | color(theme::Surface));
        blocks.push_back(separatorEmpty());
        table_rows.clear();
    };

    auto splitTableRow = [&](const std::string& row) {
        std::vector<Element> cells;
        std::string trimmed = row;
        if (!trimmed.empty() && trimmed.front() == '|') trimmed.erase(0, 1);
        if (!trimmed.empty() && trimmed.back() == '|') trimmed.pop_back();

        std::istringstream ss(trimmed);
        std::string cell;
        while (std::getline(ss, cell, '|')) {
            size_t start = cell.find_first_not_of(" \t");
            size_t end = cell.find_last_not_of(" \t");
            if (start == std::string::npos) {
                cells.push_back(text(" "));
            } else {
                std::string clean = cell.substr(start, end - start + 1);
                cells.push_back(hbox({text(" "), renderInline(clean, base_color), text(" ")}));
            }
        }
        return cells;
    };

    while (std::getline(iss, line)) {
        // 1. Bloques de código ```
        if (line.rfind("```", 0) == 0) {
            flushTable();
            if (!in_code_block) {
                in_code_block = true;
                code_lang = line.size() > 3 ? line.substr(3) : "code";
                code_lines.clear();
            } else {
                in_code_block = false;
                auto header = text(" " + code_lang + " ") | bold | color(theme::Muted);
                blocks.push_back(vbox({
                    header,
                    separator() | color(theme::Surface),
                    vbox(std::move(code_lines)),
                }) | borderRounded | color(theme::Surface));
            }
            continue;
        }

        if (in_code_block) {
            code_lines.push_back(text(" " + line) | color(theme::Assistant));
            continue;
        }

        // 2. Tablas Markdown (| col1 | col2 |)
        if (!line.empty() && line.front() == '|' && line.find('|', 1) != std::string::npos) {
            // Saltar fila separadora |---|---|
            bool is_sep = true;
            for (char c : line) {
                if (c != '|' && c != '-' && c != ':' && c != ' ' && c != '\t') {
                    is_sep = false;
                    break;
                }
            }
            if (!is_sep) {
                table_rows.push_back(splitTableRow(line));
            }
            continue;
        } else {
            flushTable();
        }

        // 3. Línea vacía
        if (line.empty()) {
            blocks.push_back(text(" "));
            continue;
        }

        // 4. Encabezados (#, ##, ###)
        if (line.rfind("### ", 0) == 0) {
            blocks.push_back(text(line.substr(4)) | bold | color(theme::User));
            continue;
        }
        if (line.rfind("## ", 0) == 0) {
            blocks.push_back(text(line.substr(3)) | bold | color(theme::Accent));
            continue;
        }
        if (line.rfind("# ", 0) == 0) {
            blocks.push_back(text(line.substr(2)) | bold | underlined | color(theme::Accent));
            continue;
        }

        // 5. Listas con viñetas (- o *)
        if (line.rfind("- ", 0) == 0 || line.rfind("* ", 0) == 0) {
            blocks.push_back(hbox({
                text("  • ") | bold | color(theme::Accent),
                renderInline(line.substr(2), base_color) | flex,
            }));
            continue;
        }

        // 6. Párrafo normal con formato inline
        blocks.push_back(renderInline(line, base_color));
    }

    flushTable();
    if (in_code_block && !code_lines.empty()) {
        blocks.push_back(vbox(std::move(code_lines)) | borderRounded | color(theme::Surface));
    }

    if (blocks.empty()) return text(" ");
    return vbox(std::move(blocks));
}

Element MarkdownRenderer::render(const std::string& raw_text,
                                 bool is_generating,
                                 size_t spinner_frame,
                                 Color base_color) {
    const std::string open_tag = "<think>";
    const std::string close_tag = "</think>";

    size_t open_pos = raw_text.find(open_tag);
    if (open_pos == std::string::npos) {
        return renderMarkdownBody(raw_text, base_color);
    }

    size_t content_start = open_pos + open_tag.size();
    size_t close_pos = raw_text.find(close_tag, content_start);

    std::string think_text;
    std::string answer_text;
    bool still_thinking = (close_pos == std::string::npos);

    if (still_thinking) {
        think_text = raw_text.substr(content_start);
    } else {
        think_text = raw_text.substr(content_start, close_pos - content_start);
        answer_text = raw_text.substr(close_pos + close_tag.size());
    }

    // Limpiar saltos iniciales
    while (!think_text.empty() && (think_text.front() == '\n' || think_text.front() == '\r'))
        think_text.erase(0, 1);
    while (!answer_text.empty() && (answer_text.front() == '\n' || answer_text.front() == '\r'))
        answer_text.erase(0, 1);

    std::string think_header = (still_thinking && is_generating)
        ? (" " + spinnerChar(spinner_frame) + " Pensando...")
        : " Razonamiento";

    Elements think_lines;
    std::istringstream tss(think_text);
    std::string tline;
    while (std::getline(tss, tline)) {
        think_lines.push_back(paragraph(tline) | color(theme::Muted) | dim);
    }

    auto think_box = vbox({
        text(think_header) | bold | color(theme::Accent),
        vbox(std::move(think_lines)),
    }) | borderLight | color(theme::Surface);

    if (answer_text.empty()) {
        return think_box;
    }

    return vbox({
        think_box,
        separatorEmpty(),
        renderMarkdownBody(answer_text, base_color),
    });
}

} // namespace fm::tui

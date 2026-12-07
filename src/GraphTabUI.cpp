#include "GraphTabUI.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <ranges>
#include <string>
#include <vector>
#include <ftxui/dom/elements.hpp>

using namespace ftxui;

Component CreateGraphTab(const GedcomData& data, FamilyGraph& graph) {
    struct State {
        std::string search_query;
        std::vector<std::string> filtered_ids;
        std::vector<std::string> filtered_labels;
        int selected_idx = 0;
        size_t last_data_size = static_cast<size_t>(-1);

        std::string path_from_id;
        std::string path_to_id;
        std::vector<std::string> path_lines;
        std::string path_status = "Wybierz dwie osoby z listy po lewej stronie.";
    };

    auto state = std::make_shared<State>();

    auto format_person = [&data](const std::string& id) -> std::string {
        auto it = data.people.find(id);
        if (it == data.people.end()) return id;
        const Person& p = it->second;
        return p.str();
    };

    auto recalculate_path = [&graph, state, format_person]() {
        state->path_lines.clear();
        if (state->path_from_id.empty() || state->path_to_id.empty()) {
            state->path_status = "Wybierz obie osoby, aby wyznaczyć ścieżkę.";
            return;
        }

        auto res = graph.findShortestKinshipPath(state->path_from_id, state->path_to_id);
        if (!res) {
            state->path_status = "Wynik: " + res.error();
            return;
        }

        state->path_status = "Długość ścieżki: " + std::to_string(res->size() - 1) + " kroków pokrewieństwa:";
        for (size_t i = 0; i < res->size(); ++i) {
            state->path_lines.push_back(std::to_string(i + 1) + ". " + format_person((*res)[i]));
        }
    };

    auto update_filter = [&data, state]() {
        state->filtered_ids.clear();
        state->filtered_labels.clear();
        state->selected_idx = 0;

        auto to_lower = [](std::string s) {
            std::ranges::transform(s, s.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return s;
        };

        std::string query_lower = to_lower(state->search_query);

        auto matches = data.people | std::views::values | std::views::filter([&](const Person& p) {
            if (query_lower.empty()) return true;
            std::string full_name = to_lower(p.given_names + " " + p.surname + " " + p.id);
            return full_name.find(query_lower) != std::string::npos;
        });

        for (const Person& p : matches) {
            state->filtered_ids.push_back(p.id);
            std::string name_p = p.given_names;
            if(name_p == "") name_p = "Nieznane";
            std::string label = name_p + " " + p.surname;
            label += " (";
            if (p.birth && p.birth->year) {
                label += std::to_string(static_cast<int>(*p.birth->year));
            }
            else{
                label += "?";
            }
            if(p.death){
                if(p.death -> year) label += "-" + std::to_string(static_cast<int>(*p.death->year));
                else label += "-?";
            }
            label += ")";
            state->filtered_labels.push_back(std::move(label));
        }
    };

    InputOption search_opt;
    search_opt.on_change = update_filter;
    auto search_input = Input(&state->search_query, "Szukaj osoby...", search_opt);

    auto person_menu = Menu(&state->filtered_labels, &state->selected_idx);

    auto get_currently_selected_id = [state]() -> std::string {
        if (!state->filtered_ids.empty() && state->selected_idx >= 0 &&
            static_cast<size_t>(state->selected_idx) < state->filtered_ids.size()) {
            return state->filtered_ids[state->selected_idx];
        }
        return "";
    };

    auto btn_set_from = Button("Ustaw jako Osobę 1", [state, get_currently_selected_id, recalculate_path]() {
        if (auto id = get_currently_selected_id(); !id.empty()) {
            state->path_from_id = id;
            recalculate_path();
        }
    });

    auto btn_set_to = Button("Ustaw jako Osobę 2", [state, get_currently_selected_id, recalculate_path]() {
        if (auto id = get_currently_selected_id(); !id.empty()) {
            state->path_to_id = id;
            recalculate_path();
        }
    });

    auto container = Container::Vertical({
        search_input,
        person_menu,
        Container::Horizontal({btn_set_from, btn_set_to})
    });

    return Renderer(container, [&, state, search_input, person_menu, btn_set_from, btn_set_to, update_filter, get_currently_selected_id, format_person]() {
        if (state->last_data_size != data.people.size()) {
            state->last_data_size = data.people.size();
            state->path_from_id.clear();
            state->path_to_id.clear();
            state->path_lines.clear();
            state->path_status = "Wybierz dwie osoby z listy po lewej stronie.";
            update_filter();
        }

        auto left_panel = vbox({
            hbox({text(" Szukaj: "), search_input->Render() | flex}),
            separator(),
            text("Pasujących osób: " + std::to_string(state->filtered_labels.size())) | dim,
            person_menu->Render() | vscroll_indicator | frame | flex
        }) | border | size(WIDTH, EQUAL, 42);

        Element coi_content;
        std::string selected_id = get_currently_selected_id();
        if (!selected_id.empty()) {
            auto coi_res = graph.calculateCOI(selected_id);
            if (coi_res) {
                double percent = (*coi_res) * 100.0;
                coi_content = vbox({
                    text("Wybrana osoba: " + format_person(selected_id)) | bold,
                    text(std::format("Współczynnik inbredu (COI): {:.4f} ({:.2f}%)", *coi_res, percent))
                        | color(*coi_res > 0.0 ? Color::Yellow : Color::Green) | bold
                });
            } else {
                coi_content = text("Błąd obliczeń: " + coi_res.error()) | color(Color::Red);
            }
        } else {
            coi_content = text("Zaznacz osobę na liście po lewej, aby zobaczyć jej COI.") | dim;
        }

        auto coi_panel = vbox({
            text(" Współczynnik inbredu (COI) ") | bold | color(Color::Cyan),
            separator(),
            coi_content
        }) | border;

        std::string from_label = state->path_from_id.empty() ? "(nie wybrano)" : format_person(state->path_from_id);
        std::string to_label   = state->path_to_id.empty()   ? "(nie wybrano)" : format_person(state->path_to_id);

        Elements path_elements = {
            text(" Najkrótsza ścieżka pokrewieństwa ") | bold | color(Color::Green),
            separator(),
            hbox({btn_set_from->Render(), text(" "), btn_set_to->Render()}),
            separator(),
            hbox({text("Osoba 1: ") | bold, text(from_label)}),
            hbox({text("Osoba 2: ") | bold, text(to_label)}),
            separator(),
            text(state->path_status) | color(Color::Yellow),
        };

        for (const auto& step : state->path_lines) {
            path_elements.push_back(text("  -> " + step));
        }

        auto path_panel = vbox(std::move(path_elements)) | vscroll_indicator | frame | border | flex;

        return vbox({
            text("Graf genealogiczny: " + std::to_string(graph.personCount()) +
                 " osób, " + std::to_string(graph.relationCount()) + " relacji rodzic-dziecko") | dim,
            hbox({
                left_panel,
                vbox({coi_panel, path_panel}) | flex
            }) | flex
        }) | flex;
    });
}
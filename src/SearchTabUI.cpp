#include "SearchTabUI.hpp"

#include <algorithm>
#include <cctype>
#include <ranges>
#include <string>
#include <vector>
#include <ftxui/dom/elements.hpp>

using namespace ftxui;

Component CreateSearchTab(const GedcomData& data) {
    struct State {
        std::string search_query;
        std::vector<std::string> filtered_ids;
        std::vector<std::string> filtered_labels;
        int selected_idx = 0;
        float scroll_y = 0.0f;
        Box right_panel_box;
        size_t last_data_size = static_cast<size_t>(-1);
    };

    auto state = std::make_shared<State>();

    auto update_filter = [&data, state]() {
        state->filtered_ids.clear();
        state->filtered_labels.clear();
        state->selected_idx = 0;
        state->scroll_y = 0.0f;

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
    auto search_input = Input(&state->search_query, "Wpisz imię, nazwisko bądź ID...", search_opt);

    MenuOption menu_opt;
    menu_opt.on_change = [state]() { state->scroll_y = 0.0f; };
    auto person_menu = Menu(&state->filtered_labels, &state->selected_idx, menu_opt);

    auto container = Container::Vertical({search_input, person_menu});

    return Renderer(container, [&data, state, search_input, person_menu, update_filter]() {
        if (state->last_data_size != data.people.size()) {
            state->last_data_size = data.people.size();
            update_filter();
        }

        auto left_panel = vbox({
            hbox({text(" Szukaj: "), search_input->Render() | flex}),
            separator(),
            text("Znaleziono: " + std::to_string(state->filtered_labels.size())) | dim,
            person_menu->Render() | vscroll_indicator | frame | flex
        }) | border | size(WIDTH, EQUAL, 42);

        Element details_content;
        if (!state->filtered_ids.empty() && state->selected_idx >= 0 &&
            static_cast<size_t>(state->selected_idx) < state->filtered_ids.size()) {

            const Person& p = data.people.at(state->filtered_ids[state->selected_idx]);

            std::string birth_str = "brak danych";
            if (p.birth) {
                birth_str = p.birth->raw_date.empty() ? "brak danych" : p.birth->raw_date;
                if (!p.birth->place.empty()) birth_str += " (" + p.birth->place + ")";
            }

            std::string death_str = "brak danych / żyje";
            if (p.death) {
                death_str = p.death->raw_date.empty() ? "brak danych - nie żyje" : p.death->raw_date;
                if (!p.death->place.empty()) death_str += " (" + p.death->place + ")";
            }

            auto get_person_label = [&](const std::string& target_id) -> std::string {
                auto it = data.people.find(target_id);
                if (it == data.people.end()) return "Nieznana osoba (" + target_id + ")";
                return it->second.str();
            };
            std::string name_p = p.given_names;
            if(name_p == "") name_p = "Nieznane";
            Elements lines = {
                text(name_p + " " + p.surname) | bold | color(Color::Cyan),
                text("ID w pliku: " + p.id) | dim,
                separator(),
                hbox({text("Urodzenie: ") | bold, text(birth_str)}),
                hbox({text("Śmierć:    ") | bold, text(death_str)}),
            };

            std::vector<std::string> spouses_labels;
            std::vector<std::string> children_labels;

            for (const auto& fam_id : p.spouse_in_family_ids) {
                auto fam_it = data.families.find(fam_id);
                if (fam_it == data.families.end()) continue;

                const Family& fam = fam_it->second;
                if (fam.partner1_id && *fam.partner1_id != p.id) {
                    spouses_labels.push_back(get_person_label(*fam.partner1_id));
                } else if (fam.partner2_id && *fam.partner2_id != p.id) {
                    spouses_labels.push_back(get_person_label(*fam.partner2_id));
                }

                for (const auto& child_id : fam.children_ids) {
                    children_labels.push_back(get_person_label(child_id));
                }
            }

            lines.push_back(separator());
            lines.push_back(text("Małżonkowie / Partnerzy:") | bold);
            if (spouses_labels.empty()) {
                lines.push_back(text(" brak") | dim);
            } else {
                for (const auto& spouse : spouses_labels) {
                    lines.push_back(text(" • " + spouse));
                }
            }

            lines.push_back(separator());
            lines.push_back(text("Dzieci (" + std::to_string(children_labels.size()) + "):") | bold);
            if (children_labels.empty()) {
                lines.push_back(text(" brak") | dim);
            } else {
                for (const auto& child : children_labels) {
                    lines.push_back(text(" • " + child));
                }
            }

            if (!p.other_events.empty()) {
                lines.push_back(separator());
                lines.push_back(text("Inne wydarzenia:") | bold);
                for (const auto& ev : p.other_events) {
                    lines.push_back(text(" • " + ev.str()));
                }
            }

            details_content = vbox(std::move(lines));
        } else {
            details_content = text("Brak osób spełniających kryteria.") | dim | center;
        }

        auto right_panel = vbox({
            text(" Szczegóły osoby ") | bold,
            separator(),
            details_content
                | focusPositionRelative(0.0f, state->scroll_y)
                | vscroll_indicator
                | frame
                | flex
        }) | border | flex | reflect(state->right_panel_box);

        return hbox({left_panel, right_panel}) | flex;
    }) | CatchEvent([state](ftxui::Event event) {
        if (event.is_mouse() && state->right_panel_box.Contain(event.mouse().x, event.mouse().y)) {
            if (event.mouse().button == Mouse::WheelUp) {
                state->scroll_y = std::max(0.0f, state->scroll_y - 0.1f);
                return true;
            }
            if (event.mouse().button == Mouse::WheelDown) {
                state->scroll_y = std::min(1.0f, state->scroll_y + 0.1f);
                return true;
            }
        }
        if (event == ftxui::Event::PageUp) {
            state->scroll_y = std::max(0.0f, state->scroll_y - 0.2f);
            return true;
        }
        if (event == ftxui::Event::PageDown) {
            state->scroll_y = std::min(1.0f, state->scroll_y + 0.2f);
            return true;
        }
        return false;
    });
}
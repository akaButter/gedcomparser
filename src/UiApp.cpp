#include <algorithm>
#include <cctype>
#include <chrono>
#include <ranges>
#include <string>
#include <vector>
#include "Person.hpp"
#include "GedcomParser.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>



class UiApp {
public:
    void run() {
        using namespace ftxui;

        auto screen = ScreenInteractive::Fullscreen();

        int active_screen = 0;
        std::string file_path = "data/simple_gedcom.ged";
        std::string status_message = "Podaj ścieżkę do pliku .ged i kliknij Wczytaj.";

        GedcomData data;
        std::string search_query;
        std::vector<std::string> filtered_ids;
        std::vector<std::string> filtered_labels;
        int selected_person_idx = 0;

        float right_scroll_y = 0.0f;
        Box right_panel_box;
        
        int main_tab_index = 0;
        std::vector<std::string> tab_titles = {
            "1. Wyszukiwarka osób",
            "2. Statystyki (TODO)",
            "3. Analiza COI (TODO)"
        };

        auto update_filter = [&]() {
            filtered_ids.clear();
            filtered_labels.clear();
            selected_person_idx = 0;
            auto to_lower = [](std::string s) {
                std::ranges::transform(s, s.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                return s;
            };

            std::string query_lower = to_lower(search_query);

            auto matches = data.people | std::views::values | std::views::filter([&](const Person& p) {
                if (query_lower.empty()) return true;
                std::string full_name = to_lower(p.given_names + " " + p.surname + " " + p.id);
                return full_name.find(query_lower) != std::string::npos;
            });

            for (const Person& p : matches) {
                filtered_ids.push_back(p.id);
                std::string label = p.given_names + " " + p.surname;
                if (p.birth && p.birth->year) {
                    label += " (" + std::to_string(static_cast<int>(*p.birth->year)) + ")";
                }
                filtered_labels.push_back(std::move(label));
            }
        };

        auto input_file = Input(&file_path, "Ścieżka do pliku .ged...");
        auto btn_load = Button("Wczytaj plik", [&]() {
            auto result = GedcomParser::parseFile(file_path);
            if (!result) {
                status_message = "Błąd: " + result.error();
                return;
            }
            data = std::move(*result);
            update_filter();
            active_screen = 1;
        });
        auto btn_exit_start = Button("Wyjdź", screen.ExitLoopClosure());

        auto load_container = Container::Vertical({
            input_file,
            Container::Horizontal({btn_load, btn_exit_start})
        });

        auto load_renderer = Renderer(load_container, [&]() {
            return vbox({
                text(" GedcomParser - Parser do drzew genealogicznych ") | bold | center,
                separator(),
                hbox({text(" Plik GEDCOM: "), input_file->Render() | flex}) | border,
                hbox({btn_load->Render(), text(" "), btn_exit_start->Render()}) | center,
                separator(),
                text(status_message) | color(Color::Yellow) | center
            }) | border | center;
        });

        auto tab_toggle = Toggle(&tab_titles, &main_tab_index);

        auto search_input = Input(&search_query, "Wpisz imię, nazwisko bądź ID...", InputOption{
            .on_change = update_filter
        });
        auto person_menu = Menu(&filtered_labels, &selected_person_idx, MenuOption{.on_change = [&]() { right_scroll_y = 0.0f; }});

        auto btn_change_file = Button("Zmień plik", [&]() {
            status_message = "Wczytano poprzednio: " + file_path;
            active_screen = 0;
        });
        auto btn_quit = Button("Wyjdź", screen.ExitLoopClosure());

        auto search_tab_container = Container::Vertical({
            search_input,
            person_menu
        });

        auto search_tab_renderer = Renderer(search_tab_container, [&]() {
            auto left_panel = vbox({
                hbox({text(" Szukaj: "), search_input->Render() | flex}),
                separator(),
                text("Znaleziono: " + std::to_string(filtered_labels.size())) | dim,
                person_menu->Render() | vscroll_indicator | frame | flex
            }) | border | size(WIDTH, EQUAL, 42);

            Element details_content;
            if (!filtered_ids.empty() && selected_person_idx >= 0 &&
                static_cast<size_t>(selected_person_idx) < filtered_ids.size()) {
                
                const Person& p = data.people.at(filtered_ids[selected_person_idx]);
                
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

                details_content = vbox({
                    text(p.given_names + " " + p.surname) | bold | color(Color::Cyan),
                    text("ID w pliku: " + p.id) | dim,
                    separator(),
                    hbox({text("Urodzenie: ") | bold, text(birth_str)}),
                    hbox({text("Śmierć:    ") | bold, text(death_str)}),
                    hbox({text("Rodzina pochodzenia (FAMC): ") | bold, text(p.child_in_family_id.value_or("brak"))}),
                    hbox({text("Liczba małżeństw (FAMS):    ") | bold, text(std::to_string(p.spouse_in_family_ids.size()))})
                });
                auto get_person_label = [&](const std::string& target_id) -> std::string {
                    auto it = data.people.find(target_id);
                    if (it == data.people.end()) {
                        return "Nieznana osoba (" + target_id + ")";
                    }
                    const Person& target = it->second;
                    std::string label = target.str();
                    return label;
                };

                Elements lines = {
                    text(p.given_names + " " + p.surname) | bold | color(Color::Cyan),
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
                    | focusPositionRelative(0.0f, right_scroll_y)
                    | vscroll_indicator
                    | frame
                    | flex
            }) | border | flex | reflect(right_panel_box);
            

            return hbox({left_panel, right_panel}) | flex;

            
        })| CatchEvent([&](Event event) {
            if (event.is_mouse() && right_panel_box.Contain(event.mouse().x, event.mouse().y)) {
                if (event.mouse().button == Mouse::WheelUp) {
                    right_scroll_y = std::max(0.0f, right_scroll_y - 0.1f);
                    return true;
                }
                if (event.mouse().button == Mouse::WheelDown) {
                    right_scroll_y = std::min(1.0f, right_scroll_y + 0.1f);
                    return true;
                }
            }
            if (event == Event::PageUp) {
                right_scroll_y = std::max(0.0f, right_scroll_y - 0.2f);
                return true;
            }
            if (event == Event::PageDown) {
                right_scroll_y = std::min(1.0f, right_scroll_y + 0.2f);
                return true;
            }
            return false;
        });

        auto stats_placeholder = Renderer([] {
            return text("Miejsce na raporty wiekowe z std::chrono (średnia długość życia itp.)") | center | border | flex;
        });
        auto coi_placeholder = Renderer([] {
            return text("Miejsce na obliczanie współczynnika inbredu (COI) z Boost.Graph") | center | border | flex;
        });

        auto tabs_content = Container::Tab({
            search_tab_renderer,
            stats_placeholder,
            coi_placeholder
        }, &main_tab_index);

        auto main_container = Container::Vertical({
            Container::Horizontal({tab_toggle, btn_change_file, btn_quit}),
            tabs_content
        });

        auto main_renderer = Renderer(main_container, [&]() {
            return vbox({
                hbox({
                    text(" GedcomParser ") | bold | inverted,
                    text(" "),
                    tab_toggle->Render() | flex,
                    btn_change_file->Render(),
                    text(" "),
                    btn_quit->Render()
                }),
                separator(),
                tabs_content->Render() | flex
            });
        });

        auto root_container = Container::Tab({
            load_renderer,
            main_renderer
        }, &active_screen);

        screen.Loop(root_container);
    }
};
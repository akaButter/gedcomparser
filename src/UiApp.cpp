#include "UiApp.hpp"

#include <string>
#include <vector>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include "Person.hpp"
#include "GedcomParser.hpp"
#include "FamilyGraph.hpp"
#include "Statistics.hpp"
#include "SearchTabUI.hpp"
#include "StatsTabUI.hpp"
#include "GraphTabUI.hpp"

void UiApp::run() {
    using namespace ftxui;

    auto screen = ScreenInteractive::Fullscreen();

    int active_screen = 0;
    std::string file_path = "data/simple_gedcom.ged";
    std::string status_message = "Podaj ścieżkę do pliku .ged i kliknij Wczytaj.";

    GedcomData data;
    FamilyGraph graph;
    LifespanStats lifespan_stats;
    FamilyStats family_stats;
    TopNamesStats top_names_stats;

    int main_tab_index = 0;
    std::vector<std::string> tab_titles = {
        "1. Wyszukiwarka osób",
        "2. Statystyki",
        "3. Analiza COI i Graf"
    };

    auto input_file = Input(&file_path, "Ścieżka do pliku .ged...");
    auto btn_load = Button("Wczytaj plik", [&]() {
        auto result = GedcomParser::parseFile(file_path);
        if (!result) {
            status_message = "Błąd: " + result.error();
            return;
        }
        data = std::move(*result);

        graph.build(data);
        Statistics stats_engine(data);
        lifespan_stats = stats_engine.computeLifespanStats();
        family_stats = stats_engine.computeFamilyStats();
        top_names_stats = stats_engine.computeTopNames(10);

        active_screen = 1;
    });
    auto btn_exit_start = Button("Wyjdź", screen.ExitLoopClosure());

    auto load_container = Container::Vertical({
        input_file,
        Container::Horizontal({btn_load, btn_exit_start})
    });

    auto load_renderer = Renderer(load_container, [&]() {
        return vbox({
            text(" GedcomParser - Analizator drzew genealogicznych ") | bold | center,
            separator(),
            hbox({text(" Plik GEDCOM: "), input_file->Render() | flex}) | border,
            hbox({btn_load->Render(), text(" "), btn_exit_start->Render()}) | center,
            separator(),
            text(status_message) | color(Color::Yellow) | center
        }) | border | center;
    });

    auto tab_toggle = Toggle(&tab_titles, &main_tab_index);
    auto btn_change_file = Button("Zmień plik", [&]() {
        status_message = "Wczytano poprzednio: " + file_path;
        active_screen = 0;
    });
    auto btn_quit = Button("Wyjdź", screen.ExitLoopClosure());

    auto search_tab = CreateSearchTab(data);
    auto stats_tab = CreateStatsTab(lifespan_stats, family_stats, top_names_stats);
    auto graph_tab = CreateGraphTab(data, graph);

    auto tabs_content = Container::Tab({
        search_tab,
        stats_tab,
        graph_tab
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
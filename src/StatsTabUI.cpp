#include "StatsTabUI.hpp"

#include <format>
#include <string>
#include <ftxui/dom/elements.hpp>

using namespace ftxui;

Component CreateStatsTab(
    const LifespanStats& lifespan,
    const FamilyStats& family_stats,
    const TopNamesStats& top_names
) {
    return Renderer([&]() {
        Elements life_lines = {
            text(" Długość życia ") | bold | color(Color::Cyan),
            separator(),
            text("Próba (osoby z datą ur. i śm.): " + std::to_string(lifespan.sample_size)),
        };

        if (lifespan.sample_size > 0) {
            life_lines.push_back(text(std::format("Średnia długość życia:   {:.1f} lat", lifespan.average)) | bold);
            life_lines.push_back(text(std::format("Mediana długości życia:  {:.1f} lat", lifespan.median)));
            life_lines.push_back(text(std::format("Odchylenie standardowe:  {:.1f} lat", lifespan.std_dev)));
            life_lines.push_back(text(std::format("Zakres (min - max):      {:.0f} - {:.0f} lat", lifespan.min_age, lifespan.max_age)));

            if (lifespan.avg_male) {
                life_lines.push_back(text(std::format("Średnia (mężczyźni):     {:.1f} lat", *lifespan.avg_male)));
            }
            if (lifespan.avg_female) {
                life_lines.push_back(text(std::format("Średnia (kobiety):       {:.1f} lat", *lifespan.avg_female)));
            }
        } else {
            life_lines.push_back(text("Brak wystarczających danych o datach.") | dim);
        }

        Elements fam_lines = {
            text(" Statystyki rodzin ") | bold | color(Color::Green),
            separator(),
            text("Liczba rekordów rodzin (FAM):       " + std::to_string(family_stats.total_families)),
            text("Rodziny posiadające dzieci:         " + std::to_string(family_stats.families_with_children)),
            text(std::format("Średnia dzieci (wszystkie rodziny): {:.2f}", family_stats.avg_children_all)),
            text(std::format("Średnia dzieci (rodziny z dziećmi): {:.2f}", family_stats.avg_children_non_empty)) | bold,
            text("Maksymalna liczba dzieci w rodzinie: " + std::to_string(family_stats.max_children))
        };

        auto left_col = vbox({
            vbox(std::move(life_lines)) | border,
            vbox(std::move(fam_lines)) | border | flex
        }) | flex;

        Elements names_lines = {
            text(" Top 10 najczęstszych imion ") | bold | color(Color::Yellow),
            separator()
        };
        for (size_t i = 0; i < top_names.top_given_names.size(); ++i) {
            const auto& item = top_names.top_given_names[i];
            names_lines.push_back(text(std::format("{:>2}. {:<18} ({})", i + 1, item.name, item.count)));
        }

        Elements surnames_lines = {
            text(" Top 10 najczęstszych nazwisk ") | bold | color(Color::Magenta),
            separator()
        };
        for (size_t i = 0; i < top_names.top_surnames.size(); ++i) {
            const auto& item = top_names.top_surnames[i];
            surnames_lines.push_back(text(std::format("{:>2}. {:<18} ({})", i + 1, item.name, item.count)));
        }

        auto right_col = hbox({
            vbox(std::move(names_lines)) | border | flex,
            vbox(std::move(surnames_lines)) | border | flex
        }) | flex;

        return hbox({left_col, right_col}) | flex;
    });
}
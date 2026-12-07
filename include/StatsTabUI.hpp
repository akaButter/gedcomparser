#pragma once

#include <ftxui/component/component.hpp>
#include "Statistics.hpp"

ftxui::Component CreateStatsTab(
    const LifespanStats& lifespan,
    const FamilyStats& family_stats,
    const TopNamesStats& top_names
);
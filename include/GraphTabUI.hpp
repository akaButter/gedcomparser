#pragma once

#include <ftxui/component/component.hpp>
#include "FamilyGraph.hpp"
#include "Person.hpp"

ftxui::Component CreateGraphTab(const GedcomData& data, FamilyGraph& graph);
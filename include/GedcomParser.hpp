#pragma once

#include "Person.hpp"
#include <expected>
#include <filesystem>
#include <string>

class GedcomParser {
public:
    static std::expected<GedcomData, std::string> parseFile(const std::filesystem::path& filepath);

private:
    static void parseName(const std::string& raw_name, Person& person);
    static void parseDate(const std::string& raw_date, LifeEvent& event);
};
#include "GedcomParser.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <sstream>

std::expected<GedcomData, std::string> GedcomParser::parseFile(const std::filesystem::path& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return std::unexpected("Cannot open file: " + filepath.string());
    }

    GedcomData data;
    std::string line;
    size_t line_number = 0;

    Person* current_person = nullptr;
    Family* current_family = nullptr;
    LifeEvent* current_event = nullptr;

    while (std::getline(file, line)) {
        ++line_number;
        if (line_number == 1 && line.starts_with("\xEF\xBB\xBF")) {
            line.erase(0, 3);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) continue;

        std::istringstream iss(line);
        int level = -1;
        if (!(iss >> level)) {
            return std::unexpected("Syntax error in line: " + std::to_string(line_number) + ": no level found. Line: " + line);
        }

        std::string token1;
        if (!(iss >> token1)) {
            return std::unexpected("Syntax error in line: " + std::to_string(line_number) + ": uncomplete line. Line: "+ line);
        }

        if (level == 0) {
            current_person = nullptr;
            current_family = nullptr;
            current_event = nullptr;

            std::string tag;
            if (token1.starts_with('@') && token1.ends_with('@')) {
                iss >> tag;
                if (tag == "INDI") {
                    Person p;
                    p.id = token1;
                    auto [it, _] = data.people.emplace(p.id, std::move(p));
                    current_person = &it->second;
                } else if (tag == "FAM") {
                    Family f;
                    f.id = token1;
                    auto [it, _] = data.families.emplace(f.id, std::move(f));
                    current_family = &it->second;
                }
            }
            continue;
        }

        std::string value;
        std::getline(iss >> std::ws, value);

        if(level == 1) {
            current_event = nullptr;

            if(current_person) {
                if (token1 == "NAME") {
                    parseName(value, *current_person);
                } else if (token1 == "SEX") {
                    if (value == "M") current_person->gender = Gender::MALE;
                    else if (value == "F") current_person->gender = Gender::FEMALE;
                    else current_person->gender = Gender::OTHER;
                } else if (token1 == "BIRT") {
                    current_person->birth = LifeEvent{.type = "BIRT"};
                    current_event = &(*current_person->birth);
                } else if (token1 == "DEAT") {
                    current_person->death = LifeEvent{.type = "DEAT"};
                    current_event = &(*current_person->death);
                } else if (token1 == "FAMC") {
                    current_person->child_in_family_id = value;
                } else if (token1 == "FAMS") {
                    current_person->spouse_in_family_ids.push_back(value);
                } else if (token1 != "" && token1 != "_UPD" && token1 != "RIN" && token1 != "_UID") {
                    current_person->other_events.push_back(LifeEvent{.type = token1, .description = value});
                    current_event = &current_person->other_events.back();
                }
            } else if(current_family) {
                if (token1 == "HUSB") {
                    current_family->partner1_id = value;
                } else if (token1 == "WIFE") {
                    current_family->partner2_id = value;
                } else if (token1 == "CHIL") {
                    current_family->children_ids.push_back(value);
                } else if (token1 == "MARR") {
                    current_family->marriage = LifeEvent{.type = "MARR"};
                    current_event = &(*current_family->marriage);
                }
            }
        }
        else if (level == 2 && current_event) {
            if (token1 == "DATE") {
                current_event->raw_date = value;
                parseDate(value, *current_event);
            } else if (token1 == "PLAC") {
                current_event->place = value;
            } else if (token1 == "NOTE") {
                current_event->description = value;
            }
        }
    }

    return data;
}

void GedcomParser::parseName(const std::string& raw_name, Person& person) {
    auto first_slash = raw_name.find('/');
    auto last_slash = raw_name.rfind('/');

    if (first_slash != std::string::npos && last_slash != std::string::npos && first_slash < last_slash) {
        person.given_names = raw_name.substr(0, first_slash);

        while (!person.given_names.empty() && person.given_names.back() == ' ') {
            person.given_names.pop_back();
        }
        person.surname = raw_name.substr(first_slash + 1, last_slash - first_slash - 1);
    } else {
        person.given_names = raw_name;
    }
}

void GedcomParser::parseDate(const std::string& raw_date, LifeEvent& event) {
    static const std::unordered_map<std::string, unsigned> months = {
        {"JAN", 1}, {"FEB", 2}, {"MAR", 3}, {"APR", 4},
        {"MAY", 5}, {"JUN", 6}, {"JUL", 7}, {"AUG", 8},
        {"SEP", 9}, {"OCT", 10}, {"NOV", 11}, {"DEC", 12}
    };

    std::istringstream iss(raw_date);
    std::vector<std::string> parts;
    std::string part;
    while (iss >> part) {
        parts.push_back(part);
    }

    if (parts.empty()) return;

    int y = 0;
    const auto& last = parts.back();
    if (std::from_chars(last.data(), last.data() + last.size(), y).ec == std::errc{}) {
        event.year = std::chrono::year{y};

        if (parts.size() == 3) {
            unsigned d = 0;
            auto it = months.find(parts[1]);
            if (std::from_chars(parts[0].data(), parts[0].data() + parts[0].size(), d).ec == std::errc{} && it != months.end()) {
                std::chrono::year_month_day ymd{
                    std::chrono::year{y},
                    std::chrono::month{it->second},
                    std::chrono::day{d}
                };
                if (ymd.ok()) {
                    event.exact_date = ymd;
                }
            }
        }
    }
}
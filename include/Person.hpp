#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
enum Gender{
    MALE,
    FEMALE,
    OTHER
};
struct LifeEvent {
    std::string type{};
    std::string description{};
    std::string raw_date{};
    std::string place{};

    std::optional<std::chrono::year> year{};
    std::optional<std::chrono::year_month_day> exact_date{};

    public:
        std::string str() const;
};
struct Person {
    std::string id;
    std::string given_names;
    std::string surname;
    std::string chosen_surname;
    Gender gender = Gender::OTHER;

    std::optional<LifeEvent> birth;
    std::optional<LifeEvent> death;
    std::vector<LifeEvent> other_events;

    std::optional<std::string> child_in_family_id;
    std::vector<std::string> spouse_in_family_ids;

    public:
        friend std::ostream& operator<<(std::ostream& os, const Person& p);
        std::string str() const;
};

struct Family {
    std::string id;
    std::optional<std::string> partner1_id;
    std::optional<std::string> partner2_id;
    std::optional<LifeEvent> marriage;
    std::vector<std::string> children_ids;
    public:
        friend std::ostream& operator<<(std::ostream& os, const Family& f);
        
};

struct GedcomData {
    std::unordered_map<std::string, Person> people;
    std::unordered_map<std::string, Family> families;
};
#pragma once

#include <chrono>
#include <concepts>
#include <optional>
#include <string>
#include <vector>

#include "Person.hpp"
template <typename T>
concept HistoricalPersonRecord = requires(const T& p) {
    { p.given_names } -> std::convertible_to<std::string>;
    { p.surname } -> std::convertible_to<std::string>;
    { p.gender } -> std::same_as<const Gender&>;
    { p.birth } -> std::same_as<const std::optional<LifeEvent>&>;
    { p.death } -> std::same_as<const std::optional<LifeEvent>&>;
};

struct LifespanStats {
    size_t sample_size = 0;
    double average = 0.0;
    double median = 0.0;
    double std_dev = 0.0;
    double min_age = 0.0;
    double max_age = 0.0;
    std::optional<double> avg_male;
    std::optional<double> avg_female;
};

struct FamilyStats {
    size_t total_families = 0;
    size_t families_with_children = 0;
    double avg_children_all = 0.0;
    double avg_children_non_empty = 0.0;
    size_t max_children = 0;
};

struct NameFrequency {
    std::string name;
    size_t count = 0;
};

struct TopNamesStats {
    std::vector<NameFrequency> top_given_names;
    std::vector<NameFrequency> top_surnames;
};

class Statistics {
public:
    explicit Statistics(const GedcomData& data);

    template <HistoricalPersonRecord PersonT>
    static std::optional<double> calculateAgeAtDeath(const PersonT& person);

    LifespanStats computeLifespanStats() const;
    FamilyStats computeFamilyStats() const;
    TopNamesStats computeTopNames(size_t top_n = 10) const;

private:
    const GedcomData& data_;
};

template <HistoricalPersonRecord PersonT>
std::optional<double> Statistics::calculateAgeAtDeath(const PersonT& person) {
    if (!person.birth || !person.death) {
        return std::nullopt;
    }

    double age_years = -1.0;

    if (person.birth->exact_date && person.death->exact_date) {
        std::chrono::sys_days birth_days{*person.birth->exact_date};
        std::chrono::sys_days death_days{*person.death->exact_date};
        auto diff_days = (death_days - birth_days).count();
        age_years = static_cast<double>(diff_days) / 365.2425;
    }
    else if (person.birth->year && person.death->year) {
        auto diff_years = (*person.death->year - *person.birth->year).count();
        age_years = static_cast<double>(diff_years);
    } else {
        return std::nullopt;
    }

    if (age_years < 0.0 || age_years > 123.0) {
        return std::nullopt;
    }

    return age_years;
}
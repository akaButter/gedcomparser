#include "Statistics.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <ranges>
#include <sstream>
#include <unordered_map>

Statistics::Statistics(const GedcomData& data) : data_(data) {}

LifespanStats Statistics::computeLifespanStats() const {
    LifespanStats stats;
    std::vector<double> all_ages;
    std::vector<double> male_ages;
    std::vector<double> female_ages;

    for (const auto& person : data_.people | std::views::values) {
        if (auto age = calculateAgeAtDeath(person)) {
            all_ages.push_back(*age);
            if (person.gender == Gender::MALE) {
                male_ages.push_back(*age);
            } else if (person.gender == Gender::FEMALE) {
                female_ages.push_back(*age);
            }
        }
    }

    if (all_ages.empty()) {
        return stats;
    }

    std::ranges::sort(all_ages);
    stats.sample_size = all_ages.size();
    stats.min_age = all_ages.front();
    stats.max_age = all_ages.back();

    double sum = std::accumulate(all_ages.begin(), all_ages.end(), 0.0);
    stats.average = sum / static_cast<double>(all_ages.size());

    size_t mid = all_ages.size() / 2;
    if (all_ages.size() % 2 == 0) {
        stats.median = (all_ages[mid - 1] + all_ages[mid]) / 2.0;
    } else {
        stats.median = all_ages[mid];
    }

    double sq_diff_sum = 0.0;
    for (double a : all_ages) {
        double diff = a - stats.average;
        sq_diff_sum += diff * diff;
    }
    stats.std_dev = std::sqrt(sq_diff_sum / static_cast<double>(all_ages.size()));

    if (!male_ages.empty()) {
        double m_sum = std::accumulate(male_ages.begin(), male_ages.end(), 0.0);
        stats.avg_male = m_sum / static_cast<double>(male_ages.size());
    }
    if (!female_ages.empty()) {
        double f_sum = std::accumulate(female_ages.begin(), female_ages.end(), 0.0);
        stats.avg_female = f_sum / static_cast<double>(female_ages.size());
    }

    return stats;
}

FamilyStats Statistics::computeFamilyStats() const {
    FamilyStats stats;
    stats.total_families = data_.families.size();

    if (stats.total_families == 0) {
        return stats;
    }

    size_t total_children = 0;

    for (const auto& fam : data_.families | std::views::values) {
        size_t count = fam.children_ids.size();
        total_children += count;

        if (count > 0) {
            ++stats.families_with_children;
        }
        if (count > stats.max_children) {
            stats.max_children = count;
        }
    }

    stats.avg_children_all = static_cast<double>(total_children) / static_cast<double>(stats.total_families);
    if (stats.families_with_children > 0) {
        stats.avg_children_non_empty =
            static_cast<double>(total_children) / static_cast<double>(stats.families_with_children);
    }

    return stats;
}

TopNamesStats Statistics::computeTopNames(size_t top_n) const {
    std::unordered_map<std::string, size_t> given_counts;
    std::unordered_map<std::string, size_t> surname_counts;

    for (const auto& person : data_.people | std::views::values) {
        std::istringstream iss(person.given_names);
        std::string single_name;
        while (iss >> single_name) {
            if (single_name != "?" && single_name != "NN") {
                ++given_counts[single_name];
            }
        }

        if (!person.surname.empty() && person.surname != "?" && person.surname != "NN") {
            ++surname_counts[person.surname];
        }
    }

    auto build_top_list = [top_n](const std::unordered_map<std::string, size_t>& map) {
        std::vector<NameFrequency> list;
        list.reserve(map.size());
        for (const auto& [name, count] : map) {
            list.push_back(NameFrequency{.name = name, .count = count});
        }

        std::ranges::sort(list, [](const NameFrequency& a, const NameFrequency& b) {
            if (a.count != b.count) return a.count > b.count;
            return a.name < b.name;
        });

        if (list.size() > top_n) {
            list.resize(top_n);
        }
        return list;
    };

    return TopNamesStats{
        .top_given_names = build_top_list(given_counts),
        .top_surnames = build_top_list(surname_counts)
    };
}
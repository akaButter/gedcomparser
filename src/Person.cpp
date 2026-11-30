#include <Person.hpp>
#include <iostream>

std::ostream& operator<<(std::ostream& os, const Person& p) {
    os << p.id << ": " << p.given_names << " " << p.surname;
    if (p.birth && p.birth->year) {
        os << " (ur. " << static_cast<int>(*p.birth->year) << ")";
    }
    if (p.death && p.death->year) {
        os << " (zm. " << static_cast<int>(*p.death->year) << ")";
    }
    return os;
}

std::ostream& operator<<(std::ostream& os, const Family& f){
    os << f.id << ": Partner1=" << f.partner1_id.value_or("brak")
                  << ", Partner2=" << f.partner2_id.value_or("brak")
                  << ", Children: " << f.children_ids.size();
    return os;
}
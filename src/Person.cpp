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

std::string LifeEvent::str() const{
    std::string desc = "";
    desc += type;
    if(description != "") desc += ": " + description;
    if(raw_date != "") desc += ", " + raw_date;
    if(place != "") desc += ", " + place;
    return desc;
}

std::string Person::str() const{
    std::stringstream desc;
    if(given_names == "") desc << "Nienane";
    else desc << given_names;

    desc << " " << surname;
    if (birth && birth->year) {
        desc << " (ur. " << static_cast<int>(*birth->year);
    }
    else desc << "(ur. ???";
    if (death) {
        if(death->year) desc << " - zm. " << static_cast<int>(*death->year);
        else desc << " - zm. ??? ";
    }
    desc << ")";

    return desc.str();
}
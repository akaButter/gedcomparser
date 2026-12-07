#include <gtest/gtest.h>
#include <chrono>

#include "GedcomParser.hpp"
#include "Person.hpp"
TEST(GedcomParserTest, HandlesNonExistentFileWithExpected) {
    auto result = GedcomParser::parseFile("nie_istnieje.ged");
    ASSERT_FALSE(result.has_value());
}

TEST(GedcomParserTest, ParsesSampleGedcomTreeCorrectly) {
    auto result = GedcomParser::parseFile("../data/simple_gedcom.ged");
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->people.size(), 3);
    ASSERT_EQ(result->families.size(), 1);

    const auto& jan = result->people.at("@I1@");
    EXPECT_EQ(jan.given_names, "Jan");
    EXPECT_EQ(jan.surname, "Kowalski");
    
}
TEST(GedcomParserTest, ParserDatesAndPlacesCorrectly){
    auto result = GedcomParser::parseFile("../data/simple_gedcom.ged");
    ASSERT_TRUE(result.has_value());
    const auto& jan = result->people.at("@I1@");
    ASSERT_TRUE(jan.birth.has_value());
    EXPECT_EQ(jan.birth->year, std::chrono::year{1820});
    std::chrono::year_month_day d2 = std::chrono::year{1890} / std::chrono::month{12} / std::chrono::day{12};
    ASSERT_TRUE(jan.death.has_value());
    EXPECT_EQ(jan.death->exact_date, std::chrono::year_month_day{d2});
    EXPECT_EQ(jan.death->place, "Kurzelów");

}
TEST(GedcomParserTest, ParsesOtherEvents) {
    auto result = GedcomParser::parseFile("../data/simple_gedcom.ged");
    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result->people.contains("@I1@"));

    const auto& jan = result->people.at("@I1@");
    ASSERT_EQ(jan.other_events.size(), 1);

    const auto& occu = jan.other_events[0];
    EXPECT_EQ(occu.type, "OCCU");
    EXPECT_EQ(occu.description, "Malarz");
    EXPECT_EQ(occu.raw_date, "1870");
    EXPECT_TRUE(occu.place.empty());

    ASSERT_TRUE(occu.year.has_value());
    EXPECT_EQ(*occu.year, std::chrono::year{1870});

    EXPECT_EQ(occu.str(), "OCCU: Malarz, 1870");
}
TEST(GedcomParserTest, ParsesHugeTreeCorrectly){
    auto result = GedcomParser::parseFile("../data/royal92.ged");

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->people.size(), 3010);
    const auto& p = result->people.at("@I2989@");
    EXPECT_EQ(p.given_names, "Ian");
    EXPECT_EQ(p.surname, "McCorquodale");
    ASSERT_TRUE(p.birth.has_value());
    EXPECT_EQ(p.birth->year, std::chrono::year{1937});
    std::chrono::year_month_day d2 = std::chrono::year{1937} / std::chrono::month{10} / std::chrono::day{11};
    EXPECT_EQ(p.birth->exact_date, std::chrono::year_month_day{d2});

    
}
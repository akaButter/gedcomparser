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
    ASSERT_TRUE(jan.birth.has_value());
    EXPECT_EQ(jan.birth->year, std::chrono::year{1820});
}
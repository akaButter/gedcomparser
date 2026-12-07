cmake_minimum_required(VERSION 3.20)

project(GedcomParser
    VERSION 0.1.0
    DESCRIPTION "Parser genealogicznych plikow GEDCOM"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(BOOST_INCLUDE_PATH "C:/boost_1_92_0" CACHE PATH "Sciezka do katalogu Boost")
if(NOT EXISTS "${BOOST_INCLUDE_PATH}/boost/version.hpp")
    message(FATAL_ERROR "Nie znaleziono Boosta w: ${BOOST_INCLUDE_PATH}")
endif()

add_library(Boost::headers INTERFACE IMPORTED)
target_include_directories(Boost::headers INTERFACE "${BOOST_INCLUDE_PATH}")

include(FetchContent)
FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
    GIT_TAG        v5.0.0
)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(ftxui googletest)

set(LIB_SOURCES
    src/GedcomParser.cpp
    src/FamilyGraph.cpp
    src/Statistics.cpp
    src/Person.cpp
    src/UiApp.cpp
    src/SearchTabUI.cpp
    src/StatsTabUI.cpp
    src/GraphTabUI.cpp
)

add_library(gedcomparser_lib STATIC ${LIB_SOURCES})

target_include_directories(gedcomparser_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(gedcomparser_lib
    PUBLIC
        Boost::headers
        ftxui::screen
        ftxui::dom
        ftxui::component
)

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE gedcomparser_lib)


enable_testing()
add_executable(gedcomparser_tests tests/test_parser.cpp)
target_link_libraries(gedcomparser_tests PRIVATE gedcomparser_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(gedcomparser_tests)
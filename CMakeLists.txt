cmake_minimum_required(VERSION 3.14)
project(Lab5_Routes LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем библиотеки, установленные через vcpkg
find_package(cpr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)

# Основное приложение
add_executable(route_finder 
    src/main.cpp 
    src/route_finder.cpp 
    src/http_client.cpp
    # city_resolver.h - это header-only, его не нужно добавлять в add_executable
)

# Указываем, где искать заголовочные файлы (route_finder.h, city_resolver.h)
target_include_directories(route_finder PRIVATE src)

# Линкуем библиотеки для основного приложения
# stdc++fs нужен для std::filesystem на старых версиях MinGW/GCC
target_link_libraries(route_finder PRIVATE 
    cpr::cpr 
    nlohmann_json::nlohmann_json 
    stdc++fs
)

# Тесты
enable_testing()

add_executable(unit_tests 
    tests/test_route_finder.cpp 
    src/route_finder.cpp
    # В тестах тоже нужен http_client.cpp, если он там используется
    src/http_client.cpp
)

target_include_directories(unit_tests PRIVATE src)

target_link_libraries(unit_tests PRIVATE 
    GTest::gmock_main 
    nlohmann_json::nlohmann_json 
    cpr::cpr
    stdc++fs
)

include(GoogleTest)
gtest_discover_tests(unit_tests)
cmake_minimum_required(VERSION 3.14)
project(Lab5_Routes LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем библиотеки, установленные через vcpkg
find_package(cpr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)

# --- ОСНОВНОЕ ПРИЛОЖЕНИЕ ---
add_executable(route_finder 
    src/main.cpp 
    src/route_finder.cpp 
    src/http_client.cpp
)

target_include_directories(route_finder PRIVATE src)

# Линкуем cpr, nlohmann_json и stdc++fs (для файловой системы)
target_link_libraries(route_finder PRIVATE 
    cpr::cpr 
    nlohmann_json::nlohmann_json
    stdc++fs
)

# --- ТЕСТЫ ---
enable_testing()

add_executable(unit_tests 
    tests/test_route_finder.cpp 
    src/route_finder.cpp
)

target_include_directories(unit_tests PRIVATE src)

# Для тестов тоже нужен stdc++fs, так как там используется LruCache с файлами
target_link_libraries(unit_tests PRIVATE 
    GTest::gmock_main 
    nlohmann_json::nlohmann_json 
    cpr::cpr
    stdc++fs
)

include(GoogleTest)
gtest_discover_tests(unit_tests)
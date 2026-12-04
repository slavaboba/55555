#include <iostream>
#include <string>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif
#include "route_finder.h"
#include "city_codes.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const char* envKey = std::getenv("YANDEX_API_KEY");
    if (!envKey) {
        std::cerr << "Error: Set YANDEX_API_KEY environment variable.\n";
        return 1;
    }

    RealHttpClient client;
    RouteFinder finder(&client, envKey);

    std::string from, to, date;
    std::cout << "=== Yandex Routes Finder ===\n";
    std::cout << "Type 'exit' to quit.\n";

    while (true) {
        std::cout << "\nFrom: ";
        std::getline(std::cin, from);
        if (from == "exit") break;
        
        std::cout << "To: ";
        std::getline(std::cin, to);
        
        std::cout << "Date (YYYY-MM-DD): ";
        std::getline(std::cin, date);

        // Translate city names to Yandex codes
        std::string fromCode = ResolveCityCode(from);
        std::string toCode = ResolveCityCode(to);

        if (!fromCode.empty() && fromCode[0] != 'c') {
            std::cout << "Warning: City '" << from << "' not found in dictionary.\n";
        }
        if (!toCode.empty() && toCode[0] != 'c') {
            std::cout << "Warning: City '" << to << "' not found in dictionary.\n";
        }

        finder.FindRoutes(fromCode, toCode, date);
    }
    return 0;
}
#include <iostream>
#include <string>
#include <cstdlib>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#include "route_finder.h"
#include "city_codes.h"
#include "city_updater.h" // <-- Подключаем наш обновлятор

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const char* envKey = std::getenv("YANDEX_API_KEY");
    if (!envKey) {
        std::cerr << "Error: Set YANDEX_API_KEY environment variable.\n";
        return 1;
    }

    // --- ПРОВЕРКА И ОБНОВЛЕНИЕ СПРАВОЧНИКА ---
    if (UpdateCitiesIfNeeded(envKey)) {
        std::cout << "\n[SYSTEM] City dictionary has been updated.\n";
        std::cout << "Please re-run 'cmake --build .' to compile the new codes, then restart the program.\n";
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 0; // Выходим, так как заголовочный файл изменился
    }

    // --- ДАЛЬШЕ ВАШ ОБЫЧНЫЙ КОД ---
    std::string date;
    if (argc > 1) {
        date = argv[1];
        std::cout << "Using date from command line: " << date << "\n";
    } else {
        std::cout << "Enter initial date (YYYY-MM-DD): ";
        std::getline(std::cin, date);
    }

    RealHttpClient client;
    RouteFinder finder(&client, envKey, 20);

    std::string from, to;
    std::cout << "=== Yandex Routes Finder ===\n";
    std::cout << "Type 'exit' to quit, or 'date' to change the date.\n";
    std::cout << "Current date: " << date << "\n";

    while (true) {
        std::cout << "\nFrom: ";
        std::getline(std::cin, from);
        
        if (from == "exit") break;
        
        if (from == "date") {
            std::cout << "Enter new date (YYYY-MM-DD): ";
            std::getline(std::cin, date);
            std::cout << "Date changed to: " << date << "\n";
            continue;
        }
        
        std::cout << "To: ";
        std::getline(std::cin, to);

        std::string fromCode = ResolveCityCode(from);
        std::string toCode = ResolveCityCode(to);

        if (fromCode.empty() || (fromCode[0] != 'c' && fromCode[0] != 's')) {
            std::cout << "Error: City '" << from << "' not found. Please check spelling.\n";
            continue;
        }
        if (toCode.empty() || (toCode[0] != 'c' && toCode[0] != 's')) {
            std::cout << "Error: City '" << to << "' not found. Please check spelling.\n";
            continue;
        }

        finder.FindRoutes(fromCode, toCode, date);
    }
    return 0;
}
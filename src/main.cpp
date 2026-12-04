#include <iostream>
#include <string>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif
#include "route_finder.h"
#include "city_codes.h" // <-- Подключаем сгенерированный файл

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const char* envKey = std::getenv("YANDEX_API_KEY");
    if (!envKey) {
        std::cerr << "Ошибка: Установите переменную окружения YANDEX_API_KEY\n";
        return 1;
    }

    RealHttpClient client;
    RouteFinder finder(&client, envKey);

    std::string from, to, date;
    std::cout << "=== Поиск маршрутов (Яндекс.Расписания) ===\n";
    std::cout << "Введите название города (например, Москва) или код (c213)\n";

    while (true) {
        std::cout << "\nОткуда: "; std::getline(std::cin, from);
        if (from == "exit") break;
        
        std::cout << "Куда: "; std::getline(std::cin, to);
        std::cout << "Дата (YYYY-MM-DD): "; std::getline(std::cin, date);

        // Переводим названия в коды
        std::string fromCode = ResolveCityCode(from);
        std::string toCode = ResolveCityCode(to);

        // Простая проверка (если код начинается с 'c', значит город найден или это ручной ввод кода)
        if (fromCode[0] != 'c') {
            std::cout << "Предупреждение: город '" << from << "' не найден. Попробуйте написать иначе (например, 'Санкт-Петербург').\n";
        }
        if (toCode[0] != 'c') {
            std::cout << "Предупреждение: город '" << to << "' не найден.\n";
        }

        finder.FindRoutes(fromCode, toCode, date);
    }
    return 0;
}
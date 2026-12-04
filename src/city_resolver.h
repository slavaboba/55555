#pragma once
#include <string>
#include <map>
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>
#include <algorithm>

class CityResolver {
private:
    std::map<std::string, std::string> cityMap;

    std::string ToLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return s;
    }

public:
    bool Load(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Ошибка: Не удалось открыть " << filename << "\n";
            std::cerr << "Убедитесь, что файл лежит в текущей папке.\n";
            return false;
        }

        std::cout << "Загрузка справочника городов (это может занять пару секунд)...\n";
        try {
            nlohmann::json j;
            file >> j;

            // Парсим структуру: страны -> регионы -> населенные пункты
            for (const auto& country : j["countries"]) {
                for (const auto& region : country["regions"]) {
                    for (const auto& settlement : region["settlements"]) {
                        std::string title = settlement["title"];
                        std::string code = settlement["codes"]["yandex_code"];
                        
                        if (!title.empty() && !code.empty()) {
                            cityMap[ToLower(title)] = code;
                        }
                    }
                }
            }
            std::cout << "Успешно загружено городов: " << cityMap.size() << "\n\n";
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Ошибка парсинга JSON: " << e.what() << "\n";
            return false;
        }
    }

    std::string Resolve(const std::string& input) {
        std::string lower = ToLower(input);
        if (cityMap.find(lower) != cityMap.end()) {
            return cityMap[lower];
        }
        // Если не нашли, возвращаем как есть (вдруг это уже код вроде c213)
        return input;
    }
};
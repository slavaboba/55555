#pragma once
#include <string>
#include <map>
#include <algorithm>
#include <vector> // Добавлено для GetAllCityCodes

inline std::map<std::string, std::string> GetCityMap() {
    return {
        // ... (ВСТАВЬТЕ СЮДА ВЕСЬ СПИСОК ГОРОДОВ ИЗ ПРЕДЫДУЩЕГО СООБЩЕНИЯ) ...
        {"москва", "c213"}, {"moscow", "c213"},
        {"санкт-петербург", "c2"}, {"спб", "c2"}, {"питер", "c2"},
        // ... и так далее до СНГ ...
        {"гродно", "c1115"}
    };
}

inline std::string ResolveCityCode(const std::string& input) {
    std::string lower = input;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    static const std::map<std::string, std::string> cityMap = GetCityMap();

    auto it = cityMap.find(lower);
    if (it != cityMap.end()) {
        return it->second;
    }
    return input;
}

// НОВАЯ ФУНКЦИЯ для получения всех кодов городов
inline std::vector<std::string> GetAllCityCodes() {
    std::vector<std::string> codes;
    static const std::map<std::string, std::string> cityMap = GetCityMap();
    for (const auto& pair : cityMap) {
        codes.push_back(pair.second);
    }
    std::sort(codes.begin(), codes.end());
    codes.erase(std::unique(codes.begin(), codes.end()), codes.end());
    return codes;
}
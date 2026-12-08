#include "city_updater.h"
#include "http_client.h"
#include <iostream>
#include <fstream>
#include <ctime>
#include <filesystem>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

bool UpdateCitiesIfNeeded(const std::string& apiKey, const std::string& markerFile) {
    bool needUpdate = false;

    // 1. Проверяем маркер времени
    if (!std::filesystem::exists(markerFile)) {
        needUpdate = true;
    } else {
        std::ifstream file(markerFile);
        long long lastUpdate = 0;
        if (file >> lastUpdate) {
            long long now = std::time(nullptr);
            // 30 дней в секундах = 30 * 24 * 60 * 60 = 2592000
            if (now - lastUpdate > 2592000) {
                needUpdate = true;
            }
        } else {
            needUpdate = true; // Файл битый
        }
    }

    if (!needUpdate) {
        return false; // Всё актуально
    }

    std::cout << "[SYSTEM] City dictionary is outdated. Updating from Yandex API...\n";

    // 2. Скачиваем данные
    RealHttpClient client;
    std::string url = "https://api.rasp.yandex-net.ru/v3.0/stations_list/";
    
    std::cout << "[SYSTEM] Downloading stations list (this may take a while)...\n";
    cpr::Response r = client.Get(url, {
        {"apikey", apiKey},
        {"format", "json"},
        {"lang", "ru_RU"}
    });

    if (r.status_code != 200) {
        std::cerr << "[SYSTEM] Failed to download cities: HTTP " << r.status_code << "\n";
        return false;
    }

    try {
        json j = json::parse(r.text);
        
        std::cout << "[SYSTEM] Parsing JSON and generating city_codes.h...\n";
        
        // Открываем файл для записи (он лежит в папке src)
        std::ofstream out("src/city_codes.h");
        if (!out.is_open()) {
            std::cerr << "[SYSTEM] Cannot open src/city_codes.h for writing!\n";
            return false;
        }

        out << "#pragma once\n";
        out << "#include <string>\n";
        out << "#include <map>\n";
        out << "#include <algorithm>\n";
        out << "#include <vector>\n\n";
        
        out << "inline std::map<std::string, std::string> GetCityMap() {\n";
        out << "    return {\n";

        int count = 0;
        // Проходим по структуре: Страна -> Регион -> Населенный пункт
        for (const auto& country : j["countries"]) {
            for (const auto& region : country["regions"]) {
                for (const auto& settlement : region["settlements"]) {
                    std::string title = settlement["title"];
                    std::string code = settlement["codes"]["yandex_code"];
                    
                    if (!title.empty() && !code.empty()) {
                        // Приводим к нижнему регистру
                        std::transform(title.begin(), title.end(), title.begin(), ::tolower);
                        // Экранируем кавычки
                        size_t pos = 0;
                        while ((pos = title.find('"', pos)) != std::string::npos) {
                            title.replace(pos, 1, "\\\"");
                            pos += 2;
                        }
                        out << "        {\"" << title << "\", \"" << code << "\"},\n";
                        count++;
                    }
                }
            }
        }

        out << "    };\n";
        out << "}\n\n";
        
        out << "inline std::string ResolveCityCode(const std::string& input) {\n";
        out << "    std::string lower = input;\n";
        out << "    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);\n\n";
        out << "    static const std::map<std::string, std::string> cityMap = GetCityMap();\n\n";
        out << "    auto it = cityMap.find(lower);\n";
        out << "    if (it != cityMap.end()) {\n";
        out << "        return it->second;\n";
        out << "    }\n";
        out << "    return input;\n";
        out << "}\n";

        out.close();

        // 3. Обновляем маркер времени
        std::ofstream marker(markerFile);
        if (marker.is_open()) {
            marker << std::time(nullptr);
            marker.close();
        }

        std::cout << "[SYSTEM] Successfully updated " << count << " cities in src/city_codes.h\n";
        return true;

    } catch (const std::exception& e) {
        std::cerr << "[SYSTEM] Error parsing JSON: " << e.what() << "\n";
        return false;
    }
}
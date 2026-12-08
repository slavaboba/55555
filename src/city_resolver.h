#pragma once
#include <string>
#include <map>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include "http_client.h"

class CityResolver {
private:
    std::map<std::string, std::string> cityMap;
    std::string apiKey;
    const std::string stationsFile = "stations.json";
    const std::string cacheFile = "cities_cache.json";
    const int updateIntervalDays = 30;

    std::string ToLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return s;
    }

    bool IsFileOld(const std::string& filename, int days) {
        if (!std::filesystem::exists(filename)) return true;
        auto now = std::filesystem::file_time_type::clock::now();
        auto fileTime = std::filesystem::last_write_time(filename);
        auto age = std::chrono::duration_cast<std::chrono::hours>(now - fileTime).count();
        return age >= (days * 24);
    }

    void DownloadStations(IHttpClient* client) {
        std::cout << "[CITY] Downloading stations list (this may take a minute)...\n";
        // Используем API Яндекс.Расписаний для скачивания справочника
        cpr::Response r = client->Get("https://api.rasp.yandex-net.ru/v3.0/stations_list/", {
            {"apikey", apiKey}, {"format", "json"}, {"lang", "ru_RU"}
        });

        if (r.status_code == 200) {
            std::ofstream out(stationsFile);
            out << r.text;
            std::cout << "[CITY] Stations list downloaded successfully.\n";
        } else {
            std::cerr << "[CITY] Failed to download stations: " << r.status_code << "\n";
        }
    }

    void ParseAndCacheStations() {
        std::ifstream file(stationsFile);
        if (!file.is_open()) return;

        try {
            nlohmann::json j;
            file >> j;
            nlohmann::json cacheJson = nlohmann::json::object();

            for (const auto& country : j["countries"]) {
                for (const auto& region : country["regions"]) {
                    for (const auto& settlement : region["settlements"]) {
                        std::string title = settlement["title"];
                        std::string code = settlement["codes"]["yandex_code"];
                        if (!title.empty() && !code.empty()) {
                            // Сохраняем в нижнем регистре для удобного поиска
                            cacheJson[ToLower(title)] = code;
                        }
                    }
                }
            }

            // Сохраняем компактный кэш
            std::ofstream out(cacheFile);
            out << cacheJson.dump();
            std::cout << "[CITY] Compact cache created.\n";
        } catch (const std::exception& e) {
            std::cerr << "[CITY] Parse error: " << e.what() << "\n";
        }
    }

public:
    CityResolver(IHttpClient* client, const std::string& key) : apiKey(key) {
        // 1. Проверяем, нужно ли обновлять справочник
        if (IsFileOld(cacheFile, updateIntervalDays)) {
            std::cout << "[CITY] City cache is old or missing. Updating...\n";
            
            // Скачиваем свежий stations.json, если его нет или он старый
            if (IsFileOld(stationsFile, updateIntervalDays)) {
                DownloadStations(client);
            }
            
            // Парсим и создаем компактный кэш
            ParseAndCacheStations();
        }

        // 2. Загружаем компактный кэш в память
        std::ifstream file(cacheFile);
        if (file.is_open()) {
            try {
                nlohmann::json j;
                file >> j;
                for (auto& [key, value] : j.items()) {
                    cityMap[key] = value;
                }
                std::cout << "[CITY] Loaded " << cityMap.size() << " cities from cache.\n";
            } catch (const std::exception& e) {
                std::cerr << "[CITY] Failed to load city cache: " << e.what() << "\n";
            }
        } else {
            std::cerr << "[CITY] Warning: No city cache available. Using fallback list.\n";
            // Fallback на случай полного отказа
            cityMap = {
                {"москва", "c213"}, {"moscow", "c213"},
                {"санкт-петербург", "c2"}, {"спб", "c2"},
                {"казань", "c43"}, {"екатеринбург", "c54"}
            };
        }
    }

    std::string Resolve(const std::string& input) {
        std::string lower = ToLower(input);
        if (cityMap.find(lower) != cityMap.end()) {
            return cityMap[lower];
        }
        return input; // Возвращаем как есть (вдруг это уже код)
    }
};
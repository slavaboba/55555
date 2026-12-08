#include "route_finder.h"
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// --- РЕАЛИЗАЦИЯ LRU КЭША (остается как в прошлом ответе) ---
// ... (вставьте сюда код LoadFromFile, SaveToFile, Get, Put из предыдущего ответа) ...

// --- ЛОГИКА ПОИСКА ---
RouteFinder::RouteFinder(IHttpClient* httpClient, const std::string& key, size_t cacheSize) 
    : client(httpClient), cache(cacheSize), apiKey(key) {
    cache.LoadFromFile();
}

std::string RouteFinder::GetSchedule(const std::string& from, const std::string& to, const std::string& date) {
    std::string cacheKey = from + "_" + to + "_" + date;
    auto cached = cache.Get(cacheKey);
    if (cached) {
        std::cout << "[CACHE HIT] " << from << " -> " << to << "\n";
        return *cached; 
    }

    std::cout << "[API REQ] " << from << " -> " << to << "\n";
    cpr::Response r = client->Get("https://api.rasp.yandex-net.ru/v3.0/search/", {
        {"apikey", apiKey}, {"from", from}, {"to", to}, {"date", date},
        {"format", "json"}, {"lang", "ru_RU"},
        {"transfers", "true"} 
    });

    if (r.status_code != 200) {
        throw std::runtime_error("HTTP Error: " + std::to_string(r.status_code));
    }

    cache.Put(cacheKey, r.text, 12); 
    return r.text;
}

void RouteFinder::FindRoutes(const std::string& from, const std::string& to, const std::string& date) {
    try {
        std::string jsonResponse = GetSchedule(from, to, date);
        json j = json::parse(jsonResponse);
        
        if (!j.contains("segments") || j["segments"].empty()) {
            std::cout << "\nNo routes found.\n";
            return;
        }

        std::cout << "\nFound routes:\n";
        int count = 0;
        for (const auto& seg : j["segments"]) {
            if (count >= 5) break;

            bool hasTransfer = seg.value("has_transfers", false);
            std::cout << " - " << seg["from"]["title"] << " -> " << seg["to"]["title"] << "\n";
            std::cout << "   Route: " << seg["thread"]["title"] << "\n";
            std::cout << "   Departure: " << seg["departure"] << " | Arrival: " << seg["arrival"] << "\n";
            if (hasTransfer) {
                std::cout << "   *** THIS ROUTE HAS A TRANSFER ***\n";
            }
            std::cout << "\n";
            count++;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }
}
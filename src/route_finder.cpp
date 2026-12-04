#include "route_finder.h"
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

std::optional<std::string> LruCache::Get(const std::string& key) {
    auto it = map.find(key);
    if (it == map.end()) return std::nullopt;
    if (std::chrono::steady_clock::now() > it->second.first.expiry) {
        lruList.erase(it->second.second);
        map.erase(it);
        return std::nullopt;
    }
    lruList.splice(lruList.begin(), lruList, it->second.second);
    return it->second.first.data;
}

void LruCache::Put(const std::string& key, const std::string& data, int ttlHours) {
    if (map.find(key) != map.end()) {
        lruList.erase(map[key].second);
        map.erase(key);
    } else if (map.size() >= maxSize) {
        auto lastKey = lruList.back();
        lruList.pop_back();
        map.erase(lastKey);
    }
    auto expiry = std::chrono::steady_clock::now() + std::chrono::hours(ttlHours);
    lruList.push_front(key);
    map[key] = { {data, expiry}, lruList.begin() };
}

RouteFinder::RouteFinder(IHttpClient* httpClient, const std::string& key, size_t cacheSize) 
    : client(httpClient), cache(cacheSize), apiKey(key) {}

std::string RouteFinder::GetSchedule(const std::string& from, const std::string& to, const std::string& date) {
    std::string cacheKey = from + "_" + to + "_" + date;
    auto cached = cache.Get(cacheKey);
    if (cached) {
        std::cout << "[CACHE HIT] " << from << " -> " << to << "\n";
        return *cached;
    }

    std::cout << "[API REQ] " << from << " -> " << to << "\n";
    cpr::Response r = client->Get("https://api.rasp.yandex-net.ru/v3.0/search/", {
        {"apikey", apiKey},
        {"from", from},
        {"to", to},
        {"date", date},
        {"format", "json"},
        {"lang", "ru_RU"}
    });

    if (r.status_code != 200) {
        throw std::runtime_error("HTTP Error: " + std::to_string(r.status_code) + " | " + r.error.message);
    }

    cache.Put(cacheKey, r.text, 12); 
    return r.text;
}

void RouteFinder::FindRoutes(const std::string& from, const std::string& to, const std::string& date) {
    bool foundAny = false;
    try {
        // 1. Прямые рейсы
        std::string directJson = GetSchedule(from, to, date);
        json j = json::parse(directJson);
        
        if (j.contains("segments") && !j["segments"].empty()) {
            std::cout << "\nFound direct routes (first 3):\n";
            int count = 0;
            for (const auto& seg : j["segments"]) {
                if (count >= 3) break;
                
                std::cout << " - " << seg["from"]["title"] << " -> " << seg["to"]["title"] << "\n";
                std::cout << "   Route: " << seg["thread"]["title"] << "\n";
                std::cout << "   Departure: " << seg["departure"] << " | Arrival: " << seg["arrival"] << "\n\n";
                count++;
                foundAny = true;
            }
        } else {
            std::cout << "\nNo direct routes found.\n";
        }

        // 2. Пересадки через Москву (c213) и СПб (c2)
        std::vector<std::string> hubs = {"c213", "c2"}; 
        
        for (const auto& hub : hubs) {
            if (hub == from || hub == to) continue;
            
            try {
                std::string leg1 = GetSchedule(from, hub, date);
                std::string leg2 = GetSchedule(hub, to, date);
                json j1 = json::parse(leg1);
                json j2 = json::parse(leg2);
                
                if (j1.contains("segments") && !j1["segments"].empty() &&
                    j2.contains("segments") && !j2["segments"].empty()) {
                    
                    auto seg1 = j1["segments"][0];
                    auto seg2 = j2["segments"][0];

                    std::string arr1 = seg1["arrival"];
                    std::string dep2 = seg2["departure"];

                    // ПРОВЕРКА ВРЕМЕНИ: второй рейс должен быть позже первого
                    if (dep2 > arr1) {
                        std::cout << "=== TRANSFER ROUTE FOUND ===\n";
                        std::cout << "1. " << seg1["from"]["title"] << " -> " << seg1["to"]["title"] << "\n";
                        std::cout << "   Route: " << seg1["thread"]["title"] << "\n";
                        std::cout << "   Departure: " << seg1["departure"] << " | Arrival: " << arr1 << "\n";
                        
                        std::cout << "2. " << seg2["from"]["title"] << " -> " << seg2["to"]["title"] << "\n";
                        std::cout << "   Route: " << seg2["thread"]["title"] << "\n";
                        std::cout << "   Departure: " << dep2 << " | Arrival: " << seg2["arrival"] << "\n";
                        std::cout << "============================\n\n";
                        foundAny = true;
                    }
                }
            } catch (const std::exception& e) {
                continue; // Игнорируем ошибки на промежуточных узлах
            }
        }
        
        if (!foundAny) {
            std::cout << "\nSorry, no routes found for this date.\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "Error searching routes: " << e.what() << "\n";
    }
}
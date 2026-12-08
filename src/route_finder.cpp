#include "route_finder.h"
#include "city_codes.h"
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// --- РЕАЛИЗАЦИЯ LRU КЭША ---

void LruCache::LoadFromFile() {
    // ВРЕМЕННО ОТКЛЮЧЕНО ДЛЯ ОТЛАДКИ, ЧТОБЫ ЗАГРУЖАТЬ СВЕЖИЕ ДАННЫЕ
    // if (!std::filesystem::exists(filename)) return;
    // ... (остальной код загрузки) ...
    std::cout << "[CACHE] Loading disabled for debug.\n";
}

void LruCache::SaveToFile() {
    // Оставляем без изменений, чтобы кэш сохранялся для будущих запусков
    std::ofstream file(filename);
    if (!file.is_open()) return;

    json j = json::object();
    auto now = std::chrono::steady_clock::now();

    for (const auto& pair : map) {
        const std::string& key = pair.first;
        const auto& entry = pair.second.first;
        
        auto diff = std::chrono::duration_cast<std::chrono::seconds>(entry.expiry - now).count();
        if (diff > 0) { 
            j[key] = {
                {"data", entry.data},
                {"ttl", diff}
            };
        }
    }

    file << j.dump(4); 
}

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
    
    SaveToFile();
}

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
        
        if (!j.contains("segments") || !j["segments"].is_array() || j["segments"].empty()) {
            std::cout << "\nNo routes found (including transfers).\n";
            return;
        }

        std::cout << "\nFound routes:\n";
        int count = 0;
        for (const auto& seg : j["segments"]) {
            if (count >= 5) break;

            bool hasTransfer = seg.value("has_transfers", false);

            // Достаем общую начальную и конечную точку
            std::string fromTitle = seg.contains("from") && seg["from"].contains("title") 
                                    ? seg["from"]["title"].get<std::string>() : "Unknown";
            std::string toTitle = seg.contains("to") && seg["to"].contains("title") 
                                  ? seg["to"]["title"].get<std::string>() : "Unknown";
            std::string depTime = seg.contains("departure") ? seg["departure"].get<std::string>() : "Unknown";
            std::string arrTime = seg.contains("arrival") ? seg["arrival"].get<std::string>() : "Unknown";

            if (hasTransfer) {
                std::cout << "\n*** TRANSFER ROUTE (" << fromTitle << " -> " << toTitle << ") ***\n";
                std::cout << "Total Departure: " << depTime << "\n";
                std::cout << "Total Arrival:   " << arrTime << "\n";

                if (seg.contains("details") && seg["details"].is_array()) {
                    for (const auto& leg : seg["details"]) {
                        // ЖЕСТКАЯ ПРОВЕРКА: Должны быть и города, и название рейса
                        bool hasFrom = leg.contains("from") && leg["from"].contains("title");
                        bool hasTo = leg.contains("to") && leg["to"].contains("title");
                        bool hasThread = leg.contains("thread") && leg["thread"].contains("title");

                        if (hasFrom && hasTo && hasThread) {
                            std::string legFrom = leg["from"]["title"].get<std::string>();
                            std::string legTo = leg["to"]["title"].get<std::string>();
                            std::string legThread = leg["thread"]["title"].get<std::string>();
                            
                            std::cout << "  -> " << legFrom << " -> " << legTo << " (Route: " << legThread << ")\n";
                        }
                        // Если чего-то нет — просто не выводим этот сегмент
                    }
                } else {
                    std::cout << "  (No detailed legs found)\n";
                }
                std::cout << "==============================\n";
            } else {
                std::string threadTitle = seg.contains("thread") && seg["thread"].contains("title") 
                                          ? seg["thread"]["title"].get<std::string>() : "Unknown";

                std::cout << " - " << fromTitle << " -> " << toTitle << "\n";
                std::cout << "   Route: " << threadTitle << "\n";
                std::cout << "   Departure: " << depTime << " | Arrival: " << arrTime << "\n";
            }
            
            std::cout << "\n";
            count++;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error parsing API response: " << e.what() << "\n";
    }
}
#include "route_finder.h"
#include "city_codes.h"
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// --- РЕАЛИЗАЦИЯ LRU КЭША ---

void LruCache::LoadFromFile() {
    if (!std::filesystem::exists(filename)) {
        return; 
    }

    // Проверка возраста файла (24 часа)
    auto now_fs = std::filesystem::file_time_type::clock::now();
    auto file_time = std::filesystem::last_write_time(filename);
    auto age = std::chrono::duration_cast<std::chrono::hours>(now_fs - file_time).count();

    if (age >= 24) {
        std::cout << "[CACHE] File is older than 24 hours. Clearing cache...\n";
        std::filesystem::remove(filename);
        return;
    }

    std::ifstream file(filename);
    if (!file.is_open()) return; 

    try {
        json j;
        file >> j;
        
        auto now = std::chrono::steady_clock::now();
        
        for (auto it = j.rbegin(); it != j.rend(); ++it) {
            std::string key = it.key();
            std::string data = (*it)["data"];
            long long ttl_seconds = (*it)["ttl"];
            
            auto expiry = now + std::chrono::seconds(ttl_seconds);
            
            if (ttl_seconds > 0) {
                lruList.push_front(key);
                map[key] = { {data, expiry}, lruList.begin() };
            }
        }
        std::cout << "[CACHE] Loaded " << map.size() << " entries from " << filename << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[CACHE] Failed to load cache: " << e.what() << "\n";
    }
}

void LruCache::SaveToFile() {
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
        
        if (!j.contains("segments") || j["segments"].empty()) {
            std::cout << "\nNo routes found (including transfers).\n";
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
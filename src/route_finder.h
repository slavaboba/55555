#pragma once
#include <string>
#include <vector>
#include <list>
#include <unordered_map>
#include <chrono>
#include <optional>
#include <memory>
#include <filesystem>
#include "http_client.h"

struct CacheEntry {
    std::string data;
    std::chrono::steady_clock::time_point expiry;
};

class LruCache {
    size_t maxSize;
    std::list<std::string> lruList;
    std::unordered_map<std::string, std::pair<CacheEntry, std::list<std::string>::iterator>> map;
    std::string filename;

public:
    LruCache(size_t size, const std::string& file = "cache.json") : maxSize(size), filename(file) {}
    
    std::optional<std::string> Get(const std::string& key);
    void Put(const std::string& key, const std::string& data, int ttlHours = 24);
    
    void LoadFromFile();
    void SaveToFile();
};

class RouteFinder {
    IHttpClient* client;
    LruCache cache;
    std::string apiKey;
    
    std::string GetSchedule(const std::string& from, const std::string& to, const std::string& date);
    
public:
    RouteFinder(IHttpClient* httpClient, const std::string& key, size_t cacheSize = 20); // Ограничение 20
    void FindRoutes(const std::string& from, const std::string& to, const std::string& date);
};
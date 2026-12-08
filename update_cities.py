import urllib.request
import json
import os

# ВАШ КЛЮЧ
API_KEY = "ffd2eafa-1205-419a-8cf1-3df3aa0cc273"
URL = f"https://api.rasp.yandex-net.ru/v3.0/stations_list/?apikey={API_KEY}&format=json&lang=ru_RU"

print("Скачиваем данные с Яндекса (может занять 1-2 минуты)...")
try:
    # Добавляем User-Agent, чтобы Яндекс не блокировал запрос
    req = urllib.request.Request(URL, headers={'User-Agent': 'Mozilla/5.0'})
    response = urllib.request.urlopen(req)
    data = json.loads(response.read().decode('utf-8'))
    print("Данные успешно скачаны!")
except Exception as e:
    print(f"Ошибка скачивания: {e}")
    print("Попробуйте позже или используйте VPN.")
    exit(1)

cities = {}

# Парсим структуру: Страна -> Регион -> Населенный пункт
for country in data.get("countries", []):
    for region in country.get("regions", []):
        for settlement in region.get("settlements", []):
            title = settlement.get("title", "")
            code = settlement.get("codes", {}).get("yandex_code", "")
            
            if title and code:
                # Приводим к нижнему регистру для удобного поиска
                cities[title.lower()] = code

print(f"Найдено городов: {len(cities)}. Генерируем city_codes.h...")

# Записываем в C++ заголовочный файл
with open("src/city_codes.h", "w", encoding="utf-8") as f:
    f.write("#pragma once\n")
    f.write("#include <string>\n")
    f.write("#include <map>\n")
    f.write("#include <algorithm>\n")
    f.write("#include <vector>\n\n")
    
    f.write("inline std::map<std::string, std::string> GetCityMap() {\n")
    f.write("    return {\n")
    
    for title, code in cities.items():
        # Экранируем кавычки, если они есть в названии
        safe_title = title.replace('"', '\\"')
        f.write(f'        {{"{safe_title}", "{code}"}},\n')
        
    f.write("    };\n")
    f.write("}\n\n")
    
    f.write("inline std::string ResolveCityCode(const std::string& input) {\n")
    f.write("    std::string lower = input;\n")
    f.write("    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);\n\n")
    f.write("    static const std::map<std::string, std::string> cityMap = GetCityMap();\n\n")
    f.write("    auto it = cityMap.find(lower);\n")
    f.write("    if (it != cityMap.end()) {\n")
    f.write("        return it->second;\n")
    f.write("    }\n")
    f.write("    return input;\n")
    f.write("}\n")

print("Готово! Файл src/city_codes.h обновлен.")
import urllib.request
import json

# Ваша ссылка (ключ уже вставлен)
url = "https://api.rasp.yandex-net.ru/v3.0/stations_list/?apikey=ffd2eafa-1205-419a-8cf1-3df3aa0cc273&format=json&lang=ru_RU"

print("Скачиваем данные с Яндекса (это может занять минуту)...")
try:
    response = urllib.request.urlopen(url)
    data = json.loads(response.read().decode('utf-8'))
    print("Данные успешно скачаны и прочитаны!")
except Exception as e:
    print(f"Ошибка при скачивании: {e}")
    print("Попробуйте запустить скрипт с VPN или подождите немного.")
    exit(1)

# Открываем файл для записи C++ кода
with open("src/city_codes.h", "w", encoding="utf-8") as f:
    f.write("#pragma once\n")
    f.write("#include <string>\n")
    f.write("#include <map>\n")
    f.write("#include <algorithm>\n\n")
    
    f.write("inline std::string ResolveCityCode(const std::string& input) {\n")
    f.write("    std::string lower = input;\n")
    f.write("    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);\n\n")
    
    f.write("    static const std::map<std::string, std::string> cityMap = {\n")
    
    count = 0
    # Проходим по структуре JSON: страны -> регионы -> города
    for country in data.get("countries", []):
        for region in country.get("regions", []):
            for settlement in region.get("settlements", []):
                title = settlement.get("title", "")
                code = settlement.get("codes", {}).get("yandex_code", "")
                
                if title and code:
                    # Экранируем кавычки, если они есть в названии
                    safe_title = title.replace('"', '\\"')
                    f.write(f'        {{"{safe_title.lower()}", "{code}"}},\n')
                    count += 1
                    
    f.write("    };\n\n")
    f.write("    auto it = cityMap.find(lower);\n")
    f.write("    if (it != cityMap.end()) {\n")
    f.write("        return it->second;\n")
    f.write("    }\n")
    f.write("    return input;\n")
    f.write("}\n")

print(f"Готово! Сгенерировано {count} городов в файле src/city_codes.h")
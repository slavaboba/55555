import json

print("Читаем stations.json...")
try:
    with open("stations.json", "r", encoding="utf-8") as f:
        data = json.load(f)
except Exception as e:
    print(f"Ошибка при чтении stations.json: {e}")
    print("Возможно, файл скачался не до конца. Попробуйте скачать его заново.")
    exit(1)

print("Извлекаем города...")
cities = {}
for country in data.get("countries", []):
    for region in country.get("regions", []):
        for settlement in region.get("settlements", []):
            title = settlement.get("title", "")
            code = settlement.get("codes", {}).get("yandex_code", "")
            if title and code:
                # Сохраняем в нижнем регистре для удобного поиска
                cities[title.lower()] = code

print(f"Найдено {len(cities)} городов. Генерируем C++ код...")

# Записываем в компактный заголовочный файл
with open("src/city_codes.h", "w", encoding="utf-8") as f:
    f.write("#pragma once\n")
    f.write("#include <string>\n")
    f.write("#include <map>\n")
    f.write("#include <algorithm>\n\n")
    
    f.write("inline std::string ResolveCityCode(const std::string& input) {\n")
    f.write("    std::string lower = input;\n")
    f.write("    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);\n\n")
    
    f.write("    static const std::map<std::string, std::string> cityMap = {\n")
    
    for title, code in cities.items():
        # Экранируем кавычки, если они есть в названии
        safe_title = title.replace('"', '\\"')
        f.write(f'        {{"{safe_title}", "{code}"}},\n')
        
    f.write("    };\n\n")
    f.write("    auto it = cityMap.find(lower);\n")
    f.write("    if (it != cityMap.end()) {\n")
    f.write("        return it->second;\n")
    f.write("    }\n")
    f.write("    return input;\n")
    f.write("}\n")

print("Готово! Файл src/city_codes.h успешно создан.")
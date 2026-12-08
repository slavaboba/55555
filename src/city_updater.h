#pragma once
#include <string>

// Функция для проверки и обновления справочника городов
// Возвращает true, если справочник был обновлен (требуется перезапуск)
bool UpdateCitiesIfNeeded(const std::string& apiKey, const std::string& markerFile = "cities_last_update.txt");

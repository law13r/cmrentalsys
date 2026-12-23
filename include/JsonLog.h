#pragma once
#include <string>
#include <string_view>

// Лог действий в формате JSON: файл содержит массив объектов, по одной записи на строку
class JsonLog {
    std::string filePath;

    static std::string escape(std::string_view text);

public:
    explicit JsonLog(std::string path);

    // Добавляет запись в конец массива. FileException, если файл не читается или не записывается
    void write(std::string_view time, std::string_view user, std::string_view action,
               std::string_view details) const;
};

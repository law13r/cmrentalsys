#pragma once
#include "RentalException.h"
#include <filesystem>
#include <string>
#include <vector>

// Построчная работа с текстовыми файлами данных.
// Ничего не знает о предметной области: только строки и файлы.
class FileStorage {
    static void warn(const std::string& file, std::size_t lineNo, const std::string& message);

public:
    // Читает все строки файла. Если файла нет (первый запуск) — возвращает пустой список.
    // Бросает FileException при ошибках ввода-вывода.
    static std::vector<std::string> readLines(const std::filesystem::path& path);

    // Безопасная запись: сначала во временный файл, затем замена основного.
    // При сбое старое содержимое файла не теряется. Бросает FileException.
    static void writeLines(const std::filesystem::path& path, const std::vector<std::string>& lines);

    // Дописывает строку в конец файла (создаёт его при необходимости). Бросает FileException.
    static void appendLine(const std::filesystem::path& path, const std::string& line);

    // Передаёт каждую непустую строку обработчику. Если обработчик бросает RentalException
    // (повреждённая запись), строка пропускается с предупреждением в std::cerr.
    template <typename Handler>
    static void loadRecords(const std::filesystem::path& path, Handler&& handler) {
        const auto lines = readLines(path);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (lines[i].empty()) continue;
            try {
                handler(lines[i]);
            } catch (const RentalException& e) {
                warn(path.string(), i + 1, e.what());
            }
        }
    }
};

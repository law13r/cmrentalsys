#include "FileStorage.h"
#include "FileException.h"
#include "RentalException.h"
#include <format>
#include <fstream>
#include <iostream>
#include <system_error>

void FileStorage::warn(const std::string& file, std::size_t lineNo, const std::string& message) {
    std::cerr << "Предупреждение: " << file << ", строка " << lineNo << ": "
              << message << " (строка пропущена)\n";
}

std::vector<std::string> FileStorage::readLines(const std::filesystem::path& path) {
    std::vector<std::string> lines;

    std::error_code ec;
    const bool exists = std::filesystem::exists(path, ec);
    if (ec) throw FileException(std::format("Не удалось проверить файл: {} ({})", path.string(), ec.message()));
    if (!exists) return lines;

    std::ifstream in(path);
    if (!in) throw FileException(std::format("Не удалось открыть файл для чтения: {}", path.string()));

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // файлы, правленные в Windows
        lines.push_back(line);
    }
    if (in.bad()) throw FileException(std::format("Ошибка чтения файла: {}", path.string()));
    return lines;
}

void FileStorage::writeLines(const std::filesystem::path& path, const std::vector<std::string>& lines) {
    std::filesystem::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) throw FileException(std::format("Не удалось открыть файл для записи: {}", tmp.string()));
        for (const auto& l : lines) out << l << '\n';
        out.flush();
        if (!out) throw FileException(std::format("Ошибка записи в файл: {}", tmp.string()));
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    if (ec) {
        const std::string reason = ec.message();
        std::filesystem::remove(tmp, ec);
        throw FileException(std::format("Не удалось сохранить файл {} ({})", path.string(), reason));
    }
}

void FileStorage::loadRecords(const std::filesystem::path& path,
                              const std::function<void(const std::string&)>& handler) {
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

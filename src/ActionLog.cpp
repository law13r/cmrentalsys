#include "ActionLog.h"
#include "FileStorage.h"
#include "RentalException.h"
#include <filesystem>
#include <format>
#include <iostream>
#include <utility>

ActionLog::ActionLog(std::string path, const Clock& systemClock)
    : filePath(std::move(path)), clock(systemClock),
      json(std::filesystem::path(filePath).replace_filename("log.json").string()) {}

void ActionLog::record(std::string_view actor, std::string_view action, std::string_view details) const {
    const std::string time = clock.timestamp();
    try {
        FileStorage::appendLine(filePath, std::format("{}|{}|{}|{}", time, actor, action, details));
    } catch (const RentalException& e) {
        std::cerr << "Предупреждение: действие не записано в журнал: " << e.what() << "\n";
    }
    try {
        json.write(time, actor, action, details);
    } catch (const RentalException& e) {
        std::cerr << "Предупреждение: действие не записано в log.json: " << e.what() << "\n";
    }
}

std::vector<std::string> ActionLog::entries() const {
    std::vector<std::string> result;
    for (auto& line : FileStorage::readLines(filePath))
        if (!line.empty()) result.push_back(std::move(line));
    return result;
}

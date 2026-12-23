#include "JsonLog.h"
#include "FileException.h"
#include "FileStorage.h"
#include <filesystem>
#include <format>
#include <system_error>
#include <utility>

JsonLog::JsonLog(std::string path) : filePath(std::move(path)) {}

std::string JsonLog::escape(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (const char ch : text) {
        const auto code = static_cast<unsigned char>(ch);
        if (ch == '"' || ch == '\\') {
            result += '\\';
            result += ch;
        } else if (code < 0x20) {
            result += std::format("\\u{:04x}", static_cast<unsigned>(code));
        } else {
            result += ch; // байты UTF-8 (русские буквы) записываются как есть
        }
    }
    return result;
}

void JsonLog::write(std::string_view time, std::string_view user, std::string_view action,
                    std::string_view details) const {
    auto lines = FileStorage::readLines(filePath);
    if (!lines.empty() && (lines.front() != "[" || lines.back() != "]")) {
        // файл повреждён или изменён вручную: сохраняем его копию и начинаем новый
        std::error_code ec;
        std::filesystem::rename(filePath, filePath + ".bak", ec);
        if (ec) throw FileException("Не удалось сохранить копию повреждённого лога: " + ec.message());
        lines.clear();
    }
    if (lines.empty()) lines = {"[", "]"};

    lines.pop_back(); // закрывающая скобка
    if (lines.size() > 1) lines.back() += ',';
    lines.push_back(std::format(R"(  {{"time": "{}", "user": "{}", "action": "{}", "details": "{}"}})",
                                escape(time), escape(user), escape(action), escape(details)));
    lines.emplace_back("]");
    FileStorage::writeLines(filePath, lines);
}

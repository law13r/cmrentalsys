#include "Console.h"
#include "DataFormatException.h"
#include "InputClosedException.h"
#include "Parsing.h"
#include <algorithm>

Console::Console(std::istream& in, std::ostream& out, std::ostream& err)
    : input(in), output(out), errors(err) {}

std::optional<int> Console::tryParseInt(const std::string& s) {
    try {
        return parseInt(s, "ввод");
    } catch (const DataFormatException&) {
        return std::nullopt; // некорректный ввод — вызывающий запросит повторно
    }
}

std::optional<double> Console::tryParseDouble(const std::string& s) {
    try {
        return parseDouble(s, "ввод");
    } catch (const DataFormatException&) {
        return std::nullopt;
    }
}

std::string Console::readLine(const std::string& prompt) {
    std::string s;
    output << prompt;
    if (!std::getline(input, s)) throw InputClosedException("Поток ввода закрыт");
    if (!s.empty() && s.back() == '\r') s.pop_back();
    std::ranges::replace(s, '|', '/');
    return s;
}

int Console::readInt(const std::string& prompt, int minV, int maxV) {
    while (true) {
        if (const auto v = tryParseInt(readLine(prompt)); v && *v >= minV && *v <= maxV) return *v;
        output << "Введите целое число от " << minV << " до " << maxV << ".\n";
    }
}

double Console::readDouble(const std::string& prompt, double minV) {
    while (true) {
        if (const auto v = tryParseDouble(readLine(prompt)); v && *v >= minV) return *v;
        output << "Введите число не меньше " << minV << ".\n";
    }
}

Date Console::readDate(const std::string& prompt, const Date& defaultValue) {
    while (true) {
        const std::string s = readLine(prompt);
        if (s.empty()) return defaultValue;
        if (const auto d = Date::tryParse(s)) return *d;
        output << "Введите дату в формате ГГГГ-ММ-ДД или ДД.ММ.ГГГГ (Enter - по умолчанию).\n";
    }
}

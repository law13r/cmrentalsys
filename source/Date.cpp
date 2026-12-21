#include "Date.h"
#include "DataFormatException.h"
#include <algorithm>
#include <charconv>
#include <format>

namespace {

std::optional<int> digits(std::string_view s) {
    if (s.empty() || !std::ranges::all_of(s, [](char c) { return c >= '0' && c <= '9'; })) return std::nullopt;
    int v = 0;
    const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || ptr != s.data() + s.size()) return std::nullopt;
    return v;
}

} // namespace

std::optional<Date> Date::tryParse(std::string_view text) {
    if (text.size() != 10) return std::nullopt;

    std::string_view y;
    std::string_view m;
    std::string_view d;
    if (text[4] == '-' && text[7] == '-') {         // ГГГГ-ММ-ДД
        y = text.substr(0, 4);
        m = text.substr(5, 2);
        d = text.substr(8, 2);
    } else if (text[2] == '.' && text[5] == '.') {  // ДД.ММ.ГГГГ
        d = text.substr(0, 2);
        m = text.substr(3, 2);
        y = text.substr(6, 4);
    } else {
        return std::nullopt;
    }

    const auto year = digits(y);
    const auto month = digits(m);
    const auto day = digits(d);
    if (!year.has_value() || !month.has_value() || !day.has_value() || *year < 2000) return std::nullopt;

    const std::chrono::year_month_day ymd{std::chrono::year{*year},
                                          std::chrono::month{static_cast<unsigned>(*month)},
                                          std::chrono::day{static_cast<unsigned>(*day)}};
    if (!ymd.ok()) return std::nullopt;
    return Date(std::chrono::sys_days{ymd});
}

Date Date::parse(std::string_view text) {
    if (const auto d = tryParse(text)) return *d;
    throw DataFormatException("Некорректная дата: '" + std::string(text) + "'");
}

std::string Date::toString() const {
    const std::chrono::year_month_day ymd{value};
    return std::format("{:04}-{:02}-{:02}", static_cast<int>(ymd.year()),
                       static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));
}

int Date::isoWeekday() const {
    return static_cast<int>(std::chrono::weekday{value}.iso_encoding());
}

int Date::dayOfMonth() const {
    return static_cast<int>(static_cast<unsigned>(std::chrono::year_month_day{value}.day()));
}

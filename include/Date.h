#pragma once
#include <chrono>
#include <compare>
#include <optional>
#include <string>
#include <string_view>

// Календарная дата без времени. Хранится как число дней, поэтому сравнение и сдвиг на N суток тривиальны.
class Date {
    std::chrono::sys_days value{};

    explicit Date(std::chrono::sys_days days) : value(days) {}

public:
    Date() = default; // 1970-01-01; нужна лишь для контейнеров, осмысленные даты создаются фабриками

    static Date fromSysDays(std::chrono::sys_days days) { return Date(days); }

    // Принимает «ГГГГ-ММ-ДД» и «ДД.ММ.ГГГГ», годы 2000–2999; nullopt, если даты не существует
    static std::optional<Date> tryParse(std::string_view text);
    // То же, но бросает DataFormatException
    static Date parse(std::string_view text);

    std::string toString() const; // всегда ГГГГ-ММ-ДД

    Date plusDays(int days) const { return Date(value + std::chrono::days{days}); }
    int daysUntil(const Date& other) const { return static_cast<int>((other.value - value).count()); }
    int isoWeekday() const; // 1 — понедельник ... 7 — воскресенье
    int dayOfMonth() const;

    auto operator<=>(const Date&) const = default;
};

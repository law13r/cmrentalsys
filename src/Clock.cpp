#include "Clock.h"
#include "RentalException.h"
#include <chrono>
#include <format>
#include <stdexcept>

Date Clock::today() const {
    try {
        const std::chrono::zoned_time local{std::chrono::current_zone(), std::chrono::system_clock::now()};
        const auto localDay = std::chrono::floor<std::chrono::days>(local.get_local_time());
        return Date::fromSysDays(std::chrono::sys_days{localDay.time_since_epoch()});
    } catch (const std::runtime_error&) {
        throw RentalException("Не удалось получить текущую дату");
    }
}

std::string Clock::timestamp() const {
    try {
        const std::chrono::zoned_time local{std::chrono::current_zone(), std::chrono::system_clock::now()};
        const auto seconds = std::chrono::floor<std::chrono::seconds>(local.get_local_time());
        return std::format("{:%Y-%m-%d %H:%M:%S}", seconds);
    } catch (const std::runtime_error&) {
        throw RentalException("Не удалось получить текущее время");
    }
}

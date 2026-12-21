#include "Equipment.h"
#include <format>
#include <sstream>

std::vector<std::string> splitString(const std::string& s, char delim) {
    std::vector<std::string> parts;
    std::string token;
    std::istringstream stream(s);
    while (std::getline(stream, token, delim)) parts.push_back(token);
    return parts;
}

std::string numToString(double value) {
    std::ostringstream os;
    os << value;
    return os.str();
}

// ======================= Equipment =======================
Equipment::Equipment(int equipmentId, const std::string& equipmentName, double rate, bool availability)
    : id(equipmentId), name(equipmentName), dailyRate(rate), available(availability) {
    if (id <= 0) throw ValidationException("ID техники должен быть положительным");
    requireNotEmpty(name, "название");
    requirePositive(dailyRate, "тариф");
}

double Equipment::calculateCost(int days) const {
    requireValidDays(days);
    return dailyRate * days;
}

void Equipment::print(std::ostream& os) const {
    // оба слова по 8 символов, поэтому отступ вокруг статуса задан вручную
    os << std::format("{:<4}{:<15}{:<22}{:>9.2f}/сут    {}  {}\n",
                      id, getType(), name, dailyRate, available ? "свободна" : "в аренде", getSpecs());
}

// Формат: Тип|id|название|тариф|доступность|доп.поля...
std::string Equipment::serialize() const {
    std::ostringstream os;
    os << getType() << '|' << id << '|' << name << '|' << dailyRate << '|'
       << (available ? 1 : 0) << '|' << serializeExtras();
    return os.str();
}

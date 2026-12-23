#include "ConcretePump.h"

ConcretePump::ConcretePump(int equipmentId, const std::string& equipmentName, double rate, double boom, double output,
                           bool availability)
    : Equipment(equipmentId, equipmentName, rate, availability), boomLength(boom), outputPerHour(output) {
    requirePositive(boomLength, "длина стрелы");
    requirePositive(outputPerHour, "производительность");
}

std::string ConcretePump::getSpecs() const {
    return "стрела " + numToString(boomLength) + " м, " + numToString(outputPerHour) + " м3/ч";
}

double ConcretePump::calculateCost(int days) const {
    requireValidDays(days);
    const double deliveryFee = 150.0;
    return getDailyRate() * days * 1.10 + deliveryFee;
}

std::string ConcretePump::serializeExtras() const {
    return numToString(boomLength) + "|" + numToString(outputPerHour);
}

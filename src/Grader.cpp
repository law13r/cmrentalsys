#include "Grader.h"
#include <format>

Grader::Grader(int equipmentId, const std::string& equipmentName, double rate, double blade, int power,
               bool availability)
    : Equipment(equipmentId, equipmentName, rate, availability), bladeLength(blade), enginePower(power) {
    requirePositive(bladeLength, "длина отвала");
    requirePositive(enginePower, "мощность");
}

std::string Grader::getSpecs() const {
    return std::format("отвал {} м, {} л.с.", numToString(bladeLength), enginePower);
}

double Grader::calculateCost(int days) const {
    requireValidDays(days);
    double cost = getDailyRate() * days;
    if (days >= 10) cost *= 0.92;
    return cost;
}

std::string Grader::serializeExtras() const {
    return std::format("{}|{}", numToString(bladeLength), enginePower);
}

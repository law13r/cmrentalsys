#include "Bulldozer.h"
#include <format>

Bulldozer::Bulldozer(int equipmentId, const std::string& equipmentName, double rate, double width, int power,
                     bool availability)
    : Equipment(equipmentId, equipmentName, rate, availability), bladeWidth(width), enginePower(power) {
    requirePositive(bladeWidth, "ширина отвала");
    requirePositive(enginePower, "мощность");
}

std::string Bulldozer::getSpecs() const {
    return std::format("отвал {} м, {} л.с.", numToString(bladeWidth), enginePower);
}

double Bulldozer::calculateCost(int days) const {
    requireValidDays(days);
    double cost = getDailyRate() * days;
    if (days >= 14) cost *= 0.85;
    else if (days >= 5) cost *= 0.95;
    return cost;
}

std::string Bulldozer::serializeExtras() const {
    return std::format("{}|{}", numToString(bladeWidth), enginePower);
}

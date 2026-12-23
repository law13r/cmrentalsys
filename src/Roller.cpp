#include "Roller.h"
#include <algorithm>

Roller::Roller(int equipmentId, const std::string& equipmentName, double rate, double weight, double width,
               bool availability)
    : Equipment(equipmentId, equipmentName, rate, availability), operatingWeight(weight), drumWidth(width) {
    requirePositive(operatingWeight, "рабочая масса");
    requirePositive(drumWidth, "ширина вальца");
}

std::string Roller::getSpecs() const {
    return numToString(operatingWeight) + " т, валец " + numToString(drumWidth) + " м";
}

double Roller::calculateCost(int days) const {
    requireValidDays(days);
    const int minimumDays = 2;
    return getDailyRate() * std::max(days, minimumDays);
}

std::string Roller::serializeExtras() const {
    return numToString(operatingWeight) + "|" + numToString(drumWidth);
}

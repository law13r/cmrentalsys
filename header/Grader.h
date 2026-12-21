#pragma once
#include "Equipment.h"

// Автогрейдер: скидка 8% от 10 суток
class Grader : public Equipment {
    double bladeLength; // длина отвала, м
    int enginePower;    // мощность двигателя, л.с.

public:
    Grader(int equipmentId, const std::string& equipmentName, double rate, double blade, int power,
           bool availability = true);

    std::string getType() const override { return "Grader"; }
    std::string getSpecs() const override;
    double calculateCost(int days) const override;
    std::string serializeExtras() const override;
};

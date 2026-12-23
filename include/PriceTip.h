#pragma once

// Подсказка «на этот срок выйдет дешевле»
struct PriceTip {
    int days;         // предлагаемый срок
    double cost;      // стоимость на этот срок
    double baseCost;  // стоимость запрошенного срока

    double saving() const { return baseCost - cost; }
};

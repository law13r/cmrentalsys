#pragma once
#include <map>

// Итоги за период
struct RevenueSummary {
    double revenue = 0.0;            // аренды, которые уже начались
    int rentals = 0;
    double expected = 0.0;           // брони с датой начала в будущем
    int bookings = 0;
    std::map<int, double> byEquipment; // ID техники -> выручка
    std::map<int, int> countByEquipment;
};

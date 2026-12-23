#pragma once
#include "Date.h"

// Период, когда техника занята заказом. Конец не включается: в день `to` техника уже свободна.
struct BusyPeriod {
    Date from;
    Date to;
    int orderId;
    bool overdue; // срок аренды вышел, а техника ещё не возвращена
};

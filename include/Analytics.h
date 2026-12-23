#pragma once
#include "Clock.h"
#include "Date.h"
#include "OrderRepository.h"
#include "RevenueSummary.h"

// Аналитика предпринимателя. Только читает заказы.
class Analytics {
    const OrderRepository& orders;
    const Clock& clock;

public:
    Analytics(const OrderRepository& orderRepository, const Clock& systemClock);

    // Заказ относится к периоду по дате начала аренды; обе границы включаются.
    // ValidationException, если начало периода позже конца
    RevenueSummary summarize(const Date& from, const Date& to) const;
};

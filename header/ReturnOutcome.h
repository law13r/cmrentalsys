#pragma once

// Чем закончилась операция «вернуть»
enum class ReturnOutcome {
    Returned,         // техника была у клиента и возвращена
    BookingCancelled  // аренда ещё не началась: отменена бронь
};

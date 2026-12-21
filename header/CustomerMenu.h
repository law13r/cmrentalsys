#pragma once
#include "AuthService.h"
#include "BookingWizard.h"
#include "Clock.h"
#include "Console.h"
#include "RentalService.h"
#include "Reports.h"

// Меню клиента: каталог, аренда и бронь, календарь занятости, свои заказы, возврат или отмена брони
class CustomerMenu {
    Console& console;
    AuthService& auth;
    RentalService& rental;
    BookingWizard& bookingWizard;
    const Reports& reports;
    const Clock& clock;

    void returnEquipment();

public:
    CustomerMenu(Console& consoleIO, AuthService& authService, RentalService& rentalService,
                 BookingWizard& wizard, const Reports& reportPrinter, const Clock& systemClock);

    void show();
};

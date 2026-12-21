#pragma once
#include "AuthService.h"
#include "CatalogService.h"
#include "Clock.h"
#include "Console.h"
#include "Reports.h"

// Меню администратора: каталог, добавление и удаление техники, все заказы, список клиентов, календарь занятости
class AdminMenu {
    Console& console;
    AuthService& auth;
    CatalogService& catalog;
    const Reports& reports;
    const Clock& clock;

    void addEquipment();
    void removeEquipment();

public:
    AdminMenu(Console& consoleIO, AuthService& authService, CatalogService& catalogService,
              const Reports& reportPrinter, const Clock& systemClock);

    void show();
};

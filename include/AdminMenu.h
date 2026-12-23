#pragma once
#include "ActionLog.h"
#include "AuthService.h"
#include "CatalogService.h"
#include "Clock.h"
#include "Console.h"
#include "Reports.h"

// Меню администратора: каталог, добавление и удаление техники, все заказы, список клиентов,
// календарь занятости, журнал действий
class AdminMenu {
    Console& console;
    AuthService& auth;
    CatalogService& catalog;
    const Reports& reports;
    const Clock& clock;
    const ActionLog& journal;

    void addEquipment();
    void removeEquipment();
    void showJournal() const;

public:
    AdminMenu(Console& consoleIO, AuthService& authService, CatalogService& catalogService,
              const Reports& reportPrinter, const Clock& systemClock, const ActionLog& actionLog);

    void show();
};

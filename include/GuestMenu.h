#pragma once
#include "ActionLog.h"
#include "AuthService.h"
#include "Console.h"

// Меню неавторизованного пользователя: вход, регистрация, выход из программы
class GuestMenu {
    Console& console;
    AuthService& auth;
    const ActionLog& journal;

    void login();
    void loginAsAdmin();
    void registerCustomer();

public:
    GuestMenu(Console& consoleIO, AuthService& authService, const ActionLog& actionLog);

    bool show(); // false — пользователь выбрал выход из программы
};

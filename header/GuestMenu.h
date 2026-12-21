#pragma once
#include "AuthService.h"
#include "Console.h"

// Меню неавторизованного пользователя: вход, регистрация, выход из программы
class GuestMenu {
    Console& console;
    AuthService& auth;

    void login();
    void registerCustomer();

public:
    GuestMenu(Console& consoleIO, AuthService& authService);

    bool show(); // false — пользователь выбрал выход из программы
};

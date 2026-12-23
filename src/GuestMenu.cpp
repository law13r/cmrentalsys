#include "GuestMenu.h"
#include "AuthException.h"

GuestMenu::GuestMenu(Console& consoleIO, AuthService& authService, const ActionLog& actionLog)
    : console(consoleIO), auth(authService), journal(actionLog) {}

void GuestMenu::login() {
    const std::string userLogin = console.readLine("Логин: ");
    const std::string pass = console.readLine("Пароль: ");
    const Customer& c = auth.login(userLogin, pass);
    journal.record(c.getLogin(), "Вход в систему");
    console.out() << "Добро пожаловать, " << c.getFullName() << "!\n";
}

void GuestMenu::loginAsAdmin() {
    const std::string userLogin = console.readLine("Логин администратора: ");
    const std::string pass = console.readLine("Пароль: ");
    const Customer& c = auth.login(userLogin, pass);
    if (!c.isAdmin()) {
        auth.logout();
        throw AuthException("Эта учётная запись не является администратором");
    }
    journal.record(c.getLogin(), "Вход администратора");
    console.out() << "Вы вошли как администратор.\n";
}

void GuestMenu::registerCustomer() {
    // каждое значение проверяется сразу после ввода, чтобы не заставлять вводить остальное зря
    const std::string userLogin = console.readLine("Логин: ");
    auth.validateLogin(userLogin);

    const std::string pass = console.readLine("Пароль: ");
    auth.validatePassword(pass);
    const std::string name = console.readLine("ФИО: ");
    const std::string phone = console.readLine("Телефон: ");

    auth.registerCustomer(userLogin, pass, name, phone);
    journal.record(userLogin, "Регистрация", name);
    console.out() << "Регистрация успешна.\n";
}

bool GuestMenu::show() {
    console.out() << "\n=== Аренда строительной техники ===\n"
                     "1. Войти\n2. Регистрация\n3. Войти как администратор\n0. Выход\n";
    switch (console.readInt("Выбор: ", 0, 3)) {
        case 1: login(); break;
        case 2: registerCustomer(); break;
        case 3: loginAsAdmin(); break;
        default: return false;
    }
    return true;
}

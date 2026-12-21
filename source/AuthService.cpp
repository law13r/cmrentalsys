#include "AuthService.h"
#include "AuthException.h"
#include "FileException.h"
#include "PasswordHasher.h"
#include "ValidationException.h"

AuthService::AuthService(CustomerRepository& customerRepository) : customers(customerRepository) {}

void AuthService::validateLogin(std::string_view login) const {
    if (login.empty() || login.contains(' '))
        throw ValidationException("Логин не должен быть пустым или содержать пробелы");
    if (customers.findByLogin(login))
        throw ValidationException("Такой логин уже занят");
}

void AuthService::validatePassword(std::string_view password) const {
    Customer::validatePassword(password);
}

void AuthService::registerCustomer(const std::string& login, const std::string& password,
                                   const std::string& fullName, const std::string& phone) {
    validateLogin(login);
    validatePassword(password);
    // конструктор Customer проверит ФИО и телефон (ValidationException)
    customers.add(Customer(customers.nextId(), login, PasswordHasher::hash(password), fullName, phone, false));
}

const Customer& AuthService::login(const std::string& login, const std::string& password) {
    Customer* c = customers.findByLogin(login);
    if (!c || !c->checkPassword(password))
        throw AuthException("Неверный логин или пароль");

    // Миграция: пароль только что подтверждён, значит его можно перехешировать по текущим правилам
    if (c->passwordNeedsUpgrade()) {
        c->upgradePasswordHash(password);
        try {
            customers.save();
        } catch (const FileException&) {
            // не критично для входа: новый хеш уже в памяти и будет записан при выходе из программы
        }
    }
    currentId = c->getId();
    return *c;
}

const Customer& AuthService::currentUser() const {
    const Customer* c = isLoggedIn() ? customers.findById(currentId) : nullptr;
    if (!c) throw AuthException("Пользователь не авторизован");
    return *c;
}

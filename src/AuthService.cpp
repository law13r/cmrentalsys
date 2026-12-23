#include "AuthService.h"
#include "AuthException.h"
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
        c->upgradePasswordHash(password); // запишется на диск при выходе из программы или ближайшем сохранении клиентов
    }
    currentId = c->getId();
    return *c;
}

void AuthService::updateProfile(const std::string& fullName, const std::string& phone,
                                const std::string& currentPassword, const std::string& newPassword) {
    Customer updated = currentUser(); // копия: при ошибке исходные данные не изменятся
    updated.setFullName(fullName);
    updated.setPhone(phone);
    if (!newPassword.empty()) {
        if (!updated.checkPassword(currentPassword))
            throw AuthException("Неверный текущий пароль");
        updated.changePassword(newPassword);
    }
    customers.update(updated);
}

const Customer& AuthService::currentUser() const {
    const Customer* c = isLoggedIn() ? customers.findById(currentId) : nullptr;
    if (!c) throw AuthException("Пользователь не авторизован");
    return *c;
}

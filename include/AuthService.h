#pragma once
#include "Customer.h"
#include "CustomerRepository.h"
#include <string>
#include <string_view>

// Регистрация, вход и текущая сессия. Текущий пользователь хранится как ID,
// а не указатель, поэтому добавление клиентов в хранилище его не «ломает»
class AuthService {
    CustomerRepository& customers;
    int currentId = 0; // 0 — никто не вошёл

public:
    explicit AuthService(CustomerRepository& customerRepository);

    // ValidationException, если логин пуст, содержит пробелы или уже занят
    void validateLogin(std::string_view login) const;
    // ValidationException, если пароль слабый
    void validatePassword(std::string_view password) const;
    // ValidationException при некорректных данных
    void registerCustomer(const std::string& login, const std::string& password,
                          const std::string& fullName, const std::string& phone);

    // AuthException при неверном логине или пароле
    const Customer& login(const std::string& login, const std::string& password);
    void logout() { currentId = 0; }

    // Изменяет данные вошедшего пользователя и сразу сохраняет. Пустой newPassword — пароль не меняется.
    // Изменения применяются все вместе или не применяются совсем.
    // AuthException при неверном текущем пароле, ValidationException при некорректных данных
    void updateProfile(const std::string& fullName, const std::string& phone,
                       const std::string& currentPassword = {}, const std::string& newPassword = {});

    bool isLoggedIn() const { return currentId != 0; }
    const Customer& currentUser() const; // AuthException, если никто не вошёл
};

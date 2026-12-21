#pragma once
#include <string>
#include <string_view>

class Customer {
    int id;
    std::string login;
    std::string passwordHash; // строка формата PasswordHasher
    std::string fullName;
    std::string phone;
    bool admin;

public:
    // Бросает ValidationException при некорректных параметрах
    Customer(int customerId, const std::string& userLogin, const std::string& hash,
             const std::string& userName, const std::string& phoneNumber, bool adminFlag = false);

    int getId() const { return id; }
    const std::string& getLogin() const { return login; }
    const std::string& getFullName() const { return fullName; }
    const std::string& getPhone() const { return phone; }
    bool isAdmin() const { return admin; }

    void setPhone(const std::string& newPhone);
    void setFullName(const std::string& newName);
    void changePassword(const std::string& newPassword);   // ValidationException, если пароль слабый
    bool checkPassword(std::string_view password) const;

    // true, если пароль хранится в устаревшем формате или с недостаточной стойкостью
    bool passwordNeedsUpgrade() const;
    // Перехеширует уже проверенный пароль по текущим правилам (вызывать только после успешного checkPassword)
    void upgradePasswordHash(std::string_view password);

    // Формат строки: id|login|hash|ФИО|телефон|admin
    std::string serialize() const;
    // Бросает DataFormatException (или ValidationException), если строка повреждена
    static Customer deserialize(const std::string& line);

    // Проверка требований к паролю (ValidationException)
    static void validatePassword(std::string_view password);
};
